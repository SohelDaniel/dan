#!/bin/bash
# The learner's hand in the app's window. The page has the keyboard there, and a window tells only the view that
# has the keyboard that the pointer moved: the stage must be told too, or nothing is hovered and a click is read
# where the pointer last was (2026-12-06: both were dead in the app, and no test had a hand that went through the
# window). The app is started hidden over a stand-in for Claude, one question is asked, and a test's hand goes to
# a thing as a real pointer does (a mouse-moved event in the window's queue) and clicks it. The page must then
# say which thing is asked about, with the keyboard still in its question box.
#   /bin/bash tests/app-hand.sh     needs node, a display that is awake and port 4792 free; takes half a minute
# Nothing of the learner's is read or written: the run's chats, settings and usage log are in a scratch folder.
cd "$(dirname "$0")/.." || exit 1
PORT=4792
bad=0
ok() { echo "ok   $1"; }
no() { echo "FAIL $1${2:+: $2}"; bad=$((bad + 1)); }

[ -x ./tutor ] || { echo "FAIL there is no ./tutor here: make"; exit 1; }
command -v node >/dev/null || { echo "FAIL node is not on the PATH"; exit 1; }
lsof -ti tcp:$PORT -sTCP:LISTEN >/dev/null 2>&1 && { echo "FAIL port $PORT is held: another test run of the app?"; exit 1; }

box=$(mktemp -d)
trap 'kill $awake $asker 2>/dev/null; rm -rf "$box"' EXIT
mkdir -p "$box/bin" "$box/data"
ln -s "$PWD/tests/fake-claude.mjs" "$box/bin/claude"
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

caffeinate -u -d -t 60 >/dev/null 2>&1 &
awake=$!
disown $awake
( # the question, as soon as the app's server answers
  for i in $(seq 1 60); do curl -s -m 1 -o /dev/null "http://127.0.0.1:$PORT/api/info" && break; sleep 0.25; done
  curl -s -m 5 -o /dev/null -X POST -H 'content-type: application/json' -d '{"text":"how do two lists become one number"}' "http://127.0.0.1:$PORT/api/send"
) &
asker=$!

# the hand: on the second cell of b from 12 s on, as a pointer's move told to the window, and a click there
PATH="$box/bin:$PATH" TUTOR_DATA="$box/data" TUTOR_USAGE="$box/usage" TUTOR_CLAUDE_HOME="$box/claude" \
  FAKE_SESSIONS="$box/sessions.json" FAKE_REPLY="$box/reply.txt" TUTOR_APP_SIZE=1360x860 \
  TUTOR_TOUCH='@b[1],12,click,window' TUTOR_APP_SHOT="$box/shot:18" \
  TUTOR_APP_JS='JSON.stringify([(document.querySelector("#about") || {}).textContent, (document.activeElement || {}).id])' \
  ./tutor --app --mute --port $PORT > "$box/app.log" 2>&1

js=$(cat "$box/shot/js.txt" 2>/dev/null)
[ -n "$js" ] && ok "the app opens hidden and its page answers" || no "the app opens hidden and its page answers" "$(tail -3 "$box/app.log" | tr '\n' ' ')"
case "$js" in
  *'"About b, cell 2'*) ok "a click on a thing, the pointer's place told to the window: the page asks about it";;
  *) no "a click on a thing, the pointer's place told to the window: the page asks about it" "the page says $js; the stage believes the pointer is at $(cat "$box/shot/pointer.txt" 2>/dev/null) of its 1280 x 830 frame";;
esac
case "$js" in *',"in"]') ok "the question box has the keyboard";; *) no "the question box has the keyboard" "$js";; esac
[ "$(cat "$box/shot/keys.txt" 2>/dev/null)" = page ] && ok "and the keyboard is the page's, not the stage's" || no "and the keyboard is the page's, not the stage's" "$(cat "$box/shot/keys.txt" 2>/dev/null)"
lsof -ti tcp:$PORT -sTCP:LISTEN >/dev/null 2>&1 && no "the app stops its server when it quits" "port $PORT is still held" || ok "the app stops its server when it quits"

[ $bad -eq 0 ] && echo "the hand in the app: ok" || { echo "$bad FAILED"; exit 1; }
