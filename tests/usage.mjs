// What every call to Claude took, written down (chat/usage.mjs): the counts read from Claude Code's events, the
// weekly meter beside them, one line a call whichever of the two comes first, and what the log adds up to.
//   node tests/usage.mjs        (make test runs it)
// The last part makes a real call through tests/fake-claude.mjs. Every number here is made up.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'usage-'));
fs.copyFileSync(path.join(HERE, 'fake-claude.mjs'), path.join(scratch, 'claude'));
fs.chmodSync(path.join(scratch, 'claude'), 0o755);
process.env.PATH = scratch + path.delimiter + process.env.PATH;
process.env.FAKE_SESSIONS = path.join(scratch, 'sessions.json');
process.env.TUTOR_USAGE = path.join(scratch, 'usage');
const usage = await import('../chat/usage.mjs');
const { ask } = await import('../chat/claude.mjs');

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// ---- the events, as Claude Code 2.1 sends them
const result = { type: 'result', is_error: false, total_cost_usd: 0.3, duration_ms: 46000, duration_api_ms: 45000, ttft_ms: 37000,
  modelUsage: { 'claude-opus-5-5': {} },
  usage: { input_tokens: 9, cache_read_input_tokens: 38000, cache_creation_input_tokens: 500, output_tokens: 6000, output_tokens_details: { thinking_tokens: 4000 } } };
const meter = { type: 'rate_limit_event', rate_limit_info: { status: 'allowed', rateLimitType: 'seven_day', resetsAt: 2000000000,
  unifiedWindows: { seven_day: { utilization: 0.4, resetsAt: 2000000000 }, five_hour: { utilization: 0.1, resetsAt: 1999990000 } } } };
const u = usage.usageOf(result);
check('a result gives its counts', u.ok && u.in === 9 && u.cached === 38000 && u.written === 500 && u.out === 6000 && u.thinking === 4000
  && u.cost === 0.3 && u.ms === 46000 && u.ttft === 37000 && u.ran[0] === 'claude-opus-5-5', u);
const bare = usage.usageOf({ type: 'result', is_error: true });
check('a result with none of the fields is zeros, not a crash', !bare.ok && bare.in === 0 && bare.out === 0 && bare.thinking === 0 && bare.cost === 0 && bare.ran.length === 0, bare);
const m = usage.meterOf(meter);
check('the meter gives each window its share and its start', m.windows.seven_day.used === 0.4 && m.windows.five_hour.used === 0.1 && m.windows.seven_day.resets === 2000000000 && m.type === 'seven_day', m);
check('and no other event is a meter', usage.meterOf(result) === null && usage.meterOf({ type: 'rate_limit_event' }) === null && usage.meterOf(null) === null);
const at = 1900000000e3;
check('a learner is shown each window by a plain name, with its share and its start', JSON.stringify(usage.shown(m, at)) === JSON.stringify([{ name: 'this week', used: 0.4, resets: 2000000000 }, { name: 'these five hours', used: 0.1, resets: 1999990000 }]), usage.shown(m, at));
check('a window with no plain name is called by Claude Code\'s', usage.windowName('seven_day_opus') === 'in "seven day opus"');
check('a window that has started again since is not shown: its figure is of a week that is over', usage.shown(m, 2000000001e3).every((w) => w.name !== 'this week') && usage.shown(null).length === 0, usage.shown(m, 2000000001e3));

// ---- one line a call, with the meter that came with it, in either order
const heardWith = (wait) => { const lines = []; return { lines, h: usage.listener(() => ({ why: 'answer', chat: 'c1' }), { save: (l) => lines.push(l), wait }) }; };
let t = heardWith(40);
t.h.event(meter); t.h.event(result);
check('the meter, then the result: the line is written at once and carries the meter',
  t.lines.length === 1 && t.lines[0].why === 'answer' && t.lines[0].chat === 'c1' && t.lines[0].out === 6000 && t.lines[0].meter?.windows.seven_day.used === 0.4, t.lines);
t.h.event(result);
check('a second answer with no new meter does not borrow the old one', t.lines.length === 1, t.lines.length);
await sleep(90);
check('it is written after a moment, without a meter', t.lines.length === 2 && t.lines[1].meter === null, t.lines[1]);
t = heardWith(5000);
t.h.event(result);
check('the result first: the line waits', t.lines.length === 0);
t.h.event(meter);
check('and is written when the meter comes', t.lines.length === 1 && t.lines[0].meter?.windows.five_hour.used === 0.1, t.lines);
t.h.event(result); t.h.flush();
check('a process that ends writes what it holds', t.lines.length === 2);
t.h.flush();
check('once', t.lines.length === 2);
t = heardWith(10);
const broken = usage.listener(() => { throw new Error('no'); }, { save: (l) => t.lines.push(l), wait: 10 });
broken.event(meter); broken.event(result);
check('a caller that cannot say what the call was for still gets its counts logged', t.lines.length === 1 && t.lines[0].out === 6000, t.lines);

// ---- the log on disk, and what it adds up to
check('nothing logged reads as nothing', usage.read().length === 0 && /No calls logged/.test(usage.report(usage.summary(usage.read()))));
usage.write({ why: 'answer', chat: 'c1', turn: 1, ...u, meter: null });
usage.write({ why: 'answer', chat: 'c1', turn: 2, cut: true, ...u, meter: m });
usage.write({ why: 'ahead-part', chat: 'c1', turn: 3, ...u, out: 1000, meter: null });
fs.appendFileSync(path.join(process.env.TUTOR_USAGE, 'calls.jsonl'), 'half a line that was cut off\n');
const lines = usage.read();
check('lines are read back, each with its time and build; a broken line is passed over', lines.length === 3 && !!lines[0].at && 'build' in lines[0], lines.length);
const s = usage.summary(lines);
check('the sum is by what the calls were for', s.calls === 3 && s.by.answer.calls === 2 && s.by.answer.out === 12000 && s.by.answer.cut === 1 && s.by['ahead-part'].out === 1000, s.by);
check('and keeps the meter last reported', s.meter?.windows.seven_day.used === 0.4, s.meter);
const text = usage.report(s);
check('the report says the weekly share as a percent', /seven day: 40% used/.test(text) && /answer\s+2/.test(text), text);
const id = usage.keepPrompt('the prompt, version one');
check('a prompt is kept once under its id', id === usage.promptId('the prompt, version one') && fs.readFileSync(path.join(process.env.TUTOR_USAGE, 'prompts', id + '.md'), 'utf8') === 'the prompt, version one'
  && usage.keepPrompt('the prompt, version one') === id && fs.readdirSync(path.join(process.env.TUTOR_USAGE, 'prompts')).length === 1);

// ---- a real call (the stand-in for Claude Code): it leaves its line
const before = usage.read().length;
const r = await ask({ content: [{ type: 'text', text: 'one' }], cwd: scratch, why: 'course-plan', system: 'plan a course' });
const last = usage.read().slice(before);
check('a call through ask() is logged once, with what it was for, its model and its counts',
  !r.error && last.length === 1 && last[0].why === 'course-plan' && last[0].model === 'opus' && last[0].effort === 'high' && last[0].out === 2500
  && last[0].thinking === 1800 && last[0].cached === 30000 && last[0].prompt === usage.promptId('plan a course'), last);
check('and with the meter Claude Code sent beside it', last[0]?.meter?.windows.seven_day.used === 0.25, last[0]?.meter);
const gone = await ask({ content: [{ type: 'text', text: 'two' }], cwd: scratch, resume: '11111111-2222-4333-8444-555555555555', why: 'course-plan' });
const two = usage.read().slice(before + 1);
check('a call that had to be made twice leaves both: the one that failed and the one that answered',
  !gone.error && two.length === 2 && two[0].ok === false && two[1].ok === true && two[1].why === 'course-plan', two);

fs.rmSync(scratch, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
