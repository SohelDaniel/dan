#!/bin/zsh
# tutor mcp web on|off|status: the tutor's tools for claude.ai in the browser.
# Claude connects from Anthropic's servers, so the HTTP tool server (chat/mcp/http.mjs, port 4749) is shared on
# the internet with Tailscale Funnel at this Mac's stable tailnet name, on a path only you know (the token).
# Add the printed URL once in claude.ai: Settings > Connectors > Add custom connector. `off` closes the door.
#
# The tool server is a launchd agent, so `on` is said once: it starts at login and is started again if it ever
# exits. Nothing has to be re-run after a restart of the Mac. (It used to be a nohup'd process that died with
# the session, and the connector then failed until `on` was run again.)
REPO=${0:A:h:h:h}
PORT=4749 # 4748 is tutor write
TS=/Applications/Tailscale.app/Contents/MacOS/Tailscale
PID=$REPO/.tutor_cache/mcp-http.pid # from the nohup days; only read to stop such a leftover
LOG=$REPO/.tutor_cache/mcp-http.log
LABEL=com.tutor.mcp-http
PLIST=$HOME/Library/LaunchAgents/$LABEL.plist
DOMAIN=gui/$(id -u)

up() { lsof -ti tcp:$PORT -sTCP:LISTEN >/dev/null 2>&1 }
# Homebrew's bin symlink survives `brew upgrade node`; the Cellar path behind it does not.
node_bin() { [[ -x /opt/homebrew/bin/node ]] && echo /opt/homebrew/bin/node || command -v node }
# launchd starts with a bare PATH: the tutor this server launches on demand needs `claude` and Homebrew's tools.
agent() {
  mkdir -p "${PLIST:h}" "${LOG:h}"
  cat >"$PLIST" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>Label</key><string>$LABEL</string>
  <key>ProgramArguments</key><array>
    <string>$(node_bin)</string><string>$REPO/chat/mcp/http.mjs</string><string>--port</string><string>$PORT</string>
  </array>
  <key>WorkingDirectory</key><string>$REPO</string>
  <key>EnvironmentVariables</key><dict>
    <key>PATH</key><string>$HOME/.local/bin:/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin</string>
  </dict>
  <key>RunAtLoad</key><true/>
  <key>KeepAlive</key><true/>
  <key>ThrottleInterval</key><integer>10</integer>
  <key>StandardOutPath</key><string>$LOG</string>
  <key>StandardErrorPath</key><string>$LOG</string>
</dict></plist>
EOF
}
stop_leftover() { # a server started by hand or by the old nohup path would hold the port against the agent
  [[ -f $PID ]] && kill $(cat "$PID") 2>/dev/null; rm -f "$PID"
  launchctl print $DOMAIN/$LABEL >/dev/null 2>&1 || { up && kill $(lsof -ti tcp:$PORT -sTCP:LISTEN) 2>/dev/null }
  for _ in {1..20}; do launchctl print $DOMAIN/$LABEL >/dev/null 2>&1 && break; up || break; sleep 0.2; done
}
url() {
  local host=$($TS status --json 2>/dev/null | python3 -c 'import json,sys; print(json.load(sys.stdin)["Self"]["DNSName"].rstrip("."))' 2>/dev/null)
  [[ -n "$host" ]] && echo "https://$host/mcp/$(cat "$REPO/.tutor_cache/mcp-token")"
}

case "$1" in
  on)
    [[ -x $TS ]] || { echo "Tailscale is not installed (tailscale.com/download)"; exit 1 }
    $TS status >/dev/null 2>&1 || { echo "Tailscale is stopped: open the Tailscale app and connect, then run this again"; exit 1 }
    stop_leftover
    agent
    launchctl bootout $DOMAIN/$LABEL 2>/dev/null # a loaded copy is replaced, so a changed plist or server is picked up
    for _ in {1..20}; do up || break; sleep 0.2; done
    launchctl bootstrap $DOMAIN "$PLIST" || { echo "launchd refused the tool server ($PLIST)"; exit 1 }
    for _ in {1..40}; do up && break; sleep 0.2; done
    up || { echo "the tool server did not start:"; tail -20 "$LOG"; exit 1 }
    # Funnel must be allowed for the tailnet once; Tailscale then prints a link and waits, which we don't
    out=$($TS funnel --bg $PORT 2>&1 </dev/null &; p=$!; sleep 6; kill $p 2>/dev/null)
    if print -r -- "$out" | grep -q "not enabled"; then
      echo "Funnel is not enabled on your tailnet yet. Open this link once, allow it, then run this again:"
      print -r -- "$out" | grep -o 'https://login.tailscale.com[^ ]*'
      exit 1
    fi
    $TS funnel status 2>/dev/null | grep -q "$PORT" || { echo "Funnel did not start:"; print -r -- "$out"; exit 1 }
    echo "on. In claude.ai: Settings > Connectors > Add custom connector, with this URL (keep it private):"
    url
    ;;
  off)
    [[ -x $TS ]] && $TS funnel --https=443 off >/dev/null 2>&1
    launchctl bootout $DOMAIN/$LABEL 2>/dev/null; rm -f "$PLIST"
    [[ -f $PID ]] && kill $(cat "$PID") 2>/dev/null; rm -f "$PID"
    up && kill $(lsof -ti tcp:$PORT -sTCP:LISTEN) 2>/dev/null
    echo "off: the tools are no longer reachable from the internet (the connector in claude.ai can stay; it just fails until on)"
    ;;
  status|"")
    up && echo "tool server: running on port $PORT" || echo "tool server: not running"
    launchctl print $DOMAIN/$LABEL >/dev/null 2>&1 && echo "kept running by launchd ($LABEL): starts at login, restarts itself" \
      || echo "not under launchd: run \`tutor mcp web on\` once and it will be"
    [[ -x $TS ]] && { $TS funnel status 2>&1 | head -5; }
    [[ -f $REPO/.tutor_cache/mcp-token ]] && echo "url: $(url)"
    ;;
  *) echo "tutor mcp web on|off|status"; exit 1 ;;
esac
