#!/bin/zsh
# Dan as an app anyone can install with one line: this builds the package, tries it, and publishes it.
#
#   tools/release.sh status                    what is published, what has been committed since, how often each release was fetched
#   tools/release.sh page                      the same counts as a page with a chart, opened in the browser (a file on this Mac)
#   tools/release.sh snapshot                  write today's download counts down (GitHub keeps no history of them)
#   tools/release.sh daily on|off              have that done once a day by itself, on this Mac
#   tools/release.sh mine VERSION mac|windows N ["what"]   N fetches of that release's app were this Mac's own check
#   tools/release.sh stray VERSION mac|windows first|update|used N ["what"]   N of that count were a counting file fetched by itself
#   tools/release.sh deps                      fetch what the package brings along (Node, Python, raylib): 57 MB, once
#   tools/release.sh build VERSION ["notes"]   the package in build/release/out: the app as a .tar.gz, latest.txt, install.sh
#   tools/release.sh build --local             the same from what this Mac has (Homebrew's raylib, its node and python):
#                                              nothing downloaded, runs on this Mac only, never to be published
#   tools/release.sh try                       the package just built, tried in an empty home: it starts, typesets a
#                                              formula, runs a python block, opens on its set-up, writes nothing into itself
#   tools/release.sh publish VERSION "notes"   build, try, and put the three files on GitHub as the newest release
#                                              (with Windows' three when its package for this version is here, and
#                                              the four small files first installs and updates are counted by)
#
# `tutor release …` is the same command. A release is what `curl -fsSL https://danielsohel.com/dan/install.sh | bash`
# installs: the website's file fetches install.sh from the newest release, which reads latest.txt beside it.
#
# Windows has the same three under its own names (the app as a .zip, latest-windows.txt, install.ps1), built and
# tried on Windows (tools/windows/release.sh; from here, `tools/windows/vm.sh package VERSION "notes"` brings them
# to build/release/windows/out). Every release carries both lists: one made for the Mac alone takes Windows' list
# and installer over from the release before it, so the Windows line goes on finding its newest app.
#
# What goes into the app is listed here by name (pack): nothing else of the repository does. The app holds the
# engine (raylib linked in, built for macOS $MIN_MACOS and later), the tutor's own files (Resources/home, laid out
# as the repository is), and what they run: Node, MathJax for formulas, Python for computed scenes. Claude Code is
# the learner's own, with their own sign-in; ffmpeg is left out (only Save video wants it, and the app hides that
# button without it).
set -euo pipefail
REPO=${0:A:h:h}
OUT=$REPO/build/release
# The app as packed, in a folder Spotlight does not index (a name ending in .noindex): the Dan a Mac offers must be
# the installed one. On 2026-12-06 it offered the package lying in the build folder, and that one was used for a day.
PACKED=$OUT/packed.noindex/Dan.app
DEPS=$REPO/.tutor_cache/release-deps
MIN_MACOS=13.5
ARCH=arm64
GITHUB=SohelDaniel/dan
TRY_PORT=4792

# What is fetched from outside, each pinned to its checksum as its publisher gives it.
NODE_V=24.23.0
NODE_FILE=node-v$NODE_V-darwin-arm64.tar.xz
NODE_URL=https://nodejs.org/dist/v$NODE_V/$NODE_FILE
NODE_SHA=4826b81554389e505b393282725544a0dbf3604701d6a1f3701810632200c017
PY_V=3.13
PY_FILE=cpython-3.13.18+20261201-aarch64-apple-darwin-install_only_stripped.tar.gz
PY_URL=https://github.com/astral-sh/python-build-standalone/releases/download/20261201/cpython-3.13.18%2B20261201-aarch64-apple-darwin-install_only_stripped.tar.gz
PY_SHA=268742d897c489ab565f7d6d00079ddf27cf5960abae4901dfb9abe51a774474
RL_FILE=raylib-6.0_macos.tar.gz
RL_URL=https://github.com/raysan5/raylib/releases/download/6.0/$RL_FILE
RL_SHA=6ae5947fbd36aee4c280e3a2b3e1893316c433e292bda6e94e0f2b037498ad70

# The files an installer asks GitHub for one of, once it has put Dan in place: one name after a first install and
# another after an update, for each system. GitHub counts how often each file of a release is fetched, and nothing
# else tells the two apart. The installers (install.sh, install.ps1) and the count (tools/release/downloads.mjs)
# know these names too: tests/downloads.mjs holds the three together.
APART=(first-install-macos.txt update-macos.txt first-install-windows.txt update-windows.txt)
# And the file an installed Dan asks for once on a day it is used (chat/count.mjs), for each system: the days of use.
USED=(used-macos.txt used-windows.txt)
apart_files() { # into the folder $1
  local f
  for f in $APART; do
    print -r -- "Dan's installer asks for this file once, after a first install or after an update, so that the two can be counted apart. It holds nothing else." > $1/$f
  done
  for f in $USED; do
    print -r -- "Dan asks for this file once on a day it is used, so that the days of use can be counted. It holds nothing else, and the request says nothing of who." > $1/$f
  done
}

die() { print -u2 -- "release: $*"; exit 1 }
semver() { [[ "$1" =~ '^[0-9]+\.[0-9]+\.[0-9]+$' ]] }
sha() { shasum -a 256 "$1" | cut -d' ' -f1 }
# the oldest macOS a program says it runs on
minos() { vtool -show-build "$1" 2>/dev/null | awk '/minos/ { print $2; exit }' }
# the same for a static library: vtool reads nothing from an archive, so its objects are taken out and each is asked
# (the newest of their answers; a library for two kinds of Mac is cut to ours first)
lib_minos() {
  local t=$(mktemp -d) o
  ( cd $t && { lipo -thin $ARCH "$1" -output thin.a 2>/dev/null || cp "$1" thin.a } && ar x thin.a 2>/dev/null ) || true
  for o in $t/*.o(N); do minos $o; done | sort -t. -k1,1n -k2,2n -k3,3n | tail -1
  rm -rf $t
}
older_or_same() { [[ "$(printf '%s\n%s\n' "$1" "$2" | sort -t. -k1,1n -k2,2n -k3,3n | head -1)" == "$1" ]] }

# ---------------------------------------------------------------- what it brings along
have_deps() { [[ -x $DEPS/node/bin/node && -x $DEPS/python/bin/python$PY_V && -f $DEPS/raylib/lib/libraylib.a ]] }
one() { # one NAME FILE URL SHA: fetched if it is not here, checked against its checksum either way, unpacked
  local name=$1 file=$2 url=$3 want=$4
  mkdir -p $DEPS/files
  if [[ ! -f $DEPS/files/$file ]]; then
    print "fetching $file"
    curl --fail --location --progress-bar --retry 3 -o $DEPS/files/$file.part $url
    mv $DEPS/files/$file.part $DEPS/files/$file
  fi
  [[ "$(sha $DEPS/files/$file)" == "$want" ]] || die "$file is not what its publisher lists (checksum). Delete $DEPS/files/$file and run deps again."
  rm -rf $DEPS/$name; mkdir -p $DEPS/$name
  tar -xf $DEPS/files/$file -C $DEPS/$name --strip-components 1
}
deps() {
  one node $NODE_FILE $NODE_URL $NODE_SHA
  one python $PY_FILE $PY_URL $PY_SHA
  one raylib $RL_FILE $RL_URL $RL_SHA
  have_deps || die "something fetched did not unpack as expected: look in $DEPS"
  local m=$(lib_minos $DEPS/raylib/lib/libraylib.a)
  [[ -n "$m" ]] || die "which macOS this raylib is built for could not be read"
  older_or_same "$m" $MIN_MACOS || die "this raylib is built for macOS $m and later, the package for $MIN_MACOS: build raylib from its source instead"
  print "ready: Node $($DEPS/node/bin/node --version), $($DEPS/python/bin/python$PY_V --version), raylib 6.0 (built for macOS $m and later)"
}

# ---------------------------------------------------------------- build
# The engine is compiled in a copy of the sources, so the ./tutor of the repository, which the running tutor may
# be using, is never touched.
compile() { # compile RAYLIB_FLAGS
  mkdir -p $OUT/src
  (cd $REPO && git ls-files -co --exclude-standard -z) | rsync -a --delete --from0 --files-from=- $REPO/ $OUT/src/
  make -C $OUT/src -s tutor \
    CXXFLAGS="-std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -arch $ARCH -mmacosx-version-min=$MIN_MACOS" \
    RAYLIB="$1"
}
icon() { # the bundle's icon from the picture in the repository
  local set=$OUT/AppIcon.iconset s
  rm -rf $set; mkdir -p $set
  for s in 16 32 128 256 512; do
    sips -z $s $s $REPO/app/icon.png --out $set/icon_${s}x${s}.png >/dev/null
    sips -z $((s * 2)) $((s * 2)) $REPO/app/icon.png --out $set/icon_${s}x${s}@2x.png >/dev/null
  done
  iconutil -c icns $set -o $1
  rm -rf $set
}
# Everything the app holds, by name. Left out on purpose: the developer's notes (CLAUDE.md, docs/), tests, research,
# the eval, the MCP tools, the example scripts, and anything that is the learner's.
pack() { # pack VERSION local|full
  local v=$1 kind=$2 app=$PACKED
  local res=$app/Contents/Resources home=$app/Contents/Resources/home
  rm -rf $app; mkdir -p $app/Contents/MacOS $res/bin $home/chat $home/tools/tex/node_modules
  cp $OUT/src/tutor $app/Contents/MacOS/Dan
  sed -e "s/__VERSION__/$v/g" -e "s/__MIN_MACOS__/$MIN_MACOS/g" $REPO/app/Info.release.plist > $app/Contents/Info.plist
  icon $res/AppIcon.icns

  # the tutor's own files, where the repository has them
  print -r -- $v > $home/VERSION
  cp $REPO/README.md $REPO/LICENSE $home/                     # the prompt reads the language out of the README
  cp -R $REPO/themes $home/themes
  cp $REPO/chat/*.mjs $REPO/chat/index.html $REPO/chat/prompt.md $REPO/chat/course-prompt.md $REPO/chat/toolbox.md $home/chat/
  cp -R $REPO/chat/examples $REPO/chat/openings $REPO/chat/starters $REPO/chat/icons $home/chat/
  cp $REPO/tools/tex/tex2paths.mjs $REPO/tools/tex/package.json $home/tools/tex/
  # MathJax as the typesetter loads it (its compiled modules), and the one package those ask for by name
  local mj=$REPO/tools/tex/node_modules
  [[ -d $mj/mathjax-full/js ]] || die "MathJax is not installed here: make tex"
  mkdir -p $home/tools/tex/node_modules/mathjax-full
  cp -R $mj/mathjax-full/js $mj/mathjax-full/package.json $mj/mathjax-full/LICENSE $home/tools/tex/node_modules/mathjax-full/
  cp -R $mj/mhchemparser $home/tools/tex/node_modules/mhchemparser
  cp $REPO/tools/release/THIRD-PARTY.md $res/THIRD-PARTY.md

  if [[ $kind == local ]]; then # this Mac's own node and python, by link: a package for this Mac only
    ln -s "$(whence -p node)" $res/bin/node
    ln -s "$(python3 -c 'import os, sys; print(os.path.realpath(sys.executable))')" $res/bin/python3
  else
    cp $DEPS/node/bin/node $res/bin/node
    cp $DEPS/node/LICENSE $res/NODE-LICENSE
    # Python: the interpreter and its standard library, without what a computed scene never loads (Tcl and Tk,
    # pip, the tests, and the library for programs that embed Python: the interpreter here links none of it).
    # (N): a pattern that matches nothing is nothing, since another build of Python may not have each of these
    cp -R $DEPS/python $res/python
    local lib=$res/python/lib/python$PY_V
    rm -rf $res/python/include $res/python/share $res/python/lib/pkgconfig $res/python/lib/*tcl*(N) $res/python/lib/tk*(N) \
      $res/python/lib/thread*(N) $res/python/lib/libpython*.dylib(N) \
      $lib/test $lib/idlelib $lib/tkinter $lib/turtledemo $lib/ensurepip $lib/site-packages/*(N) $lib/lib-dynload/_tkinter*(N) $lib/config-*(N)
    find $res/python/bin -mindepth 1 ! -name "python$PY_V" -delete
    find $res/python -name __pycache__ -type d -prune -exec rm -rf {} +
    # compiled once here, so the app never writes into itself (a computed scene runs in a sandbox that could not)
    $res/python/bin/python$PY_V -I -m compileall -q $lib >/dev/null
    ln -s ../python/bin/python$PY_V $res/bin/python3
  fi

  # signed for nobody in particular (ad hoc): what a line pasted in Terminal installs runs without it being more.
  # Programs inside keep their makers' signatures; the bundle's seal covers the rest.
  local f
  find $res -type f \( -perm -u+x -o -name '*.dylib' -o -name '*.so' \) | while read -r f; do
    file -b "$f" | grep -q 'Mach-O' || continue
    codesign --verify "$f" 2>/dev/null || codesign --force --sign - "$f" 2>/dev/null
  done
  codesign --force --sign - $app 2>&1 | grep -v 'replacing existing signature' || true
  codesign --verify $app || die "the app's seal does not hold"
}
build() {
  local v="" notes="" kind=full
  if [[ "${1:-}" == --local ]]; then kind=local; v=${2:-0.0.0}; notes="A package for this Mac only."; semver "$v" || die "build --local [VERSION]"
  else v=${1:-}; notes=${2:-}; semver "$v" || die "build VERSION [\"notes\"], a version like 1.0.0 (or build --local)"; fi
  [[ "$notes" != *$'\n'* && ${#notes} -le 300 ]] || die "the notes are one line, 300 characters at most"
  local open=$(pgrep -f "^$PACKED/Contents/MacOS/Dan" | head -1) # a build replaces that app: never under someone using it
  [[ -z "$open" ]] || die "a Dan is open from $PACKED (pid $open), and a build replaces it: quit it first"
  rm -rf $OUT/out; mkdir -p $OUT/out
  if [[ $kind == local ]]; then
    local rl=$(brew --prefix raylib)
    compile "-I$rl/include $rl/lib/libraylib.a" 2>&1 | grep -v 'was built for newer' || true
  else
    have_deps || die "what the package brings along is not here yet: tools/release.sh deps (downloads $NODE_FILE, $PY_FILE and $RL_FILE, 57 MB)"
    compile "-I$DEPS/raylib/include $DEPS/raylib/lib/libraylib.a"
  fi
  [[ -x $OUT/src/tutor ]] || die "the engine did not build"
  pack $v $kind
  local file=Dan-$v-macos-$ARCH.tar.gz
  COPYFILE_DISABLE=1 tar -czf $OUT/out/$file -C ${PACKED:h} Dan.app
  printf 'version=%s\ndate=%s\nmin_macos=%s\narch=%s\nfile=%s\nsha256=%s\nsize=%s\nnotes=%s\n' \
    $v "$(date +%Y-%m-%d)" $MIN_MACOS $ARCH $file "$(sha $OUT/out/$file)" "$(stat -f %z $OUT/out/$file)" "$notes" > $OUT/out/latest.txt
  cp $REPO/install.sh $OUT/out/install.sh
  apart_files $OUT/out
  print -r -- $kind > $OUT/kind
  print "built Dan $v ($kind): $(du -sh $PACKED | cut -f1) as an app, $(( $(stat -f %z $OUT/out/$file) / 1000000 )) MB to download"
}

# ---------------------------------------------------------------- try
# The package as a new Mac would meet it: the app in the Applications folder of an empty home, the system's own
# PATH, nothing of a developer's. What it must do there, it does here first.
try() {
  local kind=$(cat $OUT/kind 2>/dev/null || true)
  [[ -x $PACKED/Contents/MacOS/Dan ]] || die "nothing is built yet: tools/release.sh build VERSION"
  local box=$(mktemp -d ${TMPDIR:-/tmp}/dan-try.XXXXXX); box=${box:A}
  mkdir -p $box/Applications $box/elsewhere
  cp -Rc $PACKED $box/Applications/Dan.app 2>/dev/null || cp -R $PACKED $box/Applications/Dan.app
  local app=$box/Applications/Dan.app
  local dan=$app/Contents/MacOS/Dan res=$app/Contents/Resources home=$app/Contents/Resources/home
  local v=$(cat $home/VERSION) data="$box/Library/Application Support/Dan" bad=0 got
  bare() { (cd $box/elsewhere && env -i HOME=$box PATH=/usr/bin:/bin:/usr/sbin:/sbin TMPDIR=${TMPDIR:-/tmp} "$@") }
  ok() { print "ok   $1" }
  no() { print "FAIL $1${2:+  ($2)}"; bad=$((bad + 1)) }
  want() { if [[ "$2" == "$3" ]]; then ok "$1"; else no "$1" "got: ${2:0:400}"; fi } # want WHAT GOT EXPECTED
  seal() { (cd $app && find . -type f -exec shasum -a 256 {} + | sort -k2 | shasum -a 256) }
  local before=$(seal)

  want "it says its version ($v)" "$(bare $dan --version 2>&1)" $v
  want "and from inside a checkout of the repository too" "$(cd $REPO && bare $dan --version 2>&1)" $v
  local strict=; [[ $kind == full ]] && strict=--strict # a package for this Mac only links out to its node and python
  codesign --verify $strict $app 2>/dev/null && ok "its seal holds" || no "its seal holds" "$(codesign --verify $strict $app 2>&1 | head -2 | tr '\n' ' ')"
  want "it says it runs on macOS $MIN_MACOS and later" "$(minos $dan)" $MIN_MACOS
  want "its Info.plist carries the version and the microphone's reason" \
    "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' $app/Contents/Info.plist) $(/usr/libexec/PlistBuddy -c 'Print :NSMicrophoneUsageDescription' $app/Contents/Info.plist | cut -c1-3)" "$v Dan"
  if [[ $kind == full ]]; then
    want "the engine needs nothing of Homebrew's" "$(otool -L $dan | grep -e /opt/homebrew -e /usr/local || true)" ""
    local l out=""
    for l in $app/**/*(ND@); do [[ "$(readlink $l)" == /* ]] && out+="${l#$app/} "; done
    want "no link in it leads out of it" "$out" ""
    got="$(minos $res/bin/node) $(minos $res/python/bin/python$PY_V)"
    if older_or_same ${got% *} $MIN_MACOS && older_or_same ${got#* } $MIN_MACOS; then ok "the Node and Python in it run on macOS $MIN_MACOS"; else no "the Node and Python in it run on macOS $MIN_MACOS" "built for $got"; fi
  else
    print -r -- "note a package for this Mac only: its Node, Python and raylib are this Mac's (not for publishing)"
  fi
  want "none of the developer's notes, tests or research are in it" \
    "$(find $app \( -name CLAUDE.md -o -name HANDOFF.md -o -name history.md -o -name research_notes -o -name reports -o -name tests -o -name docs -o -name '.git*' -o -name '.claude' \) ! -path '*/python/lib/*' ! -path '*/node_modules/*' | head -5)" ""
  want "nothing of a learner's is in it" \
    "$(find $app \( -name sessions -o -name memory -o -name settings.json -o -name '.inworld_key' -o -name usage -o -name courses -o -name library -o -name '.tutor_cache' \) ! -path '*/python/lib/*' ! -path '*/node_modules/*' | head -5)" ""

  # the engine by itself, from another folder: its looks, and a formula typeset by the Node and MathJax inside it
  want "it finds its looks from any folder" "$(bare $dan --theme folio:day --print-theme 2>&1 | cut -c1-20)" '{"ground":"#F4EFE4",'
  print -r -- 'title "Why a third?"
schema free
mark f tex tex="\int_0^1 x^2\,dx = \frac{1}{3}"
mark w tex tex="\ce{2H2 + O2 -> 2H2O}"
Say: "Here it is."' > $box/elsewhere/f.dan
  got=$(bare $dan f.dan --check 2>&1) && ok "a formula is typeset by the Node and MathJax inside it" || no "a formula is typeset by the Node and MathJax inside it" "$(print -r -- $got | tail -4 | tr '\n' ' ')"
  [[ "$got" != *"tex:"* ]] || no "and no formula was refused" "$(print -r -- $got | grep 'tex:' | head -2 | tr '\n' ' ')"
  local f failed=""
  for f in $home/chat/examples/*.dan $home/chat/openings/*.dan; do bare $dan $f --check >/dev/null 2>&1 || failed+="${f:t} "; done
  want "its worked examples and openings check clean" "$failed" ""
  failed=""
  for f in $home/chat/starters/*(N/); do cat $f/[0-9]*.dan > $box/elsewhere/starter.dan; bare $dan starter.dan --check >/dev/null 2>&1 || failed+="${f:t} "; done
  [[ -d $home/chat/starters/tour ]] || failed="none are in it"
  want "the lessons that come with it check clean" "$failed" ""

  # the server's own modules on the Node inside it: a computed scene on the Python inside it, in the sandbox
  print -r -- 'const [home, cache] = process.argv.slice(2);
const { runPython } = await import(home + "/chat/compute.mjs");
const r = await runPython("import collections\nout(m=statistics.mean([1, 2, 3, 6]), f=str(fractions.Fraction(3, 6)), n=len(collections.Counter(\"abca\")))", { cacheDir: cache });
const { buildSystem } = await import(home + "/chat/system-prompt.mjs");
const s = buildSystem();
const { VERSION, INSTALLED, KEPT } = await import(home + "/chat/paths.mjs");
console.log(r.error || `${r.data.m} ${r.data.f} ${r.data.n}`);
console.log(s.length > 30000 && s.includes("## The language") && s.includes("```scene") ? "prompt" : "no prompt: " + s.length);
console.log(VERSION, INSTALLED, KEPT);
const { svg } = await import(home + "/chat/tex.mjs");
console.log((await svg("\\frac{1}{3}")).startsWith("<svg") ? "row" : "no row");' > $box/elsewhere/own.mjs
  got=$(cd $box/elsewhere && env -i HOME=$box PATH=$res/bin:/usr/bin:/bin TUTOR_DATA="$data" $res/bin/node own.mjs $home $box/elsewhere/py 2>&1 || true)
  want "a python block runs on the Python inside it, in its sandbox" "$(print -r -- $got | sed -n 1p)" "3 1/2 3"
  want "the tutor's prompt is built from the files inside it" "$(print -r -- $got | sed -n 2p)" "prompt"
  want "the server knows its version and the learner's folder" "$(print -r -- $got | sed -n 3p)" "$v true $data"
  want "a row of the board is typeset by the MathJax inside it" "$(print -r -- $got | sed -n 4p)" "row"
  want "the engine says what a lesson wrote, for the board" "$(bare $dan f.dan --board 2>/dev/null | grep -o '"id": "[fw]"' | tr -d '\n')" '"id": "f""id": "w"'

  # the app itself as a first start: hidden, on the test port
  if lsof -ti tcp:$TRY_PORT -sTCP:LISTEN >/dev/null 2>&1; then no "the test port $TRY_PORT is free" "something listens on it"; else
    (caffeinate -u -d -t 90 &)
    local shot=$box/shot js
    # a test's hand under the picture, told to the window as a pointer's move is: the stage has to hear of it.
    # Three seconds later the window is sent what a window manager sends to bring it forward, a press whose place
    # is not a number (rift's is so). GLFW ends the program when told of such a place, by an assertion that
    # only raylib's own build keeps: so only a full package quit on it, as Dan did (2026-12-17), never ./tutor
    env -i HOME=$box PATH=/usr/bin:/bin:/usr/sbin:/sbin TMPDIR=${TMPDIR:-/tmp} TUTOR_APP_SIZE=1360x860 TUTOR_APP_SHOT=$shot:14 TUTOR_TOUCH=640,800,6,window TUTOR_APP_NOWHERE=9 \
      TUTOR_APP_JS='JSON.stringify([info.about.version, info.about.installed, document.querySelector("#welcome").open === !(info.setup.claude && info.setup.signedIn !== false), info.setup.claude, document.querySelector(".brand").textContent, getComputedStyle(document.body).backgroundColor, !!info.opening, document.title])' \
      $dan --app --mute --port $TRY_PORT > $box/app.log 2>&1 || true
    js=$(cat $shot/js.txt 2>/dev/null || true)
    [[ -n "$js" ]] && ok "it opens, and its page answers" || no "it opens, and its page answers" "$(tail -3 $box/app.log | tr '\n' ' ') $(tail -3 "$data/.tutor_cache/server.log" 2>/dev/null | tr '\n' ' ')"
    local claude=$([[ "$js" == *',true,true,"Dan"'* ]] && print "there, so no set-up is offered unless it is signed out" || print "missing, so it opens on its set-up")
    want "it is an installed Dan $v in Folio by day, on a question and its picture; Claude Code is $claude" \
      "$(print -r -- $js | sed -E 's/,(true|false),"Dan"/,_,"Dan"/')" "[\"$v\",true,true,_,\"Dan\",\"rgb(244, 239, 228)\",true,\"Dan\"]"
    [[ -d "$data/sessions" && -f "$data/.tutor_cache/server.log" ]] && ok "what the learner makes is kept in their own folder" || no "what the learner makes is kept in their own folder" "$(ls -A "$data" 2>&1 | tr '\n' ' ')"
    got=$(awk '{ print ($2 < 60); exit }' $shot/pump.txt 2>/dev/null) # the page's wait for the app: median and worst, ms
    want "its main thread is not held up (median and worst wait, ms: $(head -1 $shot/pump.txt 2>/dev/null))" "$got" 1
    got=$(awk '{ print (($1 - 640) ^ 2 + ($2 - 800) ^ 2 <= 8); exit }' $shot/pointer.txt 2>/dev/null) # within 2 px of where it was told
    want "the stage hears where the pointer is, also after a window manager's press that is nowhere (told 640 800, it reads $(head -1 $shot/pointer.txt 2>/dev/null)) while the $(head -1 $shot/keys.txt 2>/dev/null) has the keyboard" "$got" 1
    # what the app plays with is the server's to tell its stage (chat/features.mjs): a first start has no settings
    local released=$(sed -n "s/^export const RELEASED = \[\(.*\)\];.*/\1/p" $home/chat/features.mjs | tr -d "' ")
    want "its stage plays with what this release has switched on" "$(cat $data/sessions/*/stage.log(N) 2>/dev/null | grep '^features:' | tail -1)" "features: ${released:-none are named}"
    [[ -f $shot/web.png ]] && cp $shot/web.png $OUT/first-start-page.png && cp $shot/stage.png $OUT/first-start-stage.png 2>/dev/null || true
    lsof -ti tcp:$TRY_PORT -sTCP:LISTEN >/dev/null 2>&1 && no "it stops its server when it quits" "port $TRY_PORT is still held" || ok "it stops its server when it quits"
    # a screen with less room than the window (a 13-inch MacBook: 805 points for the stage's 830). raylib 6.0 put
    # such a window two thousand million points away and macOS ended the app; here the window gets a height no
    # screen has room for, and has to open
    env -i HOME=$box PATH=/usr/bin:/bin:/usr/sbin:/sbin TMPDIR=${TMPDIR:-/tmp} TUTOR_APP_SIZE=420x4400 TUTOR_APP_SHOT=$shot/tall:5 \
      $dan --app --mute --port $TRY_PORT > $shot/tall.log 2>&1 || true
    want "it opens in a window larger than the screen has room for" "$(awk '{ print $5, $6 }' $shot/tall/place.txt 2>/dev/null)" "420 4400"
  fi
  want "it wrote nothing into itself" "$(seal)" "$before"
  print -r -- "note what it left in the home: $(cd $box && find Library -mindepth 1 -maxdepth 2 2>/dev/null | sort | tr '\n' ' ')"
  want "and nothing outside the home's Library" "$(cd $box && find . -mindepth 1 -maxdepth 1 ! -name Library ! -name Applications ! -name elsewhere ! -name shot ! -name app.log | tr '\n' ' ')" ""
  want "the release has the four files first installs and updates are counted by" "$(for f in $APART; do [[ -s $OUT/out/$f ]] || print -n -- "$f "; done)" ""
  want "and the two files days of use are counted by" "$(for f in $USED; do [[ -s $OUT/out/$f ]] || print -n -- "$f "; done)" ""
  # macOS noted the copy it was started from as an app: it is not one to offer anybody
  /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -u $app >/dev/null 2>&1 || true
  rm -rf $box
  if (( bad )); then print "\n$bad FAILED"; return 1; fi
  print "\nthe package holds: Dan $v ($kind)"
}

# ---------------------------------------------------------------- publish, status
released() { gh release view --repo $GITHUB --json tagName --jq .tagName 2>/dev/null || true }
# Windows' files for release $1, made from commit $2, the release before being $3: one path a line. Either the
# package built and tried on Windows for this very version and commit, or the last release's list and installer
# as they were (the list names its app by version, and that app stays where its own release has it).
windows_files() {
  local v=$1 head=$2 last=$3 w=$OUT/windows/out
  if [[ -f $w/latest-windows.txt ]] && grep -qx "version=$v" $w/latest-windows.txt; then
    local file=$(sed -n 's/^file=//p' $w/latest-windows.txt)
    [[ "$(cat $w/commit 2>/dev/null)" == $head ]] || die "the Windows package in $w was not built from this commit: tools/windows/vm.sh package $v \"…\" again, or move it away to publish for the Mac alone"
    [[ -f $w/$file && -f $w/install.ps1 && "$(sha $w/$file)" == "$(sed -n 's/^sha256=//p' $w/latest-windows.txt)" ]] || die "the Windows package in $w is not whole (its checksum)"
    cmp -s $w/install.ps1 $REPO/install.ps1 || die "the Windows package's install.ps1 is not this commit's"
    print -l -- $w/$file $w/latest-windows.txt $w/install.ps1
  elif [[ -n "$last" ]]; then
    local c=$OUT/windows/carried
    rm -rf $c; mkdir -p $c
    gh release download $last --repo $GITHUB --dir $c --pattern latest-windows.txt --pattern install.ps1 >/dev/null 2>&1 || true
    if [[ -s $c/latest-windows.txt && -s $c/install.ps1 ]]; then print -l -- $c/latest-windows.txt $c/install.ps1; fi
  fi
}
publish() {
  local v=${1:-} notes=${2:-}
  semver "$v" && [[ -n "$notes" ]] || die 'publish VERSION "what changed, in a line"'
  command -v gh >/dev/null || die "the GitHub command (gh) is needed to publish"
  [[ -z "$(cd $REPO && git status --porcelain)" ]] || die "commit first: a release is built from what is committed"
  local head=$(cd $REPO && git rev-parse HEAD) last=$(released)
  [[ -n "$(cd $REPO && git branch -r --contains $head 2>/dev/null)" ]] || die "push first: the release is a tag on a commit GitHub has"
  [[ -z "$last" ]] || [[ "$(printf '%s\n%s\n' "${last#v}" "$v" | sort -t. -k1,1n -k2,2n -k3,3n | tail -1)" == "$v" && "${last#v}" != "$v" ]] || die "$v is not newer than what is published ($last)"
  local -a windows; windows=(${(f)"$(windows_files $v $head "$last")"}) # before the build: a package that does not fit stops it here
  build $v "$notes"
  try
  gh release create v$v $OUT/out/Dan-$v-macos-$ARCH.tar.gz $OUT/out/latest.txt $OUT/out/install.sh $OUT/out/${^APART} $OUT/out/${^USED} $windows \
    --repo $GITHUB --target $head --title "Dan $v" --notes "$notes" --latest
  (cd $REPO && git fetch -q --tags origin) || true # the tag was made on GitHub: `status` counts the commits since it
  print "published Dan $v. Whoever pastes the install line now gets it; an installed Dan says so under Settings, Check for updates."
  case ${#windows} in
    3) print "Windows: Dan $v too, for whoever pastes the PowerShell line." ;;
    2) print "Windows: no package for $v was here, so its line still gives $(sed -n 's/^version=//p' $OUT/windows/carried/latest-windows.txt)." ;;
    *) print "Windows: nothing is published for it yet." ;;
  esac
}
# What GitHub counted for each release. An install or an update fetches the app's archive once, so that count is
# the installs and updates of a version; the installer's own is how often the line was run. Both hold this Mac's
# tries of the real line and anybody's download from the release's page too. Nothing in Dan reports anything: this
# is all there is to count. What was seen is remembered, so the next look can say what is new.
# How often Dan was downloaded, and when (tools/release/downloads.mjs). GitHub keeps one growing number for each
# file of a release and no history, so each reading is written down in docs/downloads (the developer's own, which
# the public repository ignores), and this Mac's own checks of a release are taken away from what is shown.
KEPT=${DAN_DOWNLOADS:-$REPO/docs/downloads}
AGENT=com.danielsohel.dan.downloads
daily_is() { if launchctl print gui/$UID/$AGENT >/dev/null 2>&1; then print on; else print off; fi }
counted() {
  local what=$1; shift
  node $REPO/tools/release/downloads.mjs $what "$@" --repo $GITHUB --dir $KEPT --stamp $REPO/.tutor_cache/downloads-taken.json \
    --installed "$(cat /Applications/Dan.app/Contents/Resources/home/VERSION 2>/dev/null || true)" --daily $(daily_is)
}
# The reading taken once a day without anybody asking: a job of this user's that macOS starts each day at 11:00
# (or when the Mac next wakes) and at login. It is written here for this Mac: where the repository lies, and
# where gh and node are.
xml() { local t=$1; t=${t//&/&amp;}; t=${t//</&lt;}; print -rn -- ${t//>/&gt;} } # text as a property list holds it
daily() {
  local file=~/Library/LaunchAgents/$AGENT.plist log=$REPO/.tutor_cache/downloads.log
  case "${1:-}" in
    on)
      (( $+commands[gh] && $+commands[node] )) || die "the daily count needs gh and node on the PATH"
      mkdir -p ${file:h} ${log:h}
      local -aU dirs=(${commands[gh]:h} ${commands[node]:h} /usr/bin /bin /usr/sbin /sbin)
      cat > $file <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>Label</key><string>$AGENT</string>
  <key>ProgramArguments</key><array><string>/bin/zsh</string><string>$(xml $REPO/tools/release.sh)</string><string>snapshot</string></array>
  <key>EnvironmentVariables</key><dict><key>PATH</key><string>$(xml ${(j.:.)dirs})</string></dict>
  <key>StartCalendarInterval</key><dict><key>Hour</key><integer>11</integer><key>Minute</key><integer>0</integer></dict>
  <key>RunAtLoad</key><true/>
  <key>ProcessType</key><string>Background</string>
  <key>StandardOutPath</key><string>$(xml $log)</string>
  <key>StandardErrorPath</key><string>$(xml $log)</string>
</dict></plist>
EOF
      launchctl bootout gui/$UID/$AGENT 2>/dev/null || true
      local try; for try in 1 2 3 4 5; do launchctl bootstrap gui/$UID $file 2>/dev/null && break; sleep 1; done # an old one takes a moment to go
      [[ $(daily_is) == on ]] || die "macOS did not take the job ($file)"
      print "the daily count is on: read each day at 11:00 or when this Mac next wakes, and once now. To end it: tutor release daily off"
      ;;
    off)
      launchctl bootout gui/$UID/$AGENT 2>/dev/null || true
      rm -f $file
      print "the daily count is off (what was counted stays in ${KEPT#$REPO/})"
      ;;
    "") print "the daily count is $(daily_is)"; if [[ -f $log ]]; then tail -n 3 $log; fi ;;
    *) die "daily on, daily off, or daily by itself to ask" ;;
  esac
}

status() {
  local last=$(released)
  if [[ -z "$last" ]]; then print "nothing is published yet (the first: tools/release.sh publish 1.0.0 \"…\")"; return; fi
  print "published: $last"
  if (cd $REPO && git rev-parse -q --verify "refs/tags/$last" >/dev/null) || (cd $REPO && git fetch -q origin "refs/tags/$last:refs/tags/$last" 2>/dev/null); then
    local n=$(cd $REPO && git rev-list --count "$last..HEAD")
    if (( n == 0 )); then print "nothing has been committed since: friends have what is here"
    else print "$n commits since, not in friends' hands yet:"; (cd $REPO && git log --oneline "$last..HEAD" | head -20); fi
  else print "its tag is not in this checkout: git fetch --tags"; fi
  counted status
}

case "${1:-}" in
  status) status ;;
  page) counted page --out $REPO/.tutor_cache/downloads.html && { [[ -n ${DAN_NO_OPEN:-} ]] || open $REPO/.tutor_cache/downloads.html; } ;;
  snapshot) counted snapshot ;;
  mine) shift; counted mine "$@" ;;
  stray) shift; counted stray "$@" ;;
  daily) shift; daily "$@" ;;
  deps) deps ;;
  build) shift; build "$@" ;;
  try) try ;;
  publish) shift; publish "$@" ;;
  *) sed -n '2,18p' $0 | sed 's/^# \{0,1\}//'; exit 1 ;;
esac
