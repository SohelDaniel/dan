// The count of collisions and of moves without need (tools/transitions.mjs), on made-up traces whose answer is
// known: a push when a thing arrives, a jump, what must not be counted (a thing that follows a number the script
// moves, a thing the script has just changed, a camera's move), a brief collision and one that stays. And the
// engine's side (markup/trace.hpp): a trace changes nothing in the layout report, and is what the tool reads.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { count, numbers, total, kindOf, shape, STEP, SHORT, THROUGH } from '../tools/transitions.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- a trace as the engine writes one, made from the stage as it stands at each tenth of a second:
// at(t) gives { ink: { key: [x, y, w, h] }, lines: { key: text }, overlaps, messages, scale }. Only what changed is written.
const body = (id) => `0\t${id}\tbox '${id}'`;
const FRAME = '6\t\tthe plot';
function traceOf(seconds, at) {
  const out = [];
  let ink = {}, lines = {}, said = '', scale = null, stretch = 0;
  for (let i = 1; i <= Math.round(seconds / STEP); i++) {
    const s = at(i / 10);
    out.push(`S\t${(i / 10).toFixed(2)}\t100.0\t${s.overlaps ?? 0}`);
    if ((s.stretch ?? 0) !== stretch) { stretch = s.stretch; out.push('P'); }
    if (s.scale !== undefined && s.scale !== scale) { scale = s.scale; out.push(`Z\t${scale.toFixed(3)}`); }
    const now = (s.messages ?? []).map((m) => '\t' + m).join('');
    if (now !== said) { out.push('M' + now); said = now; }
    for (const [k, v] of Object.entries(s.ink ?? {})) if (String(ink[k]) !== String(v)) out.push(`I\t${k}\t${v.join('\t')}`);
    for (const k of Object.keys(ink)) if (!(k in (s.ink ?? {}))) out.push(`X\t${k}`);
    for (const [k, v] of Object.entries(s.lines ?? {})) if (lines[k] !== v) out.push(`L\t${k}\t${v}`);
    for (const k of Object.keys(lines)) if (!(k in (s.lines ?? {}))) out.push(`Y\t${k}`);
    ink = s.ink ?? {}; lines = s.lines ?? {};
  }
  return out.join('\n') + '\n';
}
const box = (x, y = 100, w = 80, h = 40) => [x, y, w, h];
// from `a` to `b` between the moments t0 and t1, in equal steps
const slide = (t, t0, t1, a, b) => (t <= t0 ? a : t >= t1 ? b : a + ((b - a) * (t - t0)) / (t1 - t0));

// ---- a push: b arrives at 2 s and a, which stood, is moved 60 px in three steps
{
  // b's line is written at 1 s and b waits for its word until 2 s: the line is no arrival, the thing is
  const lines = (t) => ({ 'mark a': 'mark a box', ...(t >= 1.0 ? { 'mark b': 'mark b box' } : {}) });
  const r = count(traceOf(4, (t) => ({ lines: lines(t), ink: { [body('a')]: box(slide(t, 2.0, 2.3, 100, 160)), ...(t >= 2.0 ? { [body('b')]: box(300) } : {}) } })));
  const s = r.shuffles[0];
  check('a thing moved as another arrives is one shuffle: who, how far, set off by the arrival', r.shuffles.length === 1 && String(s?.who) === 'a' && Math.abs(s.far - 60) < 0.01 && s.why === 'an arrival', r.shuffles);
  check('eased over three steps: not a jump, and nothing was resized', s && !s.jump && !s.rescale, s);
  check('an arrival is when a thing comes onto the stage, not when its line is written: two moments, one pushes', r.moments === 2 && r.pushed === 1, [r.moments, r.pushed]);
  check('a lesson\'s few numbers', numbers(r).shuffles === 1 && numbers(r).pushed === 1 && numbers(r).arrivals === 2 && numbers(r).jumps === 0, numbers(r));
}

// ---- a jump: the same push made in one step
{
  const lines = { 'mark a': 'mark a box', 'mark b': 'mark b box' };
  const r = count(traceOf(4, (t) => ({ lines, ink: { [body('a')]: box(t > 2.0 ? 130 : 100), ...(t >= 2.0 ? { [body('b')]: box(300) } : {}) } })));
  check('a move made in one step is a jump', r.shuffles.length === 1 && r.shuffles[0].jump === true && numbers(r).jumps === 1, r.shuffles);
  // the engine's own ease: each frame a seventh of what is left (smoothApproach at 9, sixty frames a second), so
  // 59% of the way lies between the first two samples. That is eased, whichever way its hundredths are rounded
  const eased = (t) => (t <= 2.0 ? 100 : 160 - 60 * Math.exp(-9 * (t - 2.0)));
  const e = count(traceOf(4, (t) => ({ lines, ink: { [body('a')]: box(Math.round(eased(t) * 10) / 10 + (t > 2.05 && t < 2.15 ? 0.6 : 0)), ...(t >= 2.0 ? { [body('b')]: box(300) } : {}) } })));
  check('a move eased as the engine eases is no jump, though most of it is over in a tenth of a second', e.shuffles.length === 1 && e.shuffles[0].jump === false, e.shuffles);
}

// ---- what the script moves is not the layout's: a follows the number k, c names nothing and is pushed
{
  const r = count(traceOf(5, (t) => ({
    lines: { 'param k': `param k value=${slide(t, 2, 3, 1, 2).toFixed(2)}`, 'mark a': 'mark a dot x={k * 2}', 'mark c': 'mark c dot x=3' },
    ink: { [body('a')]: box(slide(t, 2, 3, 100, 200)), [body('c')]: box(slide(t, 2, 3, 400, 500), 300) },
  })));
  check('a thing drawn from a number the script moves is not counted; a thing beside it that names nothing is', r.shuffles.length === 1 && String(r.shuffles[0].who) === 'c', r.shuffles);
  check('set off by a change, when nothing arrived', r.shuffles[0]?.why === 'a change', r.shuffles[0]);
}

// ---- a thing the script has just changed may still be easing to its new place; two seconds later a move is the layout's
{
  const r = count(traceOf(6, (t) => ({
    lines: { 'mark a': t >= 2.0 ? 'mark a box value=5' : 'mark a box value=1' },
    ink: { [body('a')]: box(slide(t, 4.0, 4.3, slide(t, 2.0, 2.4, 100, 160), 220)) },
  })));
  check('not counted in the second after its own line changed, counted later', r.shuffles.length === 1 && Math.abs(r.shuffles[0].t0 - 4.0) < 0.01, r.shuffles);
}

// ---- a camera's move is on purpose: nothing is counted for three seconds after its line, not the plot's frame either
{
  const moved = (t) => slide(t, 2.0, 3.0, 100, 300);
  const r = count(traceOf(8, (t) => ({
    lines: { schema: 'schema axes', 'mark a': 'mark a dot x=1', ...(t >= 2.0 ? { camera: 'camera zoom=2' } : {}) },
    ink: { [body('a')]: box(moved(t)), [FRAME]: [moved(t), 70, 1000, 500] },
  })));
  check('after a camera line nothing that moves is the layout\'s doing', r.shuffles.length === 0 && r.frameMoves === 0, [r.shuffles, r.frameMoves]);
}

// ---- small travel is nothing; a change of size about its own middle is a move, with the picture resized
{
  const lines = { 'mark a': 'mark a box', 'mark b': 'mark b box' };
  const shrunk = (t) => { const w = slide(t, 4.0, 4.2, 80, 60), h = slide(t, 4.0, 4.2, 40, 30); return [340 - w / 2, 120 - h / 2, w, h]; };
  const r = count(traceOf(6, (t) => ({ lines, ink: { [body('a')]: box(slide(t, 2.0, 2.2, 100, 105)), [body('b')]: shrunk(t) } })));
  check('5 px is not a move; a thing a quarter smaller is, and counts as resized', r.shuffles.length === 1 && String(r.shuffles[0].who) === 'b' && r.shuffles[0].rescale === true, r.shuffles);
}

// ---- the whole stage drawn at another scale: no box says so (a box is as laid out), the trace's Z line does
{
  const lines = { 'mark a': 'mark a box' };
  const stands = (t) => (t >= 1.0 ? { [body('a')]: box(100) } : {});
  const one = (scale) => count(traceOf(12, (t) => ({ lines, ink: stands(t), scale: scale(t) })));
  const later = one((t) => slide(t, 6.0, 6.4, 1.4, 1.2));
  check('drawn smaller five seconds after its first content: one resize, from 1.4 to 1.2, and no thing moved',
    later.resizes.length === 1 && Math.abs(later.resizes[0].from - 1.4) < 1e-6 && Math.abs(later.resizes[0].to - 1.2) < 1e-6 && Math.abs(later.resizes[0].t0 - 6.0) < 0.11 && later.shuffles.length === 0, later.resizes);
  check('a lesson\'s numbers and a group\'s sum carry it', numbers(later).resizes === 1 && numbers(later).resizesInside === 1 && total([later, later]).resizes === 2 && total([later, one(() => 1)]).lessonsResized === 1, numbers(later));
  // a part of the script begins at 6 s: what it holds is known from then, and a stage that looks ahead pulls back at once
  const opens = count(traceOf(12, (t) => ({ lines, ink: stands(t), stretch: t >= 6.0 ? 1 : 0, scale: slide(t, 6.0, 6.5, 1.4, 1.2) })));
  const inside = count(traceOf(12, (t) => ({ lines, ink: stands(t), stretch: t >= 6.0 ? 1 : 0, scale: slide(t, 8.0, 8.5, 1.4, 1.2) })));
  check('a resize as a part of the script begins is counted apart from one inside a part',
    opens.resizes.length === 1 && opens.resizes[0].opens === true && numbers(opens).resizesInside === 0 && inside.resizes[0].opens === false && numbers(inside).resizesInside === 1 &&
    total([opens, inside]).resizes === 2 && total([opens, inside]).resizesInside === 1 && total([opens, inside]).lessonsResized === 1, [opens.resizes, inside.resizes]);
  check('the scale settling on a scene\'s first content is none', one((t) => slide(t, 1.0, 1.8, 1.0, 1.4)).resizes.length === 0, one((t) => slide(t, 1.0, 1.8, 1.0, 1.4)).resizes);
  check('under two percent is none', one((t) => slide(t, 6.0, 6.2, 1.4, 1.38)).resizes.length === 0, one((t) => slide(t, 6.0, 6.2, 1.4, 1.38)).resizes);
  check('two changes apart in time are two', one((t) => (t < 8 ? slide(t, 4.0, 4.3, 1.4, 1.2) : slide(t, 9.0, 9.3, 1.2, 1.0))).resizes.length === 2, null);
  // another scene begins at 6 s: the old thing goes, the new one comes at 7 s, and the scale goes to what suits it
  const next = count(traceOf(12, (t) => ({
    lines: t < 6.0 ? { title: 'title "one"', 'mark a': 'mark a box' } : { title: 'title "two"', 'mark b': 'mark b box' },
    ink: t < 6.0 ? stands(t) : t >= 7.0 ? { [body('b')]: box(300) } : {}, scale: slide(t, 6.9, 7.6, 1.4, 1.0),
  })));
  check('another scene\'s first content has its own first moments', next.resizes.length === 0, next.resizes);
  // a plot that holds nothing but a curve is no empty stage: a stroke is content too
  const curve = count(traceOf(12, (t) => ({
    lines: { 'mark f': 'mark f path fn={x}' }, ink: t >= 1.0 ? { '2\tf\tcurve \'f\'': box(100) } : {}, scale: slide(t, 6.0, 6.4, 1.4, 1.2),
  })));
  check('a resize of a stage that holds only a curve is one', curve.resizes.length === 1 && Math.abs(curve.resizes[0].to - 1.2) < 1e-6, curve.resizes);
}

// ---- two things pushed together are one shuffle; a push two seconds later is another
{
  const lines = { 'mark a': 'mark a box', 'mark b': 'mark b box' };
  const r = count(traceOf(8, (t) => ({ lines, ink: { [body('a')]: box(slide(t, 5.0, 5.3, slide(t, 2.0, 2.3, 100, 150), 100)), [body('b')]: box(slide(t, 2.1, 2.4, 300, 350), 200) } })));
  check('moves close in time are one shuffle of two things; a later one is its own', r.shuffles.length === 2 && String(r.shuffles[0].who) === 'a,b' && String(r.shuffles[1].who) === 'a', r.shuffles);
}

// ---- collisions: brief as something arrives, one that stays, and a note that is no overlap
{
  const lines = { 'mark f': 'mark f tex', 'mark g': 'mark g path' };
  const r = count(traceOf(12, (t) => {
    const brief = t >= 2.0 && t < 2.2, stays = t >= 5.0 && t < 8.0, note = t >= 10.0 && t < 10.5;
    return { lines, ink: { [body('g')]: box(100), ...(t >= 2.0 ? { [body('f')]: box(100, 20) } : {}) }, overlaps: brief || stays || note ? 1 : 0,
      messages: brief ? ["formula 'f' overlaps the plot"] : stays ? ["curve 'g' overlaps name of 'R'", "12 things on stage at once; a scene reads best with 3 to 6"] : note ? ["9 things on stage at once; a scene reads best with 3 to 6"] : [] };
  }));
  const [a, b] = r.collisions;
  check('two collisions; the note on crowding is none', r.collisions.length === 2, r.collisions);
  check('the brief one: two bodies, a fifth of a second, as something arrives', a?.kind === 'two bodies' && Math.abs(a.dur - 0.2) < 1e-9 && a.moving === true && a.dur < SHORT, a);
  check('the one that stays: a name, three seconds, with nothing arriving; its messages without the note', b?.kind === 'a name' && Math.abs(b.dur - 3.0) < 1e-9 && b.moving === false && b.messages.length === 1, b);
  const n = numbers(r);
  check('counted by the moment: 2 of two bodies, 30 of a name only; one brief, one lasting', n.bodies === 2 && n.named === 30 && n.brief === 1 && n.lasting === 1, n);
  check('which kind stands longest: the lesson\'s own names and numbers taken out', r.standing["curve X overlaps name of X"] === 30 && r.standing['formula X overlaps the plot'] === 2, r.standing);
}

// ---- a hidden thing's ghost: the checker still counts its name and its stroke; the trace marks such a message
{
  const lines = { 'mark f': 'mark f path', 'mark p': 'mark p dot' };
  const r = count(traceOf(6, (t) => {
    const ghost = t >= 1.0 && t < 3.0, full = t >= 4.0 && t < 5.0;
    return { lines, ink: { [body('p')]: box(100) }, overlaps: ghost || full ? 1 : 0,
      messages: ghost ? ["~curve 'f' overlaps name of 'old'"] : full ? ["curve 'f' overlaps name of 'p'", "~curve 'f' overlaps name of 'old'"] : [] };
  }));
  const n = numbers(r);
  check('an overlap with a ghost is an overlap, counted apart: 30 moments of a name, 10 of them with both drawn in full, 20 with a ghost only', n.named === 30 && n.names === 10 && n.ghosts === 20, n);
  check('the kinds that stand longest are of things drawn in full; a collision\'s messages carry no mark', r.standing['curve X overlaps name of X'] === 10 && r.collisions.every((c) => c.messages.every((m) => m[0] !== '~')) && kindOf("~curve 'f' overlaps name of 'old'") === 'a name', [r.standing, r.collisions]);
}

// ---- a line through a thing: the checker says so and does not count it an overlap; counted apart, wherever it stands
{
  const lines = { 'mark f': 'mark f tex', 'mark g': 'mark g line' };
  const r = count(traceOf(10, (t) => {
    const alone = t >= 1.0 && t < 4.0, withName = t >= 4.0 && t < 6.0;
    return { lines, ink: { [body('g')]: box(100), [body('f')]: box(100, 20) }, overlaps: withName ? 1 : 0,
      messages: alone ? ["line 'g' passes through formula 'f'"] : withName ? ["line 'g' passes through formula 'f'", "line 'g' overlaps name of 'p'"] : [] };
  }));
  const n = numbers(r);
  check('a line through a formula is counted in every moment it stands, with another overlap beside it or alone', n.through === 50, n);
  check('it is no collision and no two bodies: the one collision is the name\'s, two seconds of it', r.collisions.length === 1 && r.collisions[0].kind === 'a name' && n.bodies === 0 && n.named === 20 && r.collisions[0].messages.length === 1, r.collisions);
  check('and it is among the kinds that stand longest, by its own moments', r.standing['line X passes through formula X'] === 50, r.standing);
  check('over lessons it is a share of all moments', Math.abs(total([r]).through - 0.5) < 1e-9, total([r]).through);
}

// ---- why a name is stood on: the trace's W lines, counted by the moment, a ghost's left out
{
  const out = [];
  for (let i = 1; i <= 40; i++) {
    out.push(`S\t${(i / 10).toFixed(2)}\t97.0\t${i <= 30 ? 2 : 0}`);
    if (i === 1) out.push("M\tdot 'b' overlaps name of 'a'\tcurve 'f' overlaps name of 'p'\t~curve 'f' overlaps name of 'old'",
      "W\tfixed\tthe name of a dot in numberline\tdot 'b'\tname of 'a'\tfar\t\tcurve 'f'\tname of 'p'\t~nowhere\t\tcurve 'f'\tname of 'old'");
    if (i === 11) out.push("M\tdot 'b' overlaps name of 'a'", "W\tfixed\tthe name of a dot in numberline\tdot 'b'\tname of 'a'");
    if (i === 31) out.push('M', 'W');
  }
  const r = count(out.join('\n') + '\n');
  check('each cause is counted by the moments it stands: a fixed name 30, with which kind of name; a free spot far 10, with what lies on what',
    r.causes.fixed === 30 && r.causes['fixed\tthe name of a dot in numberline'] === 30 && r.causes.far === 10 && r.causes['far\tcurve X overlaps name of X'] === 10, r.causes);
  check('a ghost\'s overlap has no cause counted, and nothing is counted once the overlap is gone', r.causes.nowhere === undefined && Object.values(r.causes).every((n) => n <= 30), r.causes);
  check('over lessons the causes are shares of all moments', Math.abs(total([r, r]).causes.fixed - 0.75) < 1e-9, total([r, r]).causes);
}

// ---- a 3D view: its camera turns everything, so its lesson is left out of the count of moves
{
  const r = count(traceOf(4, (t) => ({ lines: { schema: 'schema space x=[0, 4]', 'mark a': 'mark a dot x=1' }, ink: { [body('a')]: box(100 + 40 * t) } })));
  check('a lesson with a 3D view is known as one, and brings no moves to the sums', r.space === true && numbers(r).shuffles === 0 && total([r]).flat === 0 && total([r]).shuffles === 0, [r.space, numbers(r)]);
}

// ---- the words
check('a message is about two bodies, a name, the screen\'s edge, or is no overlap',
  kindOf("formula 'f' overlaps the plot") === 'two bodies' && kindOf("line 'L' passes through formula 'E'") === THROUGH &&
  kindOf("dot 'a3' overlaps name of 'a2'") === 'a name' && kindOf("pointer 'av' overlaps the axis numbers") === 'a name' && kindOf("link a->b overlaps label of link a->c") === 'a name' &&
  kindOf("value of 'A' runs 15px off the screen") === 'off the screen' && kindOf("name of 'v' is 62px from dot 'v'") === null && kindOf('9 things on stage at once; a scene reads best with 3 to 6') === null);
check('a kind is its message without one lesson\'s names and numbers', shape("name of 'v' is 62px from dot 'v'") === 'name of X is Npx from dot X' && shape('box a overlaps label of link a->b') === 'box a overlaps label of link');

// ---- sums over lessons
{
  const lines = { 'mark a': 'mark a box', 'mark b': 'mark b box' };
  const push = count(traceOf(6, (t) => ({ lines, ink: { [body('a')]: box(slide(t, 2.0, 2.3, 100, 160)), ...(t >= 2.0 ? { [body('b')]: box(300) } : {}) } })));
  const still = count(traceOf(6, () => ({ lines, ink: { [body('a')]: box(100) } })));
  const n = total([push, still]);
  check('two lessons of six seconds: a fifth of a minute, one shuffle, one of three arrivals pushes', Math.abs(n.minutes - 0.2) < 1e-9 && n.lessons === 2 && n.shuffles === 1 && n.arrivals === 3 && n.pushed === 1 && n.byWhy['an arrival'] === 1, n);
}

// ---- the engine: tracing changes nothing in the report, and writes what the tool reads
const tutor = path.join(root, process.platform === 'win32' ? 'tutor.exe' : 'tutor');
if (fs.existsSync(tutor)) {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-trace-'));
  const trace = path.join(tmp, 'a.trace');
  const run = (...args) => spawnSync(tutor, args, { cwd: root, encoding: 'utf8' });
  const plain = run('scripts/derivative.dan', '--layout-report', '-');
  const traced = run('scripts/derivative.dan', '--layout-report', '-', '--trace', trace);
  check('the layout report is the same, byte for byte, with a trace and without', plain.status === 0 && plain.stdout.length > 100 && plain.stdout === traced.stdout, [plain.status, traced.status]);
  const text = fs.existsSync(trace) ? fs.readFileSync(trace, 'utf8') : '';
  const report = JSON.parse(plain.stdout.trim().split('\n').pop());
  const times = text.split('\n').filter((l) => l.startsWith('S\t')).map((l) => Number(l.split('\t')[1]));
  check('a sample every tenth of a second, to the report\'s last look', times.length > 4 * report.samples.length && Math.abs(times.at(-1) - report.samples.at(-1)[0]) < 0.05 && times.every((t, i) => i === 0 || Math.abs(t - times[i - 1] - STEP) < 0.02), [times.length, report.samples.length, times.at(-1)]);
  const r = count(text);
  check('a lesson\'s numbers carry the report\'s own count of names that changed side', numbers({ ...count(text), report }).flips === report.labelFlips && numbers(count(text)).flips === 0, [report.labelFlips]);
  check('the tool reads it: every sample, the dot P coming onto the stage, the scene\'s own lines', r.samples === times.length && /^I\t0\tp\t/m.test(text) && /^L\tmark p\tmark p dot /m.test(text) && r.moments >= 2, [r.samples, r.moments]);
  // off real time a formula is waited for wherever it is sized: a script plays the same whether the formula cache
  // (kept in the folder the engine runs from) is empty or full. It used to be sized frames late the first time.
  const fresh = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-trace-cold-'));
  const played = ['cold', 'warm'].map((name) => {
    const out = path.join(tmp, name);
    spawnSync(tutor, [path.join(root, 'chat/examples/derivative.dan'), '--layout-report', out + '.json', '--trace', out], { cwd: fresh, encoding: 'utf8' });
    return fs.existsSync(out) ? fs.readFileSync(out, 'utf8') : name;
  });
  const cached = fs.existsSync(path.join(fresh, '.tutor_cache', 'tex')) ? fs.readdirSync(path.join(fresh, '.tutor_cache', 'tex')).length : 0;
  check('with an empty formula cache a script plays as with a full one: the same trace', cached > 0 && played[0].length > 1000 && played[0] === played[1], [cached, played[0].length, played[1].length]);
  fs.rmSync(fresh, { recursive: true, force: true });
  // two dots stacked on a number line: the upper one stands on the lower one's name. With the lower one hidden its
  // name is a ghost's, and the trace says so
  const stacked = path.join(tmp, 'stacked.dan');
  fs.writeFileSync(stacked, ['schema numberline prop=v range=[0,10] bin=1', 'mark a1 dot v=5 label="one"', 'mark a2 dot v=5 label="two"', 'Say: Two dots on one spot.', 'hide a1', 'Say: The first is hidden now.', 'wait 1s', ''].join('\n'));
  run(stacked, '--layout-report', path.join(tmp, 'stacked.json'), '--trace', trace);
  const said = fs.readFileSync(trace, 'utf8').split('\n').filter((l) => l.startsWith('M\t')).map((l) => l.split('\t').slice(1));
  const about = (m) => /dot 'a2' overlaps name of 'a1'/.test(m);
  const whys = fs.readFileSync(trace, 'utf8').split('\n').filter((l) => l.startsWith('W\t')).map((l) => l.split('\t').slice(1));
  check('and the trace says why that name is stood on: it is not the placer\'s to move (a number line keeps its names above their dots)',
    whys.some((w) => w[0] === 'fixed' && /dot in numberline/.test(w[1]) && w[2] === "dot 'a2'" && w[3] === "name of 'a1'") && whys.at(-1)[0] === '~fixed', whys.slice(0, 2));
  check('a name under a dot is said in full while its thing is shown, and marked once its thing is hidden',
    said.some((ms) => ms.some((m) => about(m) && m[0] !== '~')) && said.at(-1).some((m) => about(m) && m[0] === '~'), said.slice(-2));
  // a change still being proven is switched on by name; the report says what was on; a name that is none is refused
  const switched = run('scripts/derivative.dan', '--layout-report', '-', '--feature', 'names');
  check('the report says which features were on: none by default, the one asked for', JSON.parse(plain.stdout.trim().split('\n').pop()).features === '' && JSON.parse(switched.stdout.trim().split('\n').pop()).features === 'names', [switched.status]);
  const nope = run('scripts/derivative.dan', '--layout-report', '-', '--feature', 'nope');
  check('a feature that does not exist is refused in words', nope.status === 2 && /no feature is called "nope" \(there is: names, ahead, terms\)/.test(nope.stderr), [nope.status, nope.stderr.slice(-80)]);
  // a plot that holds nothing but a curve is no empty stage: the trace says where its stroke stands, and the stage
  // drawn smaller under it (six lines of formula arrive late) is a resize like any other
  const curved = path.join(tmp, 'curved.dan');
  fs.writeFileSync(curved, ['schema axes x=[0,4] y=[0,4]', 'mark f path fn={x*x/4} label=""', 'Say: One curve on its axes, and nothing else for a while.', 'wait 5s',
    'mark d tex tex="\\begin{aligned} a &= 1 \\\\ b &= 2 \\\\ c &= 3 \\\\ d &= 4 \\\\ e &= 5 \\\\ f &= 6 \\end{aligned}"', 'Say: Six lines arrive over it.', 'wait 1s', ''].join('\n'));
  run(curved, '--layout-report', path.join(tmp, 'curved.json'), '--trace', trace);
  const drawn = fs.readFileSync(trace, 'utf8');
  check('a curve\'s stroke is in the trace, and the stage resized over a plot that holds only a curve is counted',
    /^I\t2\tf\t/m.test(drawn) && count(drawn).resizes.length === 1, [/^I\t2\tf\t/m.test(drawn), count(drawn).resizes]);
  const alone = run('scripts/derivative.dan', '--trace', trace);
  check('a trace with no layout report is refused in words', alone.status === 2 && /--trace goes with --layout-report/.test(alone.stderr), [alone.status, alone.stderr.slice(-80)]);
  // a script as it arrives while a lesson is given, a beat at a time (--written): it ends in the picture of the
  // script played whole, as released and with the stage looking ahead (whose plan is of what has arrived so far)
  const endOf = (file) => {
    const lines = new Map(), ink = new Map();
    for (const l of fs.readFileSync(file, 'utf8').split('\n')) {
      const f = l.split('\t');
      if (f[0] === 'L') lines.set(f[1], f.slice(2).join('\t'));
      else if (f[0] === 'Y') lines.delete(f[1]);
      else if (f[0] === 'I') ink.set(f.slice(1, 4).join('\t'), f.slice(4).map(Number));
      else if (f[0] === 'X') ink.delete(f.slice(1, 4).join('\t'));
    }
    return { lines, ink };
  };
  const sameEnd = (a, b) => a.lines.size > 0 && a.lines.size === b.lines.size && [...a.lines].every(([k, v]) => b.lines.get(k) === v) &&
    a.ink.size === b.ink.size && [...a.ink].every(([k, box]) => b.ink.has(k) && box.every((x, i) => Math.abs(x - b.ink.get(k)[i]) < 1.5));
  for (const feature of ['', 'ahead']) {
    const differ = ['scripts/bank.dan', 'scripts/derivative.dan', 'scripts/backprop.dan'].filter((script) => {
      const switched = feature ? ['--feature', feature] : [];
      run(script, '--layout-report', path.join(tmp, 'whole.json'), '--trace', path.join(tmp, 'whole'), ...switched);
      run(script, '--layout-report', path.join(tmp, 'written.json'), '--trace', path.join(tmp, 'written'), '--written', '3.5', ...switched);
      return !sameEnd(endOf(path.join(tmp, 'whole')), endOf(path.join(tmp, 'written')));
    });
    check(`a script that arrives a beat at a time ends in the picture of the script played whole (${feature || 'as released'})`, differ.length === 0, differ);
  }
  // the scale is in the trace: a row that fills up has the whole stage drawn smaller, sentences after its first
  // content, and the tool counts that; a stage that looks ahead is at that scale from the start
  const fills = path.join(tmp, 'fills.dan');
  fs.writeFileSync(fills, ['mark a box label="one"', 'Say: One small box, drawn large, stands here for a while by itself.',
    ...['second', 'third', 'fourth', 'fifth', 'sixth'].map((n, i) => `mark b${i} box label="the ${n} box, with a long name"`),
    'Say: Five more arrive, and the row is full from one side of the stage to the other.', 'wait 2s'].join('\n') + '\n');
  const resizesWith = (...feature) => {
    run(fills, '--layout-report', path.join(tmp, 'fills.json'), '--trace', trace, ...feature);
    const text = fs.readFileSync(trace, 'utf8');
    return [count(text).resizes.length, text.split('\n').filter((l) => l.startsWith('Z\t')).length];
  };
  const [released, said1] = resizesWith(), [looking, said2] = resizesWith('--feature', 'ahead');
  check('the trace says the scale the stage is drawn at; a row that fills up is a resize as released, and none with the stage looking ahead',
    released === 1 && said1 > 2 && looking === 0 && said2 >= 1, [released, said1, looking, said2]);
  // the same row, filled by a second part of the script: nobody knows what a part holds before it begins, so the
  // stage that looks ahead is resized too, as the part begins; the trace says where that is
  fs.writeFileSync(fills, ['part "One box"', 'mark a box label="one"', 'Say: One small box, drawn large, stands here for a while by itself.', 'part "A full row"',
    ...['second', 'third', 'fourth', 'fifth', 'sixth'].map((n, i) => `mark b${i} box label="the ${n} box, with a long name"`),
    'Say: Five more arrive, and the row is full from one side of the stage to the other.', 'wait 2s'].join('\n') + '\n');
  run(fills, '--layout-report', path.join(tmp, 'fills.json'), '--trace', trace, '--feature', 'ahead');
  const parts = fs.readFileSync(trace, 'utf8');
  check('a part of the script that begins is in the trace, and a resize there is the new part\'s',
    parts.split('\n').filter((l) => l === 'P').length === 1 && count(parts).resizes.length === 1 && count(parts).resizes[0].opens === true, [count(parts).resizes]);
  const unplayed = run('scripts/derivative.dan', '--written', '3.5');
  check('--written with no layout report is refused in words', unplayed.status === 2 && /--written goes with --layout-report/.test(unplayed.stderr), [unplayed.status, unplayed.stderr.slice(-80)]);
  fs.rmSync(tmp, { recursive: true, force: true });
} else check('the engine is built beside the tests (make)', false, tutor);

console.log(failed ? `\n${failed} FAILED` : '\nall ok');
process.exit(failed ? 1 : 0);
