#!/bin/zsh
# The tutor as an app in ~/Applications (an icon for the Dock; one window with the stage in it).
#   app/install.sh install     build the engine, make Tutor.app around it, sign it for this Mac
#   app/install.sh refresh     the app's engine brought up to date after a rebuild (nothing else changes)
#   app/install.sh uninstall   take the app away (your chats, courses and settings stay in the repo)
# Needs only what Xcode provides (swift, sips, iconutil, codesign). Nothing is downloaded.
set -e
REPO=${0:A:h:h}
APP="$HOME/Applications/Tutor.app"
running() { pgrep -xq Tutor }
quit() { running || return 0; osascript -e 'quit app id "com.tutor.app"' 2>/dev/null || true; for _ in {1..40}; do running || return 0; sleep 0.25; done; pkill -x Tutor || true }
xml() { print -r -- "$1" | sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g' }
sign() { codesign --force --sign - "$APP" 2>/dev/null }
# the engine goes in under a new name and is moved into place: a running app keeps the file it started from.
# Signing rewrites the copy, so which engine the app holds is told by a note of the original's checksum.
stamp() { shasum -a 256 "$REPO/tutor" | cut -d' ' -f1 }
engine() {
  cp "$REPO/tutor" "$APP/Contents/MacOS/Tutor.new" && mv -f "$APP/Contents/MacOS/Tutor.new" "$APP/Contents/MacOS/Tutor"
  stamp > "$APP/Contents/Resources/engine.sha"
}

case "$1" in
  install)
    make -C "$REPO" -s tutor
    was=0; running && was=1
    quit
    rm -rf "$APP"
    mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
    engine
    sed -e "s|__HOME__|$(xml "$REPO" | sed 's/[|&]/\\&/g')|" -e "s|__PATH__|$(xml "$PATH" | sed 's/[|&]/\\&/g')|" "$REPO/app/Info.plist" > "$APP/Contents/Info.plist"
    icons=$(mktemp -d)/AppIcon.iconset
    mkdir -p "$icons"
    swift "$REPO/app/make-icon.swift" "$icons/1024.png" >/dev/null
    for s in 16 32 128 256 512; do
      sips -z $s $s "$icons/1024.png" --out "$icons/icon_${s}x${s}.png" >/dev/null
      sips -z $((s * 2)) $((s * 2)) "$icons/1024.png" --out "$icons/icon_${s}x${s}@2x.png" >/dev/null
    done
    rm "$icons/1024.png"
    iconutil -c icns "$icons" -o "$APP/Contents/Resources/AppIcon.icns"
    sign
    /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$APP" 2>/dev/null || true
    echo "installed $APP"
    (( was )) && open -g "$APP"
    true
    ;;
  refresh)
    [[ -d "$APP" ]] || exit 0
    [[ "$(cat "$APP/Contents/Resources/engine.sha" 2>/dev/null)" == "$(stamp)" ]] && exit 0
    engine
    sign
    ;;
  uninstall)
    quit
    rm -rf "$APP"
    echo "removed $APP (chats, courses and settings are untouched, in $REPO/chat)"
    ;;
  *) echo "app/install.sh install | refresh | uninstall"; exit 1 ;;
esac
