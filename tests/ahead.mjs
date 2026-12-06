// The next part, made ahead (chat/ahead.mjs): when one is wanted, what the fork is told, which words of the
// learner's it answers, what the usage log says became of it, and the guard that holds it back. And that the
// server makes, plays and drops it, and the page shows the meter.
//   node tests/ahead.mjs        (make test runs it)
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { GO_ON, nextWanted, aheadNote, fits, tappedNote, playedNote, guard } from '../chat/ahead.mjs';
import { outcomes, summary, report } from '../chat/usage.mjs';

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const part = (state) => ({ state, text: 'x' });

check('a lesson with a part begun and one to come wants its next part', nextWanted([part('now'), part('todo')]) && nextWanted([part('done'), part('todo')]) && nextWanted([part('done'), part('now')]));
check('a lesson not begun, one that is done, and a chat with no parts want none', !nextWanted([part('todo'), part('todo')]) && !nextWanted([part('done'), part('done')]) && !nextWanted([]));

const note = aheadNote(['About 90%', 'About 10%']);
check('with answers to tap, the fork is told to be right whichever is picked', note.includes('"About 90%", "About 10%"') && note.includes('whichever they chose') && note.includes('written ahead'), note);
check('with none, it is told nothing more than a "Continue." says', aheadNote([]) === '' && aheadNote() === '');

const made = { answers: ['About 90%', 'About 10%'] };
check('going on is what a part made ahead answers', fits(GO_ON, made) && GO_ON === 'Continue.');
check('and so is an answer it was written for', fits('About 10%', made) && !fits('About 50%', made));
check('a question, or anything else typed, is not', !fits('why is that?', made) && !fits('continue', made) && !fits(GO_ON, null));
check('the tutor is told which answer was tapped, and nothing when the learner just went on', tappedNote('About 10%').includes('tapped "About 10%"') && tappedNote(GO_ON) === '');
const late = playedNote('(The learner interrupted you. They had heard: "x".)', 'About 10%');
check('what happened before a part made ahead was played is told as being from before it', late.startsWith('(The part above was written ahead. This happened before it was played:)\n(The learner interrupted you.') && late.endsWith(tappedNote('About 10%')), late);
check('with nothing to tell, nothing is told', playedNote('', GO_ON) === '' && playedNote('', 'About 10%') === tappedNote('About 10%'));

// what became of the parts made ahead, from the usage log
const now = Date.parse('2026-12-05T12:00:00Z'), at = (h) => new Date(now - h * 3600e3).toISOString();
const call = (chat, turn, h, cost = 0.3) => ({ at: at(h), why: 'ahead', chat, turn, cost, running: cost * 3 }); // as a line is written: its own price, and Claude Code's running figure beside it
const mark = (chat, turn, h, m) => ({ at: at(h), why: 'ahead', chat, turn, mark: m });
let lines = [call('a', 2, 5), mark('a', 2, 4, 'played'), call('a', 3, 3), mark('a', 3, 2, 'dropped'), call('b', 2, 1), { at: at(1), why: 'answer', chat: 'a', turn: 1, cost: 0.25, running: 0.25 }];
let o = outcomes(lines);
check('each part made ahead is counted once, with what became of it', o.made === 3 && o.played === 1 && o.dropped === 1, o);
check('and what the dropped ones took is added up', Math.abs(o.wasted - 0.3) < 1e-9, o);
check('one given up before it answered has a mark and no call: made, dropped, nothing counted against it', outcomes([mark('c', 2, 1, 'dropped')]).dropped === 1 && outcomes([mark('c', 2, 1, 'dropped')]).wasted === 0);
check('only what is newer than asked for', outcomes(lines, now - 2.5 * 3600e3).made === 2, outcomes(lines, now - 2.5 * 3600e3));
const s = summary(lines);
check('the summary counts calls, not marks, and carries the outcomes', s.calls === 4 && s.by.ahead.calls === 3 && s.ahead.made === 3, s);
check('the report says it in a line', /parts made ahead: 3, 1 played, 1 not played \(\$0\.30 at list price\)/.test(report(s)), report(s));

// the guard
const meter = (used, resets = now / 1000 + 3600, status = 'allowed') => ({ at: at(0), why: 'answer', meter: { status, windows: { seven_day: { used, resets } } } });
check('with nothing known, parts are made ahead', guard([], now) === '' && guard(lines, now) === '');
check('with most of the week used, none is', guard([meter(0.85)], now) === '85% of the plan\'s limit is used this week', guard([meter(0.85)], now));
check('below that, they are', guard([meter(0.5)], now) === '');
check('a window that has started again no longer holds it', guard([meter(0.95, now / 1000 - 60)], now) === '');
check('the meter is the last one reported', guard([meter(0.95), meter(0.2)], now) === '' && guard([meter(0.2), meter(0.95)], now) !== '');
check('a limit that is reached holds it', guard([meter(0.3, undefined, 'rejected')], now).includes('limit is reached'));
const wasteful = [...Array(5)].flatMap((_, i) => [call('w', i, 30), mark('w', i, 29, 'dropped')]).concat([call('w', 9, 30), mark('w', 9, 29, 'played')]);
check('when most of what was made lately was not played, none is made', guard(wasteful, now).includes('5 of the last 6'), guard(wasteful, now));
check('a few thrown away do not stop it', guard(wasteful.slice(0, 6), now) === '');
check('nor do those of more than a week ago', guard(wasteful.map((l) => ({ ...l, at: new Date(now - 9 * 864e5).toISOString() })), now) === '');

// the server and the page have it
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8'), page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8');
check('the server makes the next part when one is played, takes it when the learner goes on, and marks what became of it',
  server.includes('makeAhead()') && server.includes('takeAhead(text, attached)') && server.includes("aheadMark(made, 'played')") && server.includes("aheadMark(made, 'dropped')"));
check('it asks the guard first, and whoever works on the tutor can turn it off', server.includes('guard(usage.read())') && server.includes('saved.developer?.ahead !== false'));
check('the page shows the meter in Settings, and under Settings\' name when a limit is nearly used', page.includes('id="meter"') && page.includes('meterNotes(now.usage)') && page.includes('info.usage?.windows.find((w) => w.high)'));
check('the server says which window is high by the guard\'s own bar', server.includes('high: w.used >= METER_HIGH'));

console.log(failed ? `${failed} FAILED` : 'ahead: all ok');
process.exit(failed ? 1 : 0);
