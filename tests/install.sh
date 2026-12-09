#!/bin/bash
# The install-or-update line (install.sh, and the website's file that fetches it: tools/release/site-install.sh),
# over a made-up release in a scratch folder: a first install, the line pasted again, an update, a download that
# is not the release, a new app that does not start, a Dan that is open, a Mac it cannot run on, and which file it
# asks for so that first installs and updates are counted apart (the release served on this machine by
# tests/release-server.mjs, which writes each request down). Nothing is asked of the network, nothing is opened,
# and nothing outside the scratch folder is touched (HOME is in it too).
#   bash tests/install.sh        (make test runs it)
set -uo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BOX=$(mktemp -d "${TMPDIR:-/tmp}/dan-install-test.XXXXXX")
server=""
trap 'pkill -f "$BOX/Applications/Dan.app/Contents/MacOS/Dan" 2>/dev/null; [ -z "$server" ] || kill "$server" 2>/dev/null; rm -rf "$BOX"' EXIT
REL="$BOX/releases"; APPS="$BOX/Applications"; FAKE_HOME="$BOX/home"; mkdir -p "$FAKE_HOME/Library/Application Support/Dan" "$APPS"
echo "a lesson" > "$FAKE_HOME/Library/Application Support/Dan/kept.txt"
cd "$BOX" || exit 1 # the terminal stands in no folder of the tutor's, but for the one case that says so
failed=0
check() { if [ "$2" = ok ]; then echo "ok   $1"; else echo "FAIL $1  ${3:-}"; failed=$((failed + 1)); fi; }
yes() { if "$@" >/dev/null 2>&1; then echo ok; else echo no; fi; }

# A release as GitHub lays it out: latest/download/{latest.txt,install.sh} and download/vX/Dan-X-macos-arm64.tar.gz.
# The app in it is a stand-in: a program that says its version, and stays up when asked to (--stay), as a Dan that
# is open does. $2: "broken" makes one that does not say its version. Asked from a folder that holds the tutor's
# own files it says "dev", as the real Dan 1.0.0 and 1.0.1 do (they took such a folder for their own).
publish() {
  local v=$1 kind=${2:-good} stage="$BOX/stage" file="Dan-$1-macos-arm64.tar.gz" says="$1"
  if [ "$kind" = broken ]; then says="nothing"; fi
  rm -rf "$stage"; mkdir -p "$stage/Dan.app/Contents/MacOS" "$stage/Dan.app/Contents/Resources/home/chat" "$REL/latest/download" "$REL/download/v$v"
  printf '#!/bin/bash\nif [ "${1:-}" = --version ]; then if [ -f themes/folio.theme ]; then echo dev; else echo %s; fi; exit 0; fi\nif [ "${1:-}" = --stay ]; then trap "exit 0" TERM; while :; do sleep 0.2; done; fi\n' "$says" > "$stage/Dan.app/Contents/MacOS/Dan"
  chmod +x "$stage/Dan.app/Contents/MacOS/Dan"
  echo "$v" > "$stage/Dan.app/Contents/Resources/home/VERSION"; echo "// the server" > "$stage/Dan.app/Contents/Resources/home/chat/server.mjs"
  tar -czf "$REL/download/v$v/$file" -C "$stage" Dan.app
  local sha; sha=$(shasum -a 256 "$REL/download/v$v/$file" | awk '{ print $1 }')
  if [ "$kind" = wrongsum ]; then sha=$(printf 'a%.0s' $(seq 1 64)); fi
  printf 'version=%s\ndate=2026-12-10\nmin_macos=%s\narch=%s\nfile=%s\nsha256=%s\nsize=%s\nnotes=What changed in %s.\n' \
    "$v" "${MIN_MACOS:-13.5}" "${ARCH:-arm64}" "$file" "$sha" "$(wc -c < "$REL/download/v$v/$file" | tr -d ' ')" "$v" > "$REL/latest/download/latest.txt"
  cp "$ROOT/install.sh" "$REL/latest/download/install.sh"
  if [ "$kind" != uncounted ]; then echo "one line" | tee "$REL/download/v$v/first-install-macos.txt" > "$REL/download/v$v/update-macos.txt"; fi
}
run() { env HOME="$FAKE_HOME" DAN_RELEASES="file://$REL" DAN_APP_DIR="$APPS" DAN_NO_OPEN=1 DAN_ARCH="${AS_ARCH:-arm64}" DAN_MACOS="${AS_MACOS:-14.2}" bash "$ROOT/install.sh" "$@" 2>&1; }
here() { cat "$APPS/Dan.app/Contents/Resources/home/VERSION" 2>/dev/null; }
clean() { [ -z "$(ls -A "$APPS" | grep -v '^Dan\.app$')" ]; } # nothing left beside the app: no lock, no half-placed copy

# ---- a first install
publish 1.0.0
out=$(run); code=$?
check "a first install puts the app in place" "$( [ $code = 0 ] && [ "$(here)" = 1.0.0 ] && echo ok)" "$out"
check "and says what comes next: Claude Code, the sign-in, how to update" "$(echo "$out" | grep -q 'Dan 1.0.0 is installed' && echo "$out" | grep -q 'paste the same line again' && echo ok)" "$out"
check "nothing is left beside the app" "$(yes clean)" "$(ls -A "$APPS")"

# ---- the line pasted again: nothing to do, and nothing done
stamp=$(stat -f '%i %m' "$APPS/Dan.app")
out=$(run); code=$?
check "pasted again, it says this is the newest and changes nothing" "$( [ $code = 0 ] && echo "$out" | grep -q 'already the newest' && [ "$(stat -f '%i %m' "$APPS/Dan.app")" = "$stamp" ] && echo ok)" "$out"
out=$(run --check)
check "--check says which Dan is here" "$(echo "$out" | grep -q 'Dan 1.0.0 is in .* newest version' && echo ok)" "$out"
out=$(run --force); code=$?
check "--force installs it again" "$( [ $code = 0 ] && [ "$(here)" = 1.0.0 ] && [ "$(stat -f '%i' "$APPS/Dan.app")" != "${stamp%% *}" ] && echo ok)" "$out"

# ---- an update
publish 1.1.0
out=$(run --check)
check "--check says a newer one is out, with what changed, and changes nothing" "$(echo "$out" | grep -q 'Version 1.1.0 is out: What changed in 1.1.0' && [ "$(here)" = 1.0.0 ] && echo ok)" "$out"
echo "the learner's own" > "$APPS/Dan.app/Contents/Resources/home/left-in-the-old-app.txt"
out=$(run); code=$?
check "an older Dan is updated, and told what changed" "$( [ $code = 0 ] && [ "$(here)" = 1.1.0 ] && echo "$out" | grep -q 'Dan is updated: 1.0.0 to 1.1.0. What changed in 1.1.0' && echo ok)" "$out"
check "the old version is gone, whole" "$( [ ! -e "$APPS/Dan.app/Contents/Resources/home/left-in-the-old-app.txt" ] && clean && echo ok)" "$(ls -A "$APPS")"
check "the learner's own folder was not touched" "$( [ "$(cat "$FAKE_HOME/Library/Application Support/Dan/kept.txt")" = "a lesson" ] && [ "$(ls -A "$FAKE_HOME/Library/Application Support/Dan")" = kept.txt ] && echo ok)"
out=$(run); check "ten digits beat nine: 1.10.0 is newer than 1.9.0, and 1.1.0 is not newer than itself" "$(echo "$out" | grep -q 'already the newest' && echo ok)" "$out"
publish 1.10.0; out=$(run); check "an update across 1.9 to 1.10" "$( [ "$(here)" = 1.10.0 ] && echo ok)" "$out"
publish 1.9.0; out=$(run); check "a Dan newer than the release is left alone" "$( [ "$(here)" = 1.10.0 ] && echo "$out" | grep -q 'newer than the newest release' && echo ok)" "$out"

# ---- what must not get in
publish 2.0.0 wrongsum
out=$(run); code=$?
check "a download whose checksum is wrong is refused, and the Dan here stays" "$( [ $code != 0 ] && [ "$(here)" = 1.10.0 ] && echo "$out" | grep -q 'checksum is wrong' && echo "$out" | grep -q 'Nothing on this Mac was changed' && clean && echo ok)" "$out"
publish 2.0.0 broken
out=$(run); code=$?
check "a new Dan that does not start is refused, and the Dan here stays" "$( [ $code != 0 ] && [ "$(here)" = 1.10.0 ] && echo "$out" | grep -q 'does not start on this Mac' && clean && echo ok)" "$out"
check "the Dan that stayed still starts" "$( [ "$("$APPS/Dan.app/Contents/MacOS/Dan" --version)" = 1.10.0 ] && echo ok)"
publish 2.0.0; echo '<html><body>Not Found</body></html>' > "$REL/latest/download/latest.txt"
out=$(run); code=$?
check "a page that is not the list of releases: it stops, in words" "$( [ $code != 0 ] && echo "$out" | grep -q 'list of releases could not be read' && [ "$(here)" = 1.10.0 ] && echo ok)" "$out"
publish 2.0.0; sed -i '' 's/^file=.*/file=..\/..\/evil.tar.gz/' "$REL/latest/download/latest.txt"
out=$(run); code=$?
check "a file name that is a path is refused" "$( [ $code != 0 ] && echo "$out" | grep -q 'could not be read' && echo ok)" "$out"
rm -rf "$REL/latest"
out=$(run); code=$?
check "no list at all (no network): it stops, in words" "$( [ $code != 0 ] && echo "$out" | grep -q 'could not be reached' && echo ok)" "$out"

# ---- a Mac it cannot run on is told so before anything is downloaded
publish 2.0.0
out=$(AS_ARCH=x86_64 run); code=$?
check "an Intel Mac is told it needs an Apple chip" "$( [ $code != 0 ] && echo "$out" | grep -q 'Apple chip' && [ "$(here)" = 1.10.0 ] && echo ok)" "$out"
out=$(AS_MACOS=12.7.6 run); code=$?
check "a macOS that is too old is told which it needs" "$( [ $code != 0 ] && echo "$out" | grep -q 'needs macOS 13.5 or later. This Mac has macOS 12.7.6' && [ "$(here)" = 1.10.0 ] && echo ok)" "$out"
out=$(AS_MACOS=13.5 run --check); check "exactly the oldest macOS it runs on is enough" "$(echo "$out" | grep -q 'Version 2.0.0 is out' && echo ok)" "$out"
out=$(run --nonsense); code=$?
check "an option nobody knows is refused" "$( [ $code != 0 ] && echo "$out" | grep -q 'no option --nonsense' && echo ok)" "$out"

# ---- a Dan that is open is closed first, as its menu would, and replaced
"$APPS/Dan.app/Contents/MacOS/Dan" --stay & stayed=$!
sleep 0.5
out=$(run); code=$?
check "an open Dan is closed and updated" "$( [ $code = 0 ] && [ "$(here)" = 2.0.0 ] && echo "$out" | grep -q 'Dan is open: closing it' && ! kill -0 $stayed 2>/dev/null && echo ok)" "$out"
wait $stayed 2>/dev/null

# ---- a Dan that is there but does not start is replaced, even by the same version
: > "$APPS/Dan.app/Contents/MacOS/Dan"
out=$(run); code=$?
check "a Dan that does not start is put right" "$( [ $code = 0 ] && [ "$("$APPS/Dan.app/Contents/MacOS/Dan" --version)" = 2.0.0 ] && echo "$out" | grep -q 'does not start: putting version 2.0.0' && echo ok)" "$out"

# ---- an install that was cut off left things behind: the next one clears them, and a dead one's lock does not block
mkdir -p "$APPS/.Dan.new.999" "$APPS/.Dan.old.999" "$APPS/.Dan.installing"; echo 999999 > "$APPS/.Dan.installing/pid"
publish 2.1.0; out=$(run); code=$?
check "what a cut-off install left is cleared, and its lock does not block" "$( [ $code = 0 ] && [ "$(here)" = 2.1.0 ] && clean && echo ok)" "$out $(ls -A "$APPS")"
mkdir -p "$APPS/.Dan.installing"; echo $$ > "$APPS/.Dan.installing/pid"
publish 2.2.0; out=$(run); code=$?
check "an install that is running is not run over" "$( [ $code != 0 ] && echo "$out" | grep -q 'another install of Dan is running' && [ "$(here)" = 2.1.0 ] && [ -d "$APPS/.Dan.installing" ] && echo ok)" "$out"
rm -rf "$APPS/.Dan.installing"

# ---- the website's line: it fetches the release's installer and runs it
out=$(env HOME="$FAKE_HOME" DAN_RELEASES="file://$REL" DAN_APP_DIR="$APPS" DAN_NO_OPEN=1 DAN_ARCH=arm64 DAN_MACOS=14.2 bash "$ROOT/tools/release/site-install.sh" 2>&1); code=$?
check "the website's line installs the newest release" "$( [ $code = 0 ] && [ "$(here)" = 2.2.0 ] && echo ok)" "$out"
out=$(cat "$ROOT/tools/release/site-install.sh" | env HOME="$FAKE_HOME" DAN_RELEASES="file://$REL" DAN_APP_DIR="$APPS" DAN_NO_OPEN=1 DAN_ARCH=arm64 DAN_MACOS=14.2 bash -s -- --check 2>&1)
check "piped into bash with an option, as the page writes it" "$(echo "$out" | grep -q 'Dan 2.2.0 is in .* newest version' && echo ok)" "$out"
head -c 300 "$ROOT/install.sh" > "$REL/latest/download/install.sh"
out=$(env HOME="$FAKE_HOME" DAN_RELEASES="file://$REL" DAN_APP_DIR="$APPS" DAN_NO_OPEN=1 bash "$ROOT/tools/release/site-install.sh" 2>&1); code=$?
check "an installer cut short is not run" "$( [ $code != 0 ] && echo "$out" | grep -q 'not the installer' && echo ok)" "$out"

# ---- the line pasted in a terminal that stands in a checkout of Dan's repository
mkdir -p "$BOX/checkout/themes"; : > "$BOX/checkout/themes/folio.theme"
publish 2.3.0; out=$(cd "$BOX/checkout" && run); code=$?
check "pasted from inside a checkout of the repository, it updates all the same" "$( [ $code = 0 ] && [ "$(here)" = 2.3.0 ] && echo "$out" | grep -q 'Dan is updated: 2.2.0 to 2.3.0' && echo ok)" "$out"
out=$(cd "$BOX/checkout" && run --check)
check "and --check there says the Dan that is here, not that it does not start" "$(echo "$out" | grep -q 'Dan 2.3.0 is in .* newest version' && echo ok)" "$out"

# ---- an address of its own for the releases (whoever tries a release before it is out): said, with the way back
publish 2.4.0; out=$(run --check)
check "told to look somewhere other than GitHub, it says where, and how to look on GitHub again" "$(echo "$out" | grep -qF "Looking for releases in file://$REL, not on GitHub" && echo "$out" | grep -qF 'unset DAN_RELEASES' && echo "$out" | grep -q 'Version 2.4.0 is out' && echo ok)" "$out"
out=$(env HOME="$FAKE_HOME" https_proxy=http://127.0.0.1:9 HTTPS_PROXY=http://127.0.0.1:9 DAN_APP_DIR="$APPS" DAN_NO_OPEN=1 DAN_ARCH=arm64 DAN_MACOS=14.2 bash "$ROOT/install.sh" --check 2>&1); code=$?
check "with no such address it says nothing of where it looks (the network is closed to it here: a proxy nobody is at)" "$( [ $code != 0 ] && echo "$out" | grep -q 'could not be reached' && ! echo "$out" | grep -q 'Looking for releases' && echo ok)" "$out"

# ---- a first install and an update are counted apart: each asks for a file of the release that the other does not
# (GitHub counts how often each file is fetched; here the release is served on this machine and each request written down)
APPS2="$BOX/Applications2"; mkdir -p "$APPS2"
: > "$BOX/asked.log"
node "$ROOT/tests/release-server.mjs" "$REL" "$BOX/asked.log" "$BOX/port" & server=$!
i=0; while [ ! -s "$BOX/port" ] && [ $i -lt 100 ]; do sleep 0.1; i=$((i + 1)); done
AT="http://127.0.0.1:$(cat "$BOX/port" 2>/dev/null)"
served() { : > "$BOX/asked.log"; env HOME="$FAKE_HOME" DAN_RELEASES="$AT" DAN_APP_DIR="$APPS2" DAN_NO_OPEN=1 DAN_ARCH=arm64 DAN_MACOS=14.2 bash "$ROOT/install.sh" "$@" 2>&1; }
asked() { grep -E -- '/(first-install|update)-macos\.txt$' "$BOX/asked.log" | tr '\n' ' '; } # the counting files asked for in the last run
here2() { cat "$APPS2/Dan.app/Contents/Resources/home/VERSION" 2>/dev/null; }
publish 3.0.0; out=$(served); code=$?
check "a first install asks for the release's first-install file, once, and for no other" "$( [ $code = 0 ] && [ "$(here2)" = 3.0.0 ] && [ "$(asked)" = "GET /download/v3.0.0/first-install-macos.txt " ] && echo ok)" "$out | $(asked)"
check "and says nothing of it" "$( ! echo "$out" | grep -qi 'count\|first-install' && echo ok)" "$out"
out=$(served); check "pasted again with nothing to do, it asks for neither" "$(echo "$out" | grep -q 'already the newest' && [ -z "$(asked)" ] && echo ok)" "$out | $(asked)"
out=$(served --check); check "--check asks for neither" "$( [ -z "$(asked)" ] && echo ok)" "$(asked)"
publish 3.1.0; out=$(served); code=$?
check "an update asks for the update file of the version it brought" "$( [ $code = 0 ] && [ "$(here2)" = 3.1.0 ] && [ "$(asked)" = "GET /download/v3.1.0/update-macos.txt " ] && echo ok)" "$out | $(asked)"
out=$(served --force); check "the same version put in again over a Dan that was here is an update too" "$( [ "$(asked)" = "GET /download/v3.1.0/update-macos.txt " ] && echo ok)" "$(asked)"
publish 3.2.0 wrongsum; out=$(served); code=$?
check "a download that is refused is not counted" "$( [ $code != 0 ] && [ "$(here2)" = 3.1.0 ] && [ -z "$(asked)" ] && echo ok)" "$out | $(asked)"
publish 3.2.0; out=$(DAN_NO_COUNT=1 served); code=$?
check "DAN_NO_COUNT=1 leaves the request out, and the update is made all the same" "$( [ $code = 0 ] && [ "$(here2)" = 3.2.0 ] && [ -z "$(asked)" ] && echo ok)" "$out | $(asked)"
publish 3.3.0 uncounted; out=$(served); code=$?
check "a release that has no such file: the update is made, and nothing is said" "$( [ $code = 0 ] && [ "$(here2)" = 3.3.0 ] && echo "$out" | grep -q 'Dan is updated: 3.2.0 to 3.3.0' && ! echo "$out" | grep -v 'Looking for releases in' | grep -qi 'curl\|404\|not found\|error' && echo ok)" "$out"
: > "$APPS2/Dan.app/Contents/MacOS/Dan"; out=$(served)
check "a Dan that did not start and is put right was here before: an update" "$( [ "$(asked)" = "GET /download/v3.3.0/update-macos.txt " ] && echo ok)" "$out | $(asked)"
publish 3.4.0; : > "$REL/hold"; began=$(date +%s); out=$(served); code=$?; took=$(( $(date +%s) - began )); rm -f "$REL/hold"
check "a count that is never answered holds the update up a few seconds at most, and does not fail it" "$( [ $code = 0 ] && [ "$(here2)" = 3.4.0 ] && [ $took -le 9 ] && echo ok)" "$took s | $out"
# A real release tried in a scratch folder (every check of a release before friends are told) is in neither count.
# The installer is not told where the releases are, so it means GitHub: a `curl` in front of the real one takes
# GitHub's address to the stand-in, and HTTPS is closed here (a proxy nobody is at), so nothing can reach GitHub.
mkdir -p "$BOX/front"; github=$(sed -n 's/^GITHUB="\(.*\)"$/\1/p' "$ROOT/install.sh")
{ echo '#!/bin/bash'; echo 'args=()'
  echo "for a in \"\$@\"; do case \"\$a\" in \"$github\"*) a=\"$AT\${a#\"$github\"}\";; esac; args+=(\"\$a\"); done"
  echo "exec \"$(command -v curl)\" \"\${args[@]}\""; } > "$BOX/front/curl"; chmod +x "$BOX/front/curl"
publish 3.5.0; : > "$BOX/asked.log"
out=$(env HOME="$FAKE_HOME" PATH="$BOX/front:$PATH" https_proxy=http://127.0.0.1:9 HTTPS_PROXY=http://127.0.0.1:9 DAN_APP_DIR="$APPS2" DAN_NO_OPEN=1 DAN_ARCH=arm64 DAN_MACOS=14.2 bash "$ROOT/install.sh" 2>&1); code=$?
check "a real release tried in a scratch folder is in neither count" "$( [ -n "$github" ] && [ $code = 0 ] && [ "$(here2)" = 3.5.0 ] && grep -q '^GET /download/v3.5.0/Dan-' "$BOX/asked.log" && [ -z "$(asked)" ] && ! echo "$out" | grep -q 'Looking for releases' && echo ok)" "$out | $(tr '\n' ' ' < "$BOX/asked.log")"
kill "$server" 2>/dev/null; wait "$server" 2>/dev/null; server=""

# ---- how the two are written
check "each is one function called on its last line (a download cut short runs nothing)" "$( [ "$(tail -n 1 "$ROOT/install.sh")" = 'main "$@"' ] && [ "$(tail -n 1 "$ROOT/tools/release/site-install.sh")" = 'main "$@"' ] && echo ok)"
check "the installer never names the learner's folder to change it" "$( ! grep -v '^#' "$ROOT/install.sh" | grep -q 'Application Support' && echo ok)"
check "both parse under the bash every Mac has" "$( /bin/bash -n "$ROOT/install.sh" && /bin/bash -n "$ROOT/tools/release/site-install.sh" && echo ok)"
check "nothing was written to the stand-in home but what was there" "$( [ "$(cd "$FAKE_HOME" && find . -type f | sort)" = "./Library/Application Support/Dan/kept.txt" ] && echo ok)" "$(cd "$FAKE_HOME" && find . -type f)"

if [ $failed = 0 ]; then echo; echo "install: all ok"; else echo; echo "$failed FAILED"; exit 1; fi
