#!/bin/zsh
# The tutor as an app in ~/Applications (an icon for the Dock; one window with the stage in it).
#   app/install.sh install     build the engine, make Tutor.app around it, sign it for this Mac
#   app/install.sh refresh     the app's engine brought up to date after a rebuild (and a line its Info.plist lacks)
#   app/install.sh uninstall   take the app away (your chats, courses and settings stay in the repo)
# Needs only what a Mac has (sips, iconutil, codesign) besides the compiler the engine is built with. Nothing is
# downloaded.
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
# The icon is the picture kept in app/icon.png, cut to the sizes a bundle wants. It used to be drawn here by
# app/make-icon.swift: on a Mac whose Swift compiler does not match its SDK that failed, and the install with it.
icon() {
  local dir=$(mktemp -d)/AppIcon.iconset s
  mkdir -p "$dir" || return 1
  for s in 16 32 128 256 512; do
    sips -z $s $s "$REPO/app/icon.png" --out "$dir/icon_${s}x${s}.png" >/dev/null 2>&1 || return 1
    sips -z $((s * 2)) $((s * 2)) "$REPO/app/icon.png" --out "$dir/icon_${s}x${s}@2x.png" >/dev/null 2>&1 || return 1
  done
  iconutil -c icns "$dir" -o "$APP/Contents/Resources/AppIcon.icns" 2>/dev/null
}

# What the app must say of itself before macOS lets it do a thing, added to an app installed before the tutor
# did that thing (the microphone). Only the missing line is written: where the tutor lives and the PATH it was
# installed with stay as they are. True when something was added.
permits() {
  local plist="$APP/Contents/Info.plist" key=NSMicrophoneUsageDescription why
  /usr/libexec/PlistBuddy -c "Print :$key" "$plist" >/dev/null 2>&1 && return 1
  why=$(/usr/libexec/PlistBuddy -c "Print :$key" "$REPO/app/Info.plist" 2>/dev/null) || return 1
  /usr/libexec/PlistBuddy -c "Add :$key string $why" "$plist" 2>/dev/null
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
    icon || echo "the app's icon could not be made: it has a plain one and works the same"
    sign
    /System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$APP" 2>/dev/null || true
    echo "installed $APP"
    (( was )) && open -g "$APP"
    true
    ;;
  refresh)
    [[ -d "$APP" ]] || exit 0
    changed=0
    permits && changed=1
    [[ "$(cat "$APP/Contents/Resources/engine.sha" 2>/dev/null)" == "$(stamp)" ]] || { engine; changed=1 }
    (( changed )) && sign
    true
    ;;
  uninstall)
    quit
    rm -rf "$APP"
    echo "removed $APP (chats, courses and settings are untouched, in $REPO/chat)"
    ;;
  *) echo "app/install.sh install | refresh | uninstall"; exit 1 ;;
esac
