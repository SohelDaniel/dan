#!/usr/bin/env node
// A stand-in for Claude Code in tests. It speaks the stream-json protocol the tutor uses, and behaves as a Claude
// Code with a SessionStart hook does: events that carry a session id arrive the moment it starts, before any
// message is saved; and --resume of a session that was never saved fails with "No conversation found".
// $FAKE_SESSIONS names a JSON file of the sessions it has "saved": { id: how many turns }.
import fs from 'node:fs';
import crypto from 'node:crypto';
import readline from 'node:readline';

const args = process.argv.slice(2);
const resume = args.includes('--resume') ? args[args.indexOf('--resume') + 1] : '';
const store = process.env.FAKE_SESSIONS;
const saved = () => { try { return JSON.parse(fs.readFileSync(store, 'utf8')); } catch { return {}; } };
const out = (e) => process.stdout.write(JSON.stringify(e) + '\n');
// the reply is a small lesson, so the chat server can play it; the turn's number shows what the session remembers
const reply = (n) => '```plan\nask: a test\n```\n```scene\nmark a box label="turn ' + n + '"\nSay: "This is turn ' + n + ' of this conversation."\n```\n';

const started = crypto.randomUUID(); // this process's own id: nothing is saved under it until a message is answered
for (const subtype of ['hook_started', 'hook_response'])
  out({ type: 'system', subtype, hook_name: 'SessionStart:startup', hook_event: 'SessionStart', session_id: started });

readline.createInterface({ input: process.stdin }).on('line', (line) => {
  let m;
  try { m = JSON.parse(line); } catch { return; }
  if (m.type !== 'user') return;
  const sessions = saved();
  if (resume && !(resume in sessions)) {
    out({ type: 'result', subtype: 'error_during_execution', is_error: true, errors: [`No conversation found with session ID: ${resume}`], session_id: started });
    process.exit(1);
  }
  const id = resume || started;
  sessions[id] = (sessions[id] || 0) + 1;
  fs.writeFileSync(store, JSON.stringify(sessions));
  const text = reply(sessions[id]);
  out({ type: 'system', subtype: 'init', session_id: id });
  out({ type: 'stream_event', session_id: id, event: { type: 'content_block_delta', delta: { type: 'text_delta', text } } });
  out({ type: 'assistant', session_id: id, message: { role: 'assistant', content: [{ type: 'text', text }] } });
  out({ type: 'result', subtype: 'success', is_error: false, result: text, session_id: id });
});
