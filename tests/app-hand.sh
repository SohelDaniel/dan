#!/bin/bash
# The learner's hand in the app's window. The page has the keyboard there, and a window tells only the view that
# has the keyboard that the pointer moved: the stage must be told too, or nothing is hovered and a click is read
# where the pointer last was (2026-12-06: both were dead in the app, and no test had a hand that went through the
# window). The app is started hidden over a stand-in for Claude, one question is asked, and a test's hand goes to
# a thing as a real pointer does (a mouse-moved event in the window's queue) and clicks it. The page must then
# say which thing is asked about, with the keyboard still in its question box. Before that, the app is opened
# once in a window no screen has room for, and sent there what a window manager sends a window to bring it
# forward: a press that is nowhere. The second run also asks the page about the board beside the stage.
#   /bin/bash tests/app-hand.sh     needs node, a display that is awake and port 4792 free; takes half a minute
# Nothing of the learner's is read or written: the run's chats, settings and usage log are in a scratch folder.
# On Windows it runs in MSYS2's bash at the desktop of whoever is signed in (tools/windows/vm.sh desk).
#   APP_HAND_KEEP=DIR               keeps what the hidden app wrote (the page, the stage's frame, where the stage sits)
cd "$(dirname "$0")/.." || exit 1
PORT=4792
bad=0
ok() { echo "ok   $1"; }
no() { echo "FAIL $1${2:+: $2}"; bad=$((bad + 1)); }

[ -x ./tutor ] || { echo "FAIL there is no ./tutor here: make"; exit 1; }
command -v node >/dev/null || { echo "FAIL node is not on the PATH"; exit 1; }
held() { (exec 3<>/dev/tcp/127.0.0.1/$PORT) 2>/dev/null; } # whether anything listens on the port
held && { echo "FAIL port $PORT is held: another test run of the app?"; exit 1; }

box=$(mktemp -d)
trap 'kill $awake $asker 2>/dev/null; rm -rf "$box"' EXIT
mkdir -p "$box/bin" "$box/data"
# the settings of somebody trying a change to the engine that is still being proven (chat/features.mjs)
printf '{"developer":{"features":["names","ahead"]}}\n' > "$box/data/settings.json"
# the stand-in for Claude: on a Mac a program named claude, first on the PATH; on Windows named outright (a
# script cannot be started by its name there), and the scratch folder by the name Windows programs know it by
if [ "$OS" = Windows_NT ]; then
  box=$(cygpath -m "$box")
  export TUTOR_CLAUDE="$(cygpath -m "$(command -v node)")"$'\n'"$(cygpath -m "$PWD")/tests/fake-claude.mjs"
  path=$PATH
else
  ln -s "$PWD/tests/fake-claude.mjs" "$box/bin/claude"
  path="$box/bin:$PATH"
fi
cat > "$box/reply.txt" <<'EOF'
```plan
ask: a topic ; level: some
idea: a dot product is a weighted sum
end: offer
```
```scene
title "How do two lists become one number?"
part "Pair by pair"
mark a array items=[1,2,3] label="a"
mark b array items=[4,5,6] label="b"
Say: "Here are two lists."
Say: "We multiply them pair by pair, slowly and with great care, and after all of that is done we add up what we got."
mark s tex tex="1\cdot 4 + 2\cdot 5 + 3\cdot 6 = 32"
Say: "Here it comes to 32, and that one number is all that is left of the two lists we started with."
```
EOF

awake=
if command -v caffeinate >/dev/null; then # the Mac: a display that sleeps gives no window
  caffeinate -u -d -t 90 >/dev/null 2>&1 &
  awake=$!
  disown $awake
fi

# First, a screen with less room than the window needs. A 13-inch MacBook with the Dock showing has 805 points for
# the stage's 830: raylib 6.0 then worked out a place two thousand million points away, and macOS ended the app
# for it whenever the window was hidden (2026-12-06: a friend's Dan quit at every cover and every picture of the
# stage). No screen here is that small, so the window is given a height no screen has room for.
# In the same run, a press that is nowhere. A window manager brings a window forward by posting its app a press and
# a release no hand made, and rift's have a place that is not a number. An engine built as a release is quit on it
# (GLFW's assertion, which raylib's own build keeps: 2026-12-17, Dan quit whenever rift brought it forward), and
# one built here forgot where the pointer was. So the window is told the pointer is at a place, a second later it
# gets such a press (TUTOR_APP_NOWHERE), and the stage must still say that place. Windows knows no such press.
[ "$OS" = Windows_NT ] || export TUTOR_TOUCH=640,400,2,window TUTOR_APP_NOWHERE=3
PATH="$path" TUTOR_DATA="$box/tall-data" TUTOR_USAGE="$box/usage" TUTOR_CLAUDE_HOME="$box/claude" FAKE_SESSIONS="$box/sessions.json" \
  TUTOR_APP_SIZE=420x4400 TUTOR_APP_SHOT="$box/tall:5" ./tutor --app --mute --port $PORT > "$box/tall.log" 2>&1
unset TUTOR_TOUCH TUTOR_APP_NOWHERE
[ "$(awk '{ print $5, $6 }' "$box/tall/place.txt" 2>/dev/null)" = "420 4400" ] && ok "a window larger than the screen has room for opens all the same" \
  || no "a window larger than the screen has room for opens all the same" "$(cat "$box/tall/place.txt" 2>/dev/null) $(grep -m1 -i 'exception\|invalid' "$box/tall.log")"
if [ "$OS" != Windows_NT ]; then
  [ "$(awk '{ print (($1 - 640) ^ 2 + ($2 - 400) ^ 2 <= 8); exit }' "$box/tall/pointer.txt" 2>/dev/null)" = 1 ] && ok "a window manager's press that is nowhere leaves the pointer where it was" \
    || no "a window manager's press that is nowhere leaves the pointer where it was" "told 640 400, the stage believes it is at $(cat "$box/tall/pointer.txt" 2>/dev/null)"
fi
( # the question, as soon as the app's server answers
  for i in $(seq 1 60); do curl -s -m 1 -o /dev/null "http://127.0.0.1:$PORT/api/info" && break; sleep 0.25; done
  curl -s -m 5 -o /dev/null -X POST -H 'content-type: application/json' -d '{"text":"how do two lists become one number"}' "http://127.0.0.1:$PORT/api/send"
) &
asker=$!

# the hand: on the second cell of b from 12 s on, as a pointer's move told to the window, and a click there
PATH="$path" TUTOR_DATA="$box/data" TUTOR_USAGE="$box/usage" TUTOR_CLAUDE_HOME="$box/claude" \
  FAKE_SESSIONS="$box/sessions.json" FAKE_REPLY="$box/reply.txt" TUTOR_APP_SIZE=1360x860 \
  TUTOR_TOUCH='@b[1],12,click,window' TUTOR_APP_SHOT="$box/shot:18" \
  TUTOR_APP_JS='JSON.stringify([board.cards.length, board.upTo <= boardAt() + 1, (document.querySelector("#about") || {}).textContent, (document.activeElement || {}).id])' \
  ./tutor --app --mute --port $PORT > "$box/app.log" 2>&1

[ -n "$APP_HAND_KEEP" ] && mkdir -p "$APP_HAND_KEEP" && cp -r "$box/shot/." "$APP_HAND_KEEP"
js=$(cat "$box/shot/js.txt" 2>/dev/null)
[ -n "$js" ] && ok "the app opens hidden and its page answers" || no "the app opens hidden and its page answers" "$(tail -3 "$box/app.log" | tr '\n' ' ')"
case "$js" in
  *'"About b, cell 2'*) ok "a click on a thing, the pointer's place told to the window: the page asks about it";;
  *) no "a click on a thing, the pointer's place told to the window: the page asks about it" "the page says $js; the stage believes the pointer is at $(cat "$box/shot/pointer.txt" 2>/dev/null) of its 1280 x 830 frame";;
esac
case "$js" in *',"in"]') ok "the question box has the keyboard";; *) no "the question box has the keyboard" "$js";; esac
# The board beside the stage knows the formula this answer writes, read ahead of the voice, and holds nothing as
# heard that the lesson has not reached (a new chat's first answer once had every row up before a word was said).
case "$js" in '[1,true,'*) ok "the board knows the answer's formula and is not ahead of the voice";; *) no "the board knows the answer's formula and is not ahead of the voice" "$js";; esac
[ "$(cat "$box/shot/keys.txt" 2>/dev/null)" = page ] && ok "and the keyboard is the page's, not the stage's" || no "and the keyboard is the page's, not the stage's" "$(cat "$box/shot/keys.txt" 2>/dev/null)"
# The app's stage was running before its server was, so the feature its settings ask for cannot be in its
# environment: the server tells it, and the stage says what it then plays with.
grep -qs '^features: names,ahead$' "$box"/data/sessions/*/stage.log && ok "the app's stage is told the features the settings ask for" \
  || no "the app's stage is told the feature the settings ask for" "$(cat "$box"/data/sessions/*/stage.log 2>/dev/null | head -3 | tr '\n' ' ')"
held && no "the app stops its server when it quits" "port $PORT is still held" || ok "the app stops its server when it quits"

[ $bad -eq 0 ] && echo "the hand in the app: ok" || { echo "$bad FAILED"; exit 1; }
