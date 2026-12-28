#!/bin/bash
# Dan for Windows as a package: this builds it and tries it. Run on Windows, in MSYS2's CLANG64 environment (from
# the Mac: tools/windows/vm.sh sh 'tools/windows/release.sh build 1.2.0 "what changed"', and `try` with `desk`,
# since it opens the app's window, hidden).
#
#   tools/windows/release.sh build VERSION ["notes"]   build/release/windows/out: the app as a .zip, latest-windows.txt, install.ps1
#   tools/windows/release.sh try                       the package just built, tried from an empty profile: it starts,
#                                                      typesets a formula, opens on its set-up, writes nothing into itself
#
# Publishing is the Mac's (tools/release.sh publish): a release on GitHub carries both systems' files, and
# `irm https://danielsohel.com/dan/install.ps1 | iex` installs what latest-windows.txt of the newest release names.
#
# What goes into the app is listed here by name (pack), as on the Mac: Dan.exe (the engine with raylib, libcurl and
# its C++ library linked in), WebView2Loader.dll beside it, the tutor's own files (home\, laid out as the repository
# is), Node for the server and the formulas. Not in it: Python (computed scenes are off on Windows), Claude Code
# (the learner's own), the WebView2 Runtime (part of Windows), ffmpeg.
set -euo pipefail
REPO=$(cd "$(dirname "$0")/../.." && pwd -P)
OUT=$REPO/build/release/windows
PACKED=$OUT/packed/Dan
DEPS=${DEPS:-/c/dan/deps}
MIN_WINDOWS=10.0.17763 # Windows 10 of late 2018: the first with curl and tar, which the install line uses
ARCH=x64
TRY_PORT=4792
WTAR=/c/Windows/System32/tar.exe
LICENCES=/clang64/share/licenses

die() { echo "release: $*" >&2; exit 1; }
semver() { [[ "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; }
sha() { sha256sum "$1" | cut -d' ' -f1; }

# ---------------------------------------------------------------- build
# Everything the app holds, by name. Left out on purpose: the developer's notes, tests, research, the eval, the
# MCP tools, the example scripts, and anything that is the learner's.
pack() { # pack VERSION
  local v=$1 app=$PACKED home=$PACKED/home mj=$REPO/tools/tex/node_modules
  rm -rf "$app" 2>/dev/null || die "the packed app cannot be replaced: is a Dan open from $app?"
  mkdir -p "$app/bin" "$app/licences" "$home/chat" "$home/tools/tex/node_modules/mathjax-full"
  cp "$REPO/Dan.exe" "$REPO/WebView2Loader.dll" "$app/"
  cp "$DEPS/node/node.exe" "$app/bin/node.exe"

  # the tutor's own files, where the repository has them
  printf '%s\n' "$v" > "$home/VERSION"
  cp "$REPO/README.md" "$REPO/LICENSE" "$home/"                # the prompt reads the language out of the README
  cp -R "$REPO/themes" "$home/themes"
  cp "$REPO"/chat/*.mjs "$REPO/chat/index.html" "$REPO/chat/prompt.md" "$REPO/chat/course-prompt.md" "$REPO/chat/toolbox.md" "$home/chat/"
  cp -R "$REPO/chat/examples" "$REPO/chat/openings" "$REPO/chat/starters" "$REPO/chat/icons" "$home/chat/"
  cp "$REPO/tools/tex/tex2paths.mjs" "$REPO/tools/tex/package.json" "$home/tools/tex/"
  # MathJax as the typesetter loads it (its compiled modules), and the one package those ask for by name
  [ -d "$mj/mathjax-full/js" ] || die "MathJax is not installed here: make tex"
  cp -R "$mj/mathjax-full/js" "$mj/mathjax-full/package.json" "$mj/mathjax-full/LICENSE" "$home/tools/tex/node_modules/mathjax-full/"
  cp -R "$mj/mhchemparser" "$home/tools/tex/node_modules/mhchemparser"

  # what others wrote: the list, and each licence's own text
  cp "$REPO/tools/windows/THIRD-PARTY.md" "$app/THIRD-PARTY.md"
  cp "$DEPS/raylib/LICENSE" "$app/licences/raylib.txt"
  cp "$REPO/third_party/json.hpp.LICENSE" "$app/licences/nlohmann-json.txt"
  cp "$DEPS/curl/COPYING" "$app/licences/curl.txt"
  cp "$LICENCES/libc++/LICENSE" "$app/licences/llvm.txt"
  cp "$LICENCES/crt/COPYING.MinGW-w64-runtime.txt" "$app/licences/mingw-w64.txt"
  cp "$LICENCES/winpthreads/COPYING" "$app/licences/winpthreads.txt"
  cp "$DEPS/webview2/LICENSE.txt" "$app/licences/webview2.txt"
  cp "$DEPS/webview2/NOTICE.txt" "$app/licences/webview2-notice.txt"
  cp "$DEPS/node/LICENSE" "$app/licences/node.txt"
}
build() {
  local v=${1:-} notes=${2:-}
  semver "$v" || die 'build VERSION ["notes"], a version like 1.0.0'
  [[ "$notes" != *$'\n'* && ${#notes} -le 300 ]] || die "the notes are one line, 300 characters at most"
  [ -f "$DEPS/curl/lib/libcurl.a" ] || die "libcurl is not built here yet: tools/windows/setup.ps1"
  make -C "$REPO" -s Dan.exe WebView2Loader.dll
  [ -x "$REPO/Dan.exe" ] || die "the app did not build"
  rm -rf "$OUT/out"; mkdir -p "$OUT/out"
  pack "$v"
  local file=Dan-$v-windows-$ARCH.zip
  (cd "$OUT/packed" && "$WTAR" -a -cf "$(cygpath -w "$OUT/out/$file")" Dan) || die "the archive could not be written"
  printf 'version=%s\ndate=%s\nmin_windows=%s\narch=%s\nfile=%s\nsha256=%s\nsize=%s\nnotes=%s\n' \
    "$v" "$(date +%Y-%m-%d)" $MIN_WINDOWS $ARCH "$file" "$(sha "$OUT/out/$file")" "$(stat -c %s "$OUT/out/$file")" "$notes" > "$OUT/out/latest-windows.txt"
  cp "$REPO/install.ps1" "$OUT/out/install.ps1"
  echo "built Dan $v for Windows: $(du -sh "$PACKED" | cut -f1) as an app, $(( $(stat -c %s "$OUT/out/$file") / 1000000 )) MB to download"
}

# ---------------------------------------------------------------- try
# The package as a new PC would meet it: the app in the programs folder of an empty profile, Windows' own PATH,
# nothing of a developer's. What it must do there, it does here first.
try() {
  [ -x "$PACKED/Dan.exe" ] || die "nothing is built yet: tools/windows/release.sh build VERSION"
  local box; box=$(cygpath -m "$(mktemp -d)")
  mkdir -p "$box/AppData/Local/Programs" "$box/AppData/Roaming" "$box/Temp" "$box/elsewhere"
  cp -R "$PACKED" "$box/AppData/Local/Programs/Dan"
  local app=$box/AppData/Local/Programs/Dan
  local dan=$app/Dan.exe home=$app/home data=$box/AppData/Local/Dan bad=0 got v
  v=$(cat "$home/VERSION")
  # Windows' own surroundings and nothing else, then what the line itself sets (NAME=value words before the
  # program). The profile's folders are the box's: Windows works a user's folders out from USERPROFILE.
  bare() {
    (cd "${HERE:-$box/elsewhere}" && env -i SystemRoot="$(cygpath -w "$SYSTEMROOT")" windir="$(cygpath -w "$SYSTEMROOT")" SystemDrive=C: \
      ComSpec="$(cygpath -w "$SYSTEMROOT")\\System32\\cmd.exe" PATHEXT='.COM;.EXE;.BAT;.CMD' ProgramData='C:\ProgramData' \
      PATH="/c/Windows/System32:/c/Windows" USERPROFILE="$(cygpath -w "$box")" LOCALAPPDATA="$(cygpath -w "$box/AppData/Local")" \
      APPDATA="$(cygpath -w "$box/AppData/Roaming")" TEMP="$(cygpath -w "$box/Temp")" TMP="$(cygpath -w "$box/Temp")" "$@")
  }
  ok() { echo "ok   $1"; }
  no() { echo "FAIL $1${2:+  ($2)}"; bad=$((bad + 1)); }
  want() { if [ "$2" == "$3" ]; then ok "$1"; else no "$1" "got: ${2:0:400}"; fi; } # want WHAT GOT EXPECTED
  held() { (exec 3<>/dev/tcp/127.0.0.1/$TRY_PORT) 2>/dev/null; }
  seal() { (cd "$app" && find . -type f -exec sha256sum {} + | sort -k2 | sha256sum); }
  local before; before=$(seal)

  want "it says its version ($v)" "$(bare "$dan" --version 2>&1 | tr -d '\r')" "$v"
  want "and from inside a checkout of the repository too" "$(HERE=$REPO bare "$dan" --version 2>&1 | tr -d '\r')" "$v"
  # every library the program asks Windows to load with it is Windows' own: none of the compiler's, none of MSYS2's
  local dll foreign=""
  for dll in $(objdump -p "$dan" | awk '/DLL Name:/ { print $3 }'); do
    [[ "${dll,,}" == api-ms-win-* || -e "/c/Windows/System32/$dll" ]] && [ ! -e "/clang64/bin/$dll" ] || foreign+="$dll "
  done
  want "it needs no library but Windows' own" "$foreign" ""
  want "it is a 64-bit Windows app with no console" "$(objdump -p "$dan" | awk '/^Magic/ { m = $2 } /^Subsystem/ { s = $2 } END { print m, s }')" "020b 00000002"
  want "none of the developer's notes, tests or research are in it" \
    "$(find "$app" \( -name CLAUDE.md -o -name HANDOFF.md -o -name history.md -o -name research_notes -o -name reports -o -name tests -o -name docs -o -name '.git*' -o -name '.claude' \) ! -path '*/node_modules/*' | head -5)" ""
  want "nothing of a learner's is in it" \
    "$(find "$app" \( -name sessions -o -name memory -o -name settings.json -o -name '.inworld_key' -o -name usage -o -name courses -o -name library -o -name '.tutor_cache' \) ! -path '*/node_modules/*' | head -5)" ""
  local l missing=""
  for l in $(grep -o 'licences\\[a-z0-9.-]*' "$app/THIRD-PARTY.md" | tr '\\' '/' | sort -u); do [ -s "$app/$l" ] || missing+="$l "; done
  want "each licence its list names is in it" "$missing" ""

  # the engine by itself, from another folder: its looks, and a formula typeset by the Node and MathJax inside it
  want "it finds its looks from any folder" "$(bare "$dan" --theme folio:day --print-theme 2>&1 | cut -c1-20)" '{"ground":"#F4EFE4",'
  printf '%s\n' 'title "Why a third?"' 'schema free' 'mark f tex tex="\int_0^1 x^2\,dx = \frac{1}{3}"' 'mark w tex tex="\ce{2H2 + O2 -> 2H2O}"' 'Say: "Here it is."' > "$box/elsewhere/f.dan"
  if got=$(bare "$dan" f.dan --check 2>&1); then ok "a formula is typeset by the Node and MathJax inside it"; else no "a formula is typeset by the Node and MathJax inside it" "$(echo "$got" | tail -4 | tr '\n' ' ')"; fi
  [[ "$got" != *"tex:"* ]] || no "and no formula was refused" "$(echo "$got" | grep 'tex:' | head -2 | tr '\n' ' ')"
  local f failed=""
  for f in "$home"/chat/examples/*.dan "$home"/chat/openings/*.dan; do bare "$dan" "$f" --check >/dev/null 2>&1 || failed+="$(basename "$f") "; done
  want "its worked examples and openings check clean" "$failed" ""
  failed=""
  for f in "$home"/chat/starters/*/; do cat "$f"[0-9]*.dan > "$box/elsewhere/starter.dan"; bare "$dan" starter.dan --check >/dev/null 2>&1 || failed+="$(basename "$f") "; done
  [[ -d "$home/chat/starters/tour" ]] || failed="none are in it"
  want "the lessons that come with it check clean" "$failed" ""

  # the server's own modules on the Node inside it. A computed scene is answered in words: there is no Python here.
  cat > "$box/elsewhere/own.mjs" <<'EOF'
const [home, cache] = process.argv.slice(2);
const at = (file) => 'file:///' + home + '/chat/' + file;
const { runPython } = await import(at('compute.mjs'));
const r = await runPython('out(m=1)', { cacheDir: cache });
const { buildSystem } = await import(at('system-prompt.mjs'));
const s = buildSystem();
const { VERSION, INSTALLED, KEPT } = await import(at('paths.mjs'));
console.log(r.error ? 'refused in words' : 'ran: ' + JSON.stringify(r.data));
console.log(s.length > 30000 && s.includes('## The language') && s.includes('```scene') ? 'prompt' : 'no prompt: ' + s.length);
console.log(VERSION, INSTALLED, KEPT.replaceAll('\\', '/'));
const { svg } = await import(at('tex.mjs'));
console.log((await svg('\\frac{1}{3}')).startsWith('<svg') ? 'row' : 'no row');
EOF
  got=$(bare TUTOR_DATA="$(cygpath -w "$data")" "$app/bin/node.exe" own.mjs "$home" "$box/elsewhere/py" 2>&1 | tr -d '\r' || true)
  want "a python block is refused in words (computed scenes are off on Windows)" "$(echo "$got" | sed -n 1p)" "refused in words"
  want "the tutor's prompt is built from the files inside it" "$(echo "$got" | sed -n 2p)" "prompt"
  want "the server knows its version and the learner's folder" "$(echo "$got" | sed -n 3p)" "$v true $data"
  want "a row of the board is typeset by the MathJax inside it" "$(echo "$got" | sed -n 4p)" "row"
  want "the engine says what a lesson wrote, for the board" "$(bare "$dan" f.dan --board 2>/dev/null | tr -d '\r' | grep -o '"id": "[fw]"' | tr -d '\n')" '"id": "f""id": "w"'

  # the app itself as a first start: hidden, on the test port
  if held; then no "the test port $TRY_PORT is free" "something listens on it"; else
    local shot=$box/shot js
    local ask='JSON.stringify([info.about.version, info.about.installed, document.querySelector("#welcome").open === !(info.setup.claude && info.setup.signedIn !== false), info.setup.claude, document.querySelector(".brand").textContent, getComputedStyle(document.body).backgroundColor, !!info.opening, document.title])'
    # a test's hand under the picture, told to the window as a pointer's move is: the stage has to hear of it
    bare TUTOR_APP_SIZE=1360x860 TUTOR_APP_SHOT="$shot:14" TUTOR_TOUCH=640,800,6,window TUTOR_APP_JS="$ask" \
      "$dan" --app --mute --port $TRY_PORT > "$box/app.log" 2>&1 || true
    js=$(tr -d '\r' < "$shot/js.txt" 2>/dev/null || true)
    if [ -n "$js" ]; then ok "it opens, and its page answers"; else no "it opens, and its page answers" "$(tail -3 "$box/app.log" | tr '\n' ' ') $(tail -3 "$data/.tutor_cache/server.log" 2>/dev/null | tr '\n' ' ')"; fi
    local claude; [[ "$js" == *',true,true,"Dan"'* ]] && claude="there, so no set-up is offered unless it is signed out" || claude="missing, so it opens on its set-up"
    want "it is an installed Dan $v in Folio by day, on a question and its picture; Claude Code is $claude" \
      "$(echo "$js" | sed -E 's/,(true|false),"Dan"/,_,"Dan"/')" "[\"$v\",true,true,_,\"Dan\",\"rgb(244, 239, 228)\",true,\"Dan\"]"
    if [ -d "$data/sessions" ] && [ -f "$data/.tutor_cache/server.log" ]; then ok "what the learner makes is kept in their own folder"; else no "what the learner makes is kept in their own folder" "$(ls -A "$data" 2>&1 | tr '\n' ' ')"; fi
    got=$(awk '{ print ($2 < 60); exit }' "$shot/pump.txt" 2>/dev/null || true) # the page's wait for the app: median and worst, ms
    want "its main thread is not held up (median and worst wait, ms: $(head -1 "$shot/pump.txt" 2>/dev/null | tr -d '\r'))" "$got" 1
    got=$(awk '{ print (($1 - 640) ^ 2 + ($2 - 800) ^ 2 <= 8); exit }' "$shot/pointer.txt" 2>/dev/null || true) # within 2 px of where it was told
    want "the stage hears where the pointer is (told 640 800, it reads $(head -1 "$shot/pointer.txt" 2>/dev/null | tr -d '\r')) while the $(head -1 "$shot/keys.txt" 2>/dev/null | tr -d '\r') has the keyboard" "$got" 1
    # what the app plays with is the server's to tell its stage (chat/features.mjs): a first start has no settings
    local released; released=$(sed -n "s/^export const RELEASED = \[\(.*\)\];.*/\1/p" "$home/chat/features.mjs" | tr -d "' \r")
    want "its stage plays with what this release has switched on" "$(cat "$data"/sessions/*/stage.log 2>/dev/null | tr -d '\r' | grep '^features:' | tail -1)" "features: ${released:-none are named}"
    mkdir -p "$OUT"; [ -f "$shot/web.png" ] && cp "$shot/web.png" "$OUT/first-start-page.png" && cp "$shot/stage.png" "$OUT/first-start-stage.png" 2>/dev/null || true
    local i; for i in 1 2 3 4 5 6; do held || break; sleep 0.5; done
    if held; then no "it stops its server when it quits" "port $TRY_PORT is still held"; else ok "it stops its server when it quits"; fi
  fi
  want "it wrote nothing into itself" "$(seal)" "$before"
  echo "note what it left in the profile: $(cd "$box" && find AppData -mindepth 2 -maxdepth 3 ! -path 'AppData/Local/Programs*' 2>/dev/null | sort | tr '\n' ' ')"
  want "and nothing outside the profile's AppData and Temp" "$(cd "$box" && find . -mindepth 1 -maxdepth 1 ! -name AppData ! -name Temp ! -name elsewhere ! -name shot ! -name app.log | tr '\n' ' ')" ""
  rm -rf "$box" 2>/dev/null || true
  if [ "$bad" -gt 0 ]; then echo; echo "$bad FAILED"; return 1; fi
  echo; echo "the package holds: Dan $v for Windows"
}

case "${1:-}" in
  build) shift; build "$@" ;;
  try) try ;;
  *) sed -n '2,10p' "$0" | sed 's/^# \{0,1\}//'; exit 2 ;;
esac
