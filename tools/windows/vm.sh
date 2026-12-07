#!/bin/bash
# Dan for Windows, built and tried from the Mac in a Parallels machine. Claude Code and the checkout stay on the
# Mac; `prlctl exec` runs a command in Windows as the machine's own account, and files go in and out as a tar
# stream through that same command (byte for byte: checked). Such a command has no desktop: a window needs
# someone signed in to Windows.
#
#   tools/windows/vm.sh setup            once: MSYS2 (clang), raylib 6.0, Node, the WebView2 SDK and libcurl into C:\dan and C:\msys64
#   tools/windows/vm.sh sync             this checkout (what git tracks, and what is new and not ignored) into C:\dan\src
#   tools/windows/vm.sh sh 'make'        a bash line in C:\dan\src, in MSYS2's CLANG64 environment
#   tools/windows/vm.sh desk 'make …'    the same on the desktop of whoever is signed in to Windows: what opens a window
#   tools/windows/vm.sh ps 'Get-Date'    a PowerShell line
#   tools/windows/vm.sh get DIR FILE…    files of C:\dan\src (as bash names them there) into DIR on the Mac
#   tools/windows/vm.sh package 1.2.0 "what changed"
#                                        a release's Windows half: this checkout synced, the package built and tried
#                                        there (tools/windows/release.sh), its three files brought to
#                                        build/release/windows/out with the commit they were made from, which is
#                                        where `tutor release publish` looks for them
#
# DAN_WIN_VM names the machine (default "Windows 11"). Nothing is built on the Mac's side of a shared folder: a
# Mac build and a Windows build would write over each other.
set -euo pipefail
VM=${DAN_WIN_VM:-Windows 11}
HERE=$(cd "$(dirname "$0")/../.." && pwd -P)
BASH='C:\msys64\usr\bin\bash.exe'
WTAR='C:\Windows\System32\tar.exe'

TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
REFUSED='PrlJob_Get[A-Za-z]*: Invalid argument'

# A command in Windows, fed the file $1 ("" for nothing). Parallels now and then refuses one with "PrlJob_GetResult:
# Invalid argument" in place of running it: it is then asked again (seen about once in twenty, with nothing in
# common between the commands).
fed() {
  local input=${1:-/dev/null} try rc; shift
  for try in 1 2 3 4; do
    rc=0; prlctl exec "$VM" "$@" < "$input" > "$TMP/out" 2>&1 || rc=$?
    if [ "$rc" -ne 0 ] && grep -q "$REFUSED" "$TMP/out" && [ "$(wc -l < "$TMP/out")" -le 2 ]; then sleep 1; continue; fi
    break
  done
  tr -d '\r' < "$TMP/out"; return "$rc"
}
run() { fed "" "$@"; }
msys() { # msys "" 'line' as the machine; msys --current-user 'line' as whoever is signed in
  local who=$1; shift
  printf '%s\n' 'export MSYSTEM=CLANG64 CHERE_INVOKING=1; source /etc/profile' 'export PATH="/c/dan/deps/node:$PATH"' 'cd /c/dan/src' "$@" > "$TMP/line.sh"
  fed "$TMP/line.sh" $who "$BASH" -s
}
sync() {
  run cmd /c 'if not exist C:\dan\src mkdir C:\dan\src' >/dev/null
  # what git tracks and what is new, as far as it is there (a file deleted and not yet staged is still listed)
  (cd "$HERE" && git ls-files -co --exclude-standard -z | perl -0ne 'chomp(my $f = $_); print "$f\0" if -e $f' > "$TMP/sync.names" &&
    COPYFILE_DISABLE=1 tar --null --no-xattrs -cf "$TMP/sync.tar" -T "$TMP/sync.names")
  tr '\0' '\n' < "$TMP/sync.names" > "$TMP/.synced.new"
  COPYFILE_DISABLE=1 tar --no-xattrs -rf "$TMP/sync.tar" -C "$TMP" .synced.new
  fed "$TMP/sync.tar" "$WTAR" -xf - -C 'C:\dan\src'
  # A file the sync before this one sent and the checkout no longer has goes from the copy too: the package takes
  # whole folders (chat/*.mjs, themes, the examples), and would carry a file that was deleted here.
  msys "" 'if [ -f .synced ]; then LC_ALL=C comm -23 <(LC_ALL=C sort .synced) <(LC_ALL=C sort .synced.new) | while IFS= read -r f; do [ -f "$f" ] && rm -f -- "$f" && echo "sync: no longer in the checkout, removed from the copy: $f"; done; fi; mv -f .synced.new .synced'
}

get() { # get DIR FILE…  (asked again when Parallels refuses, as fed does; what went wrong is said, not dropped)
  local dir=$1 try rc; shift; mkdir -p "$dir"
  printf '%s\n' 'cd /c/dan/src' "tar -cf - $*" > "$TMP/line.sh"
  for try in 1 2 3 4; do
    rc=0; prlctl exec "$VM" "$BASH" -s < "$TMP/line.sh" > "$TMP/get.tar" 2> "$TMP/get.err" || rc=$?
    if [ "$rc" -ne 0 ] && { grep -q "$REFUSED" "$TMP/get.err" || { [ "$(wc -c < "$TMP/get.tar")" -lt 512 ] && grep -aq "$REFUSED" "$TMP/get.tar"; }; }; then sleep 1; continue; fi
    break
  done
  if [ "$rc" -ne 0 ]; then echo "vm.sh get: Windows did not hand the files over ($rc): $(head -c 300 "$TMP/get.err" | tr -d '\r')" >&2; return "$rc"; fi
  tar -xf "$TMP/get.tar" -C "$dir"
}

case "${1:-}" in
  setup) sync; run powershell -NoProfile -ExecutionPolicy Bypass -File 'C:\dan\src\tools\windows\setup.ps1' ;;
  sync) sync ;;
  sh) shift; msys "" "$*" ;;
  desk) shift; msys --current-user "$*" ;;
  ps)
    shift
    printf '%s\n' "$*" > "$TMP/cmd.ps1"; tar -cf "$TMP/cmd.tar" -C "$TMP" cmd.ps1
    run cmd /c 'if not exist C:\dan\tmp mkdir C:\dan\tmp' >/dev/null
    fed "$TMP/cmd.tar" "$WTAR" -xf - -C 'C:\dan\tmp'
    run powershell -NoProfile -ExecutionPolicy Bypass -File 'C:\dan\tmp\cmd.ps1' ;;
  get) shift; get "$@" ;;
  package)
    v=${2:?package VERSION [\"notes\"]}; notes=${3:-}
    made=$(cd "$HERE" && git rev-parse HEAD)
    [ -z "$(cd "$HERE" && git status --porcelain)" ] || { made=$made-and-uncommitted-changes; echo "note: this checkout has uncommitted changes: a package to try, not one a release will take"; }
    sync
    msys "" "tools/windows/release.sh build $(printf '%q ' "$v" "$notes")"
    msys --current-user 'tools/windows/release.sh try'
    rm -rf "$HERE/build/release/windows/out"
    get "$HERE/build/release/windows/out" -C build/release/windows/out .
    printf '%s\n' "$made" > "$HERE/build/release/windows/out/commit"
    ls -l "$HERE/build/release/windows/out" ;;
  *) sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//'; exit 2 ;;
esac
