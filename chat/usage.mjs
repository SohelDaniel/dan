#!/usr/bin/env node
// What every call to Claude took: the tutor's own log, one line a call, in a folder of the learner's own
// (chat/usage/, not in git). Claude Code sends each answer's token counts and times with its result, and beside
// it the weekly meter its own apps show (research_notes/one-app/token-tracking.md). Its records of a chat do not
// last, so a line also says which model, thinking level, prompt and build made the answer, and the tutor's
// prompt is kept once for each version of it. Nothing here may end a turn: a log that cannot be written is
// skipped. Run by itself (`tutor usage`), it prints what the log adds up to.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { kept, VERSION } from './paths.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
export const usageDir = () => process.env.TUTOR_USAGE || kept('usage'); // a test points this at a scratch folder
const callsFile = () => path.join(usageDir(), 'calls.jsonl');

const num = (v) => (Number.isFinite(v) ? v : 0);

// A result event's counts. Field names are Claude Code's and may change between its versions: what is missing is 0.
// `out` holds the thinking too. `written1h` is the part of `written` kept for an hour (absent when Claude Code
// does not say). `running` is Claude Code's own dollar figure, which is not this call's: see `costOf`.
export function usageOf(e) {
  const u = e?.usage || {}, kept = u.cache_creation;
  return {
    ok: !e?.is_error,
    in: num(u.input_tokens), cached: num(u.cache_read_input_tokens), written: num(u.cache_creation_input_tokens),
    ...(kept ? { written1h: num(kept.ephemeral_1h_input_tokens) } : {}),
    out: num(u.output_tokens), thinking: num(u.output_tokens_details?.thinking_tokens),
    running: num(e?.total_cost_usd), ms: num(e?.duration_ms), apiMs: num(e?.duration_api_ms), ttft: num(e?.ttft_ms),
    ran: Object.keys(e?.modelUsage || {}),
  };
}

// List prices in dollars a million tokens (Anthropic's price list as of 2026-12): fresh input, output, a read
// from the cache, a write to it kept five minutes and one kept an hour. Opus 5.5 was checked against Claude
// Code's own figure for calls in a conversation of their own: the same to the cent. A model that is not here has
// no price, and `tutor usage` says so: a new model is a line to add, never a guess.
export const PRICES = {
  'claude-opus-5-5': { in: 4, out: 20, read: 0.2, write: 5, write1h: 8 },
  'claude-fable-5-2': { in: 8, out: 40, read: 0.2, write: 10, write1h: 16 },
  'claude-sonnet-5-5': { in: 2, out: 10, read: 0.1, write: 2.5, write1h: 4 },
};
// The model a call was answered by: of those Claude Code says ran (it also runs a small one for chores of its
// own), the one that was asked for.
export function ranOn(l) {
  const ran = (l?.ran || []).map(String), asked = String(l?.model || '');
  const mine = ran.filter((id) => asked && id.includes(asked));
  return (mine.length ? mine : ran.filter((id) => !/haiku/.test(id)))[0] || ran[0] || '';
}
// What one call would cost at list price, from its own tokens (a way to compare calls: a subscription is not
// billed by the call). Not Claude Code's `total_cost_usd`: that adds up over a conversation, and a process that
// resumes or forks one starts from the earlier total only when the process before it has ended, so no call's own
// share can be read from it. null when the model has no price here. A line from before the hour's share of
// `written` was kept is priced as all of it: what Claude Code does on a plan.
export function costOf(l) {
  const tokens = num(l?.in) + num(l?.cached) + num(l?.written) + num(l?.out);
  if (!tokens) return 0;
  const id = ranOn(l), p = PRICES[Object.keys(PRICES).find((k) => id.startsWith(k))];
  if (!p) return null;
  const hour = Math.min(num(l.written), l.written1h ?? num(l.written));
  return (num(l.in) * p.in + num(l.cached) * p.read + (num(l.written) - hour) * p.write + hour * p.write1h + num(l.out) * p.out) / 1e6;
}
// A line's dollars as the sums read them: the price it was given when it was written; for a line from before
// calls were priced (its `cost` is Claude Code's running figure) or one whose model had no price then, the price
// of its tokens now.
const priced = (l) => (l.running !== undefined && Number.isFinite(l.cost) ? l.cost : costOf(l));

// The meter as Claude Code reports it: each window's share used (0 to 1) and when it starts again (epoch
// seconds). null for any other event.
export function meterOf(e) {
  const r = e?.type === 'rate_limit_event' ? e.rate_limit_info : null;
  if (!r) return null;
  const windows = {};
  for (const [name, w] of Object.entries(r.unifiedWindows || {}))
    if (Number.isFinite(w?.utilization)) windows[name] = { used: w.utilization, resets: w.resetsAt ?? null };
  return { status: String(r.status || ''), type: String(r.rateLimitType || ''), resets: r.resetsAt ?? null, windows, overage: !!r.isUsingOverage };
}

// The meter as a learner is shown it: each window by a plain name, the share used, when it starts again. A window
// that has started again since Claude Code last spoke is left out: its figure is of a time that is over.
const WINDOW = { seven_day: 'this week', five_hour: 'these five hours' };
export const windowName = (name) => WINDOW[name] || `in "${name.replace(/_/g, ' ')}"`;
export const shown = (meter, now = Date.now()) => Object.entries(meter?.windows || {})
  .filter(([, w]) => !w.resets || w.resets * 1000 > now)
  .map(([name, w]) => ({ name: windowName(name), used: w.used, resets: w.resets }));

export const promptId = (text) => crypto.createHash('sha1').update(String(text)).digest('hex').slice(0, 10);
// The tutor's prompt, kept once under its id, so that an answer's line can be read against the words that made it.
export function keepPrompt(text) {
  const id = promptId(text);
  try {
    const f = path.join(usageDir(), 'prompts', id + '.md');
    if (!fs.existsSync(f)) { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, text); }
  } catch {}
  return id;
}

// Which code is running: an installed app's version; from the repository the commit, with a + when tracked files
// differ from it. '' when neither is known.
let built;
export function build() {
  if (built !== undefined) return built;
  if (VERSION) return (built = VERSION);
  const git = (...a) => execFileSync('git', ['-C', HERE, ...a], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'], timeout: 4000 }).trim();
  try { built = git('rev-parse', '--short', 'HEAD') + (git('status', '--porcelain', '--untracked-files=no') ? '+' : ''); } catch { built = ''; }
  return built;
}

export function write(line) {
  try {
    fs.mkdirSync(usageDir(), { recursive: true });
    fs.appendFileSync(callsFile(), JSON.stringify({ at: new Date().toISOString(), build: build(), ...line }) + '\n');
  } catch {}
}
export function read() {
  let text = '';
  try { text = fs.readFileSync(callsFile(), 'utf8'); } catch {}
  return text.split('\n').flatMap((l) => { try { return l.trim() ? [JSON.parse(l)] : []; } catch { return []; } });
}

// One Claude process being listened to: give it every event. A result becomes a line (`about()` says what the
// call was for), with the meter that came with it. Claude Code 2.1 sends the meter just before the result; in
// case another version sends it after, a result with no meter yet waits a moment for one.
export function listener(about, { save = write, wait = 1500 } = {}) {
  let held = null, timer = null, meter = null, fresh = false;
  const flush = () => {
    clearTimeout(timer);
    if (!held) return;
    save({ ...held, meter: fresh ? meter : null });
    held = null; fresh = false;
  };
  return {
    event(e) {
      const m = meterOf(e);
      if (m) { meter = m; fresh = true; if (held) flush(); return; }
      if (e?.type !== 'result') return;
      flush();
      let what = {};
      try { what = about() || {}; } catch {}
      held = { ...what, ...usageOf(e) };
      held.cost = costOf(held);
      if (fresh) flush();
      else { timer = setTimeout(flush, wait); timer.unref?.(); }
    },
    flush, // the process has ended: nothing more will come
    meter: () => meter,
  };
}

// What became of the parts made ahead (chat/ahead.mjs): a call's line (why 'ahead') and, once known, a mark for
// the same chat and turn ('played' or 'dropped').
export function outcomes(lines, since = 0) {
  const made = new Map();
  for (const l of lines) {
    if (l.why !== 'ahead' || Date.parse(l.at) < since) continue;
    const key = `${l.chat}:${l.turn}`, m = made.get(key) || { cost: 0, mark: '' };
    if (l.mark) m.mark = l.mark; else m.cost += priced(l) || 0;
    made.set(key, m);
  }
  const all = [...made.values()], of = (mark) => all.filter((m) => m.mark === mark);
  return { made: all.length, played: of('played').length, dropped: of('dropped').length, wasted: of('dropped').reduce((s, m) => s + m.cost, 0) };
}

// What the log adds up to: by what the calls were for, the meter as last reported, and what became of the parts
// made ahead (a line with a `mark` is not a call: it says a part made ahead was played, or dropped).
export function summary(all) {
  const by = {}, lines = all.filter((l) => !l.mark), unpriced = {};
  let meter = null, since = null;
  for (const l of lines) {
    const k = by[l.why || 'other'] ||= { calls: 0, in: 0, cached: 0, written: 0, out: 0, thinking: 0, cost: 0, secs: 0, cut: 0 };
    k.calls++; k.cut += l.cut ? 1 : 0;
    for (const f of ['in', 'cached', 'written', 'out', 'thinking']) k[f] += num(l[f]);
    const cost = priced(l);
    if (cost === null) unpriced[ranOn(l) || 'an unnamed model'] = (unpriced[ranOn(l) || 'an unnamed model'] || 0) + 1;
    else k.cost += cost;
    k.secs += num(l.ms) / 1000;
    if (l.meter) meter = { ...l.meter, at: l.at };
    since ||= l.at || null;
  }
  return { since, calls: lines.length, by, meter, ahead: outcomes(all), unpriced };
}

const k = (n) => (n >= 1e6 ? (n / 1e6).toFixed(2) + 'M' : n >= 1e3 ? (n / 1e3).toFixed(1) + 'k' : String(Math.round(n)));
export function report(s) {
  if (!s.calls) return 'No calls logged yet: the log starts with the next question asked.';
  const rows = [`${s.calls} calls since ${String(s.since || '').slice(0, 10)}`, '',
    'what for          calls  fresh in   cached  written      out  thinking   list $  cut short'];
  for (const [why, v] of Object.entries(s.by))
    rows.push([why.padEnd(16), String(v.calls).padStart(6), k(v.in).padStart(9), k(v.cached).padStart(8), k(v.written).padStart(8),
      k(v.out).padStart(8), k(v.thinking).padStart(9), v.cost.toFixed(2).padStart(8), String(v.cut).padStart(10)].join(' '));
  rows.push('');
  for (const [model, n] of Object.entries(s.unpriced || {}))
    rows.push(`not in the dollars: ${n} call${n > 1 ? 's' : ''} answered by ${model}, which has no list price in chat/usage.mjs (PRICES)`, '');
  if (s.ahead?.made) rows.push(`parts made ahead: ${s.ahead.made}, ${s.ahead.played} played, ${s.ahead.dropped} not played ($${s.ahead.wasted.toFixed(2)} at list price)`, '');
  const w = s.meter?.windows || {};
  if (Object.keys(w).length) for (const [name, x] of Object.entries(w))
    rows.push(`${name.replace(/_/g, ' ')}: ${Math.round(x.used * 100)}% used` + (x.resets ? `, starts again ${new Date(x.resets * 1000).toLocaleString()}` : ''));
  else rows.push('Claude Code has not reported the meter yet.');
  return rows.join('\n');
}

if (process.argv[1] && fs.realpathSync(process.argv[1]) === fileURLToPath(import.meta.url)) console.log(report(summary(read())));
