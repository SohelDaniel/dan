#!/bin/bash
# Dan: install it, or bring the one on this Mac up to date. The same line does both:
#
#   curl -fsSL https://danielsohel.com/dan/install.sh | bash
#
# It asks which release is the newest (latest.txt among the project's releases on GitHub) and compares it with the
# Dan on this Mac. Only when there is something to do does it download the app, check it against the release's
# checksum, start it once to see that it runs here, and put it in the old one's place. Lessons, settings and the
# voice key are not in the app (they are in ~/Library/Application Support/Dan) and are never touched. Nothing
# asks for a password, and until the new app has been checked nothing on this Mac is changed.
#
# When the app is in place it asks GitHub for one more file of the release, a different one after a first install
# than after an update: GitHub counts how often each file is fetched, and that is all that tells the two apart.
# The file holds one line and nothing about this Mac is sent. DAN_NO_COUNT=1 leaves the request out.
#
#   --force     install the newest release even when this Mac already has it
#   --check     say which Dan is here and which is the newest, and change nothing
#   --no-open   do not open Dan afterwards
#
# With options:  curl -fsSL https://danielsohel.com/dan/install.sh | bash -s -- --check
#
# For tests: DAN_RELEASES (where the releases are, a file:// folder laid out as GitHub's), DAN_APP_DIR (the folder
# the app goes in: a release tried there is not counted), DAN_ARCH and DAN_MACOS (this Mac's, as the test wants
# them), DAN_NO_OPEN=1.
#
# Written for the bash every Mac has (3.2). The whole of it is one function called on the last line, so a
# download cut short runs nothing.
set -euo pipefail

GITHUB="https://github.com/SohelDaniel/dan/releases"
RELEASES="${DAN_RELEASES:-$GITHUB}"
PAGE="https://danielsohel.com/dan"
LINE="curl -fsSL https://danielsohel.com/dan/install.sh | bash"
APP="Dan.app"

WORK="" LOCK="" DEST="" OLD="" NEW="" CHANGED=0

say() { printf '%s\n' "$*"; }
fail() {
  printf '\nDan: %s\n' "$*" >&2
  if [ "$CHANGED" = 0 ]; then printf 'Nothing on this Mac was changed. More help: %s\n' "$PAGE" >&2; fi
  exit 1
}
# On the way out, however that is: the old app goes back if the new one did not take its place, and what was
# downloaded or half put in place is cleared away.
tidy() {
  if [ -n "$OLD" ] && [ -e "$OLD" ]; then
    if [ -e "$DEST" ]; then rm -rf "$OLD"; else mv "$OLD" "$DEST" 2>/dev/null || true; fi
  fi
  if [ -n "$NEW" ]; then rm -rf "$NEW"; fi
  if [ -n "$WORK" ]; then rm -rf "$WORK"; fi
  if [ -n "$LOCK" ]; then rm -rf "$LOCK"; fi
}

# three numbers of a version ("13.5" is 13 5 0), and whether $1 is newer than $2
parts() { local IFS=.; set -- $1; printf '%s %s %s' "$((10#${1:-0}))" "$((10#${2:-0}))" "$((10#${3:-0}))"; }
newer() {
  local a b i
  a=($(parts "$1")); b=($(parts "$2"))
  for i in 0 1 2; do
    if [ "${a[$i]}" -gt "${b[$i]}" ]; then return 0; fi
    if [ "${a[$i]}" -lt "${b[$i]}" ]; then return 1; fi
  done
  return 1
}
# the value of a key in the list of releases: its first "key=value" line
field() { awk -v k="$1" 'index($0, k "=") == 1 { print substr($0, length(k) + 2); exit }' <<< "$MANIFEST"; }
is() { [[ "$1" =~ $2 ]]; }

fetch() { curl --fail --location --silent --show-error --retry 3 --retry-delay 2 --connect-timeout 20 "$@"; }

# which Dan an app folder holds ("" when it holds none that can be read), and whether it starts
version_of() {
  local v=""
  if [ -f "$1/Contents/Resources/home/VERSION" ]; then IFS= read -r v < "$1/Contents/Resources/home/VERSION" || true; fi
  if is "$v" '^[0-9]+\.[0-9]+\.[0-9]+$'; then printf '%s' "$v"; fi
}
# Asked from the top of the disk, not from where the terminal stands: Dan 1.0.0 and 1.0.1, asked from inside a
# checkout of Dan's own repository, answered for that checkout ("dev") and the update was refused.
starts() { [ -x "$1/Contents/MacOS/Dan" ] && [ "$(cd / && "$1/Contents/MacOS/Dan" --version 2>/dev/null || true)" = "$2" ]; }

# the running Dan of this very folder: the processes whose command is its program
pids_of() { ps -axo pid=,command= | awk -v p="$1/Contents/MacOS/Dan" '{ pid = $1; $1 = ""; sub(/^ +/, ""); if (index($0, p) == 1 || index($0, "/bin/bash " p) == 1) print pid }'; }
gone() { local i=0; while [ "$i" -lt "$2" ]; do if [ -z "$(pids_of "$1")" ]; then return 0; fi; sleep 0.25; i=$((i + 1)); done; return 1; }
# Ask it to quit as its own menu would (it stops its server and saves the chat on the way), and only then insist.
quit() {
  local pids
  pids=$(pids_of "$1"); if [ -z "$pids" ]; then return 0; fi
  kill $pids 2>/dev/null || true
  if gone "$1" 40; then return 0; fi
  kill -9 $(pids_of "$1") 2>/dev/null || true
  gone "$1" 20
}

# One request for a file that holds nothing, named for what was just done (count VERSION first-install|update).
# Nothing waits long on it and nothing fails by it. A release tried somewhere else than its real place is not
# counted; a made-up one (DAN_RELEASES) is asked for its own file, which is how the tests see this.
count() {
  if [ -n "${DAN_NO_COUNT:-}" ]; then return 0; fi
  if [ -n "${DAN_APP_DIR:-}" ] && [ "$RELEASES" = "$GITHUB" ]; then return 0; fi
  curl --silent --location --connect-timeout 4 --max-time 5 -o /dev/null "$RELEASES/download/v$1/$2-macos.txt" 2>/dev/null || true
}

main() {
  local force=0 check=0 open_after=1 arg
  for arg in "$@"; do
    case "$arg" in
      --force) force=1 ;;
      --check) check=1 ;;
      --no-open) open_after=0 ;;
      -h|--help) sed -n '2,16p' "$0" 2>/dev/null | sed 's/^# \{0,1\}//' || say "$LINE"; exit 0 ;;
      *) fail "there is no option $arg (there are --force, --check and --no-open)." ;;
    esac
  done
  if [ -n "${DAN_NO_OPEN:-}" ]; then open_after=0; fi

  # ---- can this Mac run it at all?
  if [ "$(uname -s)" != Darwin ]; then fail "Dan runs on a Mac."; fi
  if [ "$(id -u)" = 0 ]; then fail "run the line as yourself, without sudo: Dan needs no password."; fi
  local need
  for need in curl tar shasum awk; do
    if ! command -v "$need" >/dev/null 2>&1; then fail "this Mac has no '$need', which every Mac comes with. Something is off with its PATH."; fi
  done
  local arch="${DAN_ARCH:-$(uname -m)}" macos="${DAN_MACOS:-$(sw_vers -productVersion)}"
  if [ "$arch" = x86_64 ] && [ "$(sysctl -n sysctl.proc_translated 2>/dev/null || true)" = 1 ]; then arch=arm64; fi # an Apple chip, in a Terminal run through Rosetta

  # ---- which release is the newest?
  # Whoever tries a release before it is out points DAN_RELEASES at it, and a terminal keeps that until it is
  # closed: the next paste there would answer for those releases, and nothing would say so.
  if [ "$RELEASES" != "$GITHUB" ]; then
    say "Looking for releases in $RELEASES, not on GitHub (DAN_RELEASES is set)."
    say "To look on GitHub again:  unset DAN_RELEASES"
  fi
  if ! MANIFEST=$(fetch "$RELEASES/latest/download/latest.txt" 2>/dev/null); then
    fail "the list of releases could not be reached. Check the connection and paste the line again."
  fi
  local version file sha size min_macos want_arch notes
  version=$(field version); file=$(field file); sha=$(field sha256); size=$(field size)
  min_macos=$(field min_macos); want_arch=$(field arch); notes=$(field notes)
  if ! is "$version" '^[0-9]+\.[0-9]+\.[0-9]+$' || ! is "$file" '^[A-Za-z0-9._-]+\.tar\.gz$' || ! is "$sha" '^[0-9a-f]{64}$' \
    || ! is "$size" '^[0-9]+$' || ! is "$min_macos" '^[0-9]+(\.[0-9]+){0,2}$' || ! is "$want_arch" '^[a-z0-9_]+$'; then
    fail "the list of releases could not be read. Try again in a minute."
  fi

  # ---- where is Dan, or where does it go?
  local dir=""
  if [ -n "${DAN_APP_DIR:-}" ]; then dir="$DAN_APP_DIR"
  elif [ -d "/Applications/$APP" ]; then dir="/Applications"
  elif [ -d "$HOME/Applications/$APP" ]; then dir="$HOME/Applications"
  elif [ -w /Applications ]; then dir="/Applications"
  else dir="$HOME/Applications"; fi
  DEST="$dir/$APP"
  local have=""
  if [ -d "$DEST" ]; then have=$(version_of "$DEST"); fi

  # ---- is there anything to do?
  local doing="install"
  if [ -n "$have" ] && starts "$DEST" "$have"; then
    if [ "$have" = "$version" ]; then doing="none"
    elif newer "$version" "$have"; then doing="update"
    else doing="ahead"; fi
  elif [ -d "$DEST" ]; then doing="repair"; fi

  if [ "$check" = 1 ]; then
    case "$doing" in
      none) say "Dan $have is in $dir. It is the newest version." ;;
      update) say "Dan $have is in $dir. Version $version is out${notes:+: $notes}"; say "To update:  $LINE" ;;
      ahead) say "Dan $have is in $dir. It is newer than the newest release ($version)." ;;
      repair) say "The Dan in $dir does not start. Pasting the line again puts version $version in its place:  $LINE" ;;
      install) say "Dan is not on this Mac yet. The newest version is $version. To install:  $LINE" ;;
    esac
    exit 0
  fi
  if [ "$force" = 0 ]; then
    if [ "$doing" = none ]; then say "Dan $have is already the newest version. Nothing to do."; exit 0; fi
    if [ "$doing" = ahead ]; then say "The Dan on this Mac ($have) is newer than the newest release ($version). Nothing to do."; exit 0; fi
  fi

  # ---- may it be put here?
  if [ "$arch" != "$want_arch" ]; then
    if [ "$want_arch" = arm64 ]; then fail "Dan needs a Mac with an Apple chip (M1 or later). This one has an Intel processor."; fi
    fail "this release is for $want_arch Macs, and this one is $arch."
  fi
  if newer "$min_macos" "$macos"; then fail "Dan needs macOS $min_macos or later. This Mac has macOS $macos."; fi
  mkdir -p "$dir" 2>/dev/null || true
  if [ ! -w "$dir" ]; then fail "the folder $dir cannot be written to by you. Ask whoever looks after this Mac, or move the Dan there to the Trash and paste the line again."; fi
  local free
  free=$(df -k "$dir" | awk 'NR == 2 { print $4 }')
  if is "$free" '^[0-9]+$' && [ "$free" -lt $((size / 1024 * 4)) ]; then fail "there is not enough room on the disk: Dan needs about $((size / 1024 / 1024 * 4)) MB free to install."; fi

  # ---- one install at a time
  trap tidy EXIT
  trap 'exit 130' INT TERM HUP
  LOCK="$dir/.Dan.installing"
  if ! mkdir "$LOCK" 2>/dev/null; then
    local other=""
    if [ -f "$LOCK/pid" ]; then IFS= read -r other < "$LOCK/pid" || true; fi
    if is "$other" '^[0-9]+$' && kill -0 "$other" 2>/dev/null; then LOCK=""; fail "another install of Dan is running in another window. Let it finish."; fi
    rm -rf "$LOCK"; mkdir "$LOCK"
  fi
  printf '%s\n' "$$" > "$LOCK/pid"
  rm -rf "$dir"/.Dan.new.* "$dir"/.Dan.old.* 2>/dev/null || true # what an install that was cut off left behind

  # ---- download, check, try
  case "$doing" in
    update) say "Updating Dan $have to $version." ;;
    repair) say "The Dan in $dir does not start: putting version $version in its place." ;;
    *) say "Installing Dan $version in $dir." ;;
  esac
  WORK=$(mktemp -d "${TMPDIR:-/tmp}/dan-install.XXXXXX")
  local bar="--silent"
  if [ -t 2 ]; then bar="--progress-bar"; fi
  if ! curl --fail --location $bar --show-error --retry 3 --retry-delay 2 --connect-timeout 20 -o "$WORK/$file" "$RELEASES/download/v$version/$file"; then
    fail "the download did not finish. Check the connection and paste the line again."
  fi
  if [ "$(shasum -a 256 "$WORK/$file" | awk '{ print $1 }')" != "$sha" ]; then
    fail "what was downloaded is not the release (its checksum is wrong). Paste the line again; if it happens twice, tell whoever sent you Dan."
  fi
  mkdir "$WORK/app"
  if ! tar -xzf "$WORK/$file" -C "$WORK/app" 2>/dev/null || [ ! -d "$WORK/app/$APP" ]; then fail "the download could not be unpacked."; fi
  if [ "$(version_of "$WORK/app/$APP")" != "$version" ] || ! starts "$WORK/app/$APP" "$version"; then
    fail "the new Dan does not start on this Mac (macOS $macos)."
  fi

  # ---- put it in place: beside the old one first, then two renames, and the old one back if the second fails
  NEW="$dir/.Dan.new.$$"; OLD="$dir/.Dan.old.$$"
  if ! mv "$WORK/app/$APP" "$NEW"; then fail "the new Dan could not be copied to $dir."; fi
  local was_running=0
  if [ -d "$DEST" ] && [ -n "$(pids_of "$DEST")" ]; then
    was_running=1
    say "Dan is open: closing it."
    if ! quit "$DEST"; then fail "the Dan that is open could not be closed. Quit it yourself and paste the line again."; fi
  fi
  if [ -e "$DEST" ] && ! mv "$DEST" "$OLD"; then fail "the old Dan could not be moved out of the way."; fi
  if ! mv "$NEW" "$DEST"; then fail "the new Dan could not be put in place. The old one is back where it was."; fi
  CHANGED=1
  rm -rf "$OLD"
  # Spotlight and the Dock are told of the app in its real place only: one put elsewhere for a test would be offered too
  [ -n "${DAN_APP_DIR:-}" ] || /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$DEST" >/dev/null 2>&1 || true

  # ---- what now
  say ""
  if [ "$doing" = update ]; then
    say "Dan is updated: $have to $version.${notes:+ $notes}"
    say "Your lessons and settings are as they were."
  else
    say "Dan $version is installed in $dir."
    if command -v claude >/dev/null 2>&1 || [ -x "$HOME/.local/bin/claude" ]; then
      say "Claude Code is already on this Mac. If it is not signed in, Dan shows the line for that."
    else
      say "On its first start Dan shows two lines to paste here in Terminal: one installs Claude Code,"
      say "one signs you in to your Claude plan. A voice is optional; Settings in Dan has the place for its key."
    fi
    say "To update later, paste the same line again:  $LINE"
  fi
  if [ "$open_after" = 1 ]; then
    if open "$DEST" 2>/dev/null; then say "Dan is opening."; else say "Open Dan from $dir."; fi
  elif [ "$was_running" = 1 ]; then say "Open Dan again when you are ready."; fi
  if [ "$doing" = install ]; then count "$version" first-install; else count "$version" update; fi # a Dan was here before, or none was
}

main "$@"
