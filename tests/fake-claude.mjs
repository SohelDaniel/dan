#!/usr/bin/env node
// A stand-in for Claude Code in tests. It speaks the stream-json protocol the tutor uses, and behaves as a Claude
// Code with a SessionStart hook does: events that carry a session id arrive the moment it starts, before any
// message is saved; and --resume of a session that was never saved fails with "No conversation found".
// $FAKE_SESSIONS names a JSON file of the sessions it has "saved": { id: how many turns }.
// $FAKE_REPLY, when set, names a file whose text is the answer to every message ("{n}" in it is the turn's number);
// a message that begins with a tag (<again>…) is answered from the file $FAKE_REPLY_<TAG> names, when that is set.
// --fork-session with --resume answers in a conversation of its own and leaves the one it read as it was.
// $FAKE_HEARD, when set, names a file every message it is sent is added to, so a test can read what Claude was told.
// $FAKE_SLOW, when set, is how many milliseconds an answer takes: half is written at once, the rest after that long.
// $FAKE_USED, when set, is the share of the week's limit the meter reports (0 to 1).
// $FAKE_SIGNED_OUT, when set, makes `auth status` say nobody is signed in; $FAKE_OLD makes it a Claude Code from
// before `auth` (its --help does not name it).
import fs from 'node:fs';
import crypto from 'node:crypto';
import readline from 'node:readline';

const args = process.argv.slice(2);
// `claude auth status --json`: signed in, unless $FAKE_SIGNED_OUT is set (and never a word about who)
if (args[0] === 'auth') { console.log(JSON.stringify({ loggedIn: !process.env.FAKE_SIGNED_OUT, email: 'nobody@example.com' })); process.exit(process.env.FAKE_SIGNED_OUT ? 1 : 0); }
if (args.includes('--help')) { console.log('  --safe-mode\n  --exclude-dynamic-system-prompt-sections' + (process.env.FAKE_OLD ? '' : '\nCommands:\n  auth       Manage authentication')); process.exit(0); } // the flags and the command the tutor looks for
const resume = args.includes('--resume') ? args[args.indexOf('--resume') + 1] : '', fork = resume && args.includes('--fork-session');
const store = process.env.FAKE_SESSIONS;
const saved = () => { try { return JSON.parse(fs.readFileSync(store, 'utf8')); } catch { return {}; } };
const out = (e) => process.stdout.write(JSON.stringify(e) + '\n');
// the reply is a small lesson, so the chat server can play it; the turn's number shows what the session remembers
const small = (n) => '```plan\nask: a test\n```\n```scene\nmark a box label="turn ' + n + '"\nSay: "This is turn ' + n + ' of this conversation."\n```\n';
const textOf = (m) => [].concat(m.message?.content || []).filter((c) => c.type === 'text').map((c) => c.text).join('\n');
const reply = (n, asked) => {
  const tag = (/^\s*<(\w+)>/.exec(asked) || [])[1] || '';
  const from = process.env['FAKE_REPLY_' + tag.toUpperCase()] || process.env.FAKE_REPLY;
  return from ? fs.readFileSync(from, 'utf8').replaceAll('{n}', n) : small(n);
};

const started = crypto.randomUUID(); // this process's own id: nothing is saved under it until a message is answered
for (const subtype of ['hook_started', 'hook_response'])
  out({ type: 'system', subtype, hook_name: 'SessionStart:startup', hook_event: 'SessionStart', session_id: started });

readline.createInterface({ input: process.stdin }).on('line', (line) => {
  let m;
  try { m = JSON.parse(line); } catch { return; }
  if (m.type !== 'user') return;
  if (process.env.FAKE_HEARD) fs.appendFileSync(process.env.FAKE_HEARD, textOf(m) + '\n\u0000\n');
  const sessions = saved();
  if (resume && !(resume in sessions)) {
    out({ type: 'result', subtype: 'error_during_execution', is_error: true, errors: [`No conversation found with session ID: ${resume}`], session_id: started });
    process.exit(1);
  }
  const id = fork ? started : resume || started;
  sessions[id] = (sessions[fork ? resume : id] || 0) + 1;
  fs.writeFileSync(store, JSON.stringify(sessions));
  const text = reply(sessions[id], textOf(m));
  out({ type: 'system', subtype: 'init', session_id: id });
  const delta = (t) => out({ type: 'stream_event', session_id: id, event: { type: 'content_block_delta', delta: { type: 'text_delta', text: t } } });
  const slow = Number(process.env.FAKE_SLOW) || 0, half = slow ? text.length >> 1 : text.length;
  delta(text.slice(0, half));
  setTimeout(() => {
    if (slow) delta(text.slice(half));
    out({ type: 'assistant', session_id: id, message: { role: 'assistant', content: [{ type: 'text', text }] } });
    // what a call took, as Claude Code 2.1 reports it: the meter first, then the counts with the result (made-up numbers)
    const used = Number(process.env.FAKE_USED) || 0.25;
    out({ type: 'rate_limit_event', session_id: id, rate_limit_info: { status: 'allowed', rateLimitType: 'seven_day', resetsAt: 2000000000,
      isUsingOverage: false, unifiedWindows: { seven_day: { utilization: used, resetsAt: 2000000000, status: 'allowed' } } } });
    // the dollars add up over a conversation, as Claude Code's do: the tokens are this answer's own
    const total = 0.12 * sessions[id];
    out({ type: 'result', subtype: 'success', is_error: false, result: text, session_id: id, total_cost_usd: total, duration_ms: 4200,
      duration_api_ms: 4000, ttft_ms: 900, num_turns: 1, modelUsage: { 'claude-haiku-5-5': { costUSD: 0.001 }, 'claude-opus-5-5': { costUSD: total } },
      usage: { input_tokens: 12, cache_read_input_tokens: 30000, cache_creation_input_tokens: 8000, output_tokens: 2500,
        cache_creation: { ephemeral_5m_input_tokens: 0, ephemeral_1h_input_tokens: 8000 }, output_tokens_details: { thinking_tokens: 1800 } } });
  }, slow);
});
