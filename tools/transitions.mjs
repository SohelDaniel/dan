// How often things on the stage collide, and how often the layout moves a thing the script did not touch:
// counted from a trace of a played script (markup/trace.hpp: ./tutor F --layout-report R --trace T). The layout
// report looks twice a second, and most collisions between things are over in a quarter of one.
//
//   node tools/transitions.mjs FILE.dan… | DIR    play each script (a folder: every .dan in it) and count
//     --sessions DIR   a folder of chats: a chat's turns joined in order are one lesson
//     --parts DIR      a folder of lessons kept as parts (1.dan, 2.dan, …), as the examples that come with the app are
//     --name NAME      what the lessons of the --sessions or --parts before it are called in the report
//     --kinds          which kinds of overlap stand longest
//     --why            why names are stood on: what the label placer knew of each (the trace's W lines)
//     --events N       the N largest shuffles and collisions, each with its lesson and moment
//     --json FILE      every lesson's numbers, to hold one engine against another
//     --tutor BIN      another build of the engine (it runs from its own folder)
//     --feature NAME   with a change that is still being proven switched on (./tutor --feature)
//     --written PACE   each script arriving a beat at a time, as in a lesson being given, the tutor writing PACE
//                      times as fast as the voice speaks (./tutor --written; measured: three to four). Played
//                      whole, a lesson says what a part played again looks like; so, what its first hearing did
//     --jobs N         lessons played at once (4)
//
// What each word means:
//   an arrival    a body comes onto the stage, or a link's line is written; arrivals within 0.3 s are one moment
//   a collision   a run of samples in which the checker counts an overlap. "Two bodies" when a message names
//                 two things themselves (a formula on the plot); "a name" when every message is about a name,
//                 a pointer's label, a value or the axis numbers
//   a line through a thing
//                 a line or a curve that runs through a body. The checker says so and does not count it an
//                 overlap, so it is counted apart, in every moment it stands, and makes no collision
//   a ghost       a hidden thing: faint, its body no longer ink, its name and its stroke still counted by the
//                 checker. An overlap with one is counted apart: "drawn in full" leaves those out
//   why           for a name that is stood on, what the label placer knew of it (Engine::nameOverlaps): fixed (not
//                 its to move), gliding (on its way to a chosen spot), blind (the thing is not in its world), or
//                 that a free spot stood near, far, wider than it looks, or nowhere
//   a move without need
//                 a body travels 8 px or more (or changes size by 3%) while the scene's own description of it,
//                 and of everything its line names, stays as it was: the layout moved it, not the script
//   a shuffle     such moves close together in time
//   a resize      the scale the whole stage is drawn at changes by 2% or more, later than a scene's first
//                 moments (a scene's first content is drawn large and the scale settles on it; a scene is
//                 over when the stage is empty). Every thing
//                 on the stage grows or shrinks at once, where it stands or not: a thing's box is as it is laid
//                 out and does not show it, so the trace says the scale itself (Z). One that begins within a
//                 second of a `part` or a `scene` line (the trace's P) is counted apart: a part is one answer of
//                 the tutor's, and what it holds is not known to anybody before it begins
//   a jump        a move made in one step (a tenth of a second), not eased: three quarters of the way or more
//                 between two samples. (The engine's own ease covers 59% of what is left in a tenth of a second:
//                 until 2026-12-26 the mark was 60%, and an eased move was a jump whenever rounding fell that way.)
//
// Lessons with a 3D view are left out of the count of moves: a turning camera moves everything on purpose.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

export const STEP = 0.1;   // seconds between two samples of a trace
export const SHORT = 1.0;  // a collision shorter than this is gone before it can be read
const NEW = 0.3;           // a thing that has just arrived is not a bystander yet (its box does not change as it comes in)
const OWN = 1.0;           // after its own line, or a line it names, changed: it may still be easing to its new place
const VIEW = 3.0;          // after a camera, schema or scene line changed, everything may be moving on purpose
const FAR = 8;             // px of travel that count as moved
const SIZE = 0.03;         // or this much change of size
const JUMP = 0.75;         // of a move's whole way in one step: made at once, not eased
const FIRST = 1.5;         // a scene's first moments: the scale is still settling on what first came
const CONTENT = '02';      // the kinds of ink that are a scene's content: a body, a stroke (a curve, a link)
const RESIZE = 0.02;       // of the scale: the whole picture drawn larger or smaller
const OPENS = 1.0;         // after a part or a scene of the script began: a resize that starts here is the new part's
const NAMES = ['name of', 'label of', 'pointer', 'value of', 'category of', 'axis numbers', 'key hints'];
const NEVER = -1e9;

const ghostly = (message) => message[0] === '~'; // the trace's mark: one of the two is a hidden thing's ghost
const plain = (message) => (ghostly(message) ? message.slice(1) : message);

// What a checker's message is about; null when it is no overlap (a note on crowding, a name far from its thing).
export const THROUGH = 'a line through a thing';
export function kindOf(message) {
  message = plain(message);
  if (message.includes('things on stage at once') || message.includes('px from')) return null;
  if (message.includes('off the screen')) return 'off the screen';
  if (message.includes('passes through')) return THROUGH;
  return NAMES.some((w) => message.includes(w)) ? 'a name' : 'two bodies';
}

// A message without the names and numbers of one lesson: "curve 'f' overlaps name of 'R'" and its like are one kind.
export const shape = (message) => plain(message).replace(/'[^']*'/g, 'X').replace(/[0-9]+(\.[0-9]+)?/g, 'N').replace(/link [^ ]+->[^ ]+/g, 'link');

const median = (list) => { const s = [...list].sort((a, b) => a - b), m = s.length >> 1; return s.length % 2 ? s[m] : (s[m - 1] + s[m]) / 2; };
const between = (times, a, b) => times.some((x) => a <= x && x <= b);
const ownerOf = (key) => key.split('\t')[1].split('[')[0]; // the mark a body's ink belongs to

// One lesson's trace, counted.
export function count(trace) {
  let t = 0, overlaps = 0, messages = [], whys = [];
  const causes = new Map(); // why a name is stood on, both things drawn in full: cause -> samples
  let was = new Map(), came = new Map(), went = new Set(), lines = []; // where each ink was; this sample's changes
  const first = new Map(), touched = new Map(), names = new Map(), born = new Map(); // by id: its line first stood, last changed, the ids it names, it came on stage
  const runs = new Map(), moves = [];                                 // a body on its way: { t0, from, to, step }
  const arrivals = [], changes = [], collisions = [], standing = new Map();
  let viewAt = NEVER, episode = null, samples = 0, overlapped = 0, bodies = 0, through = 0, inFull = 0, ghostOnly = 0, frameMoves = 0, space = false;
  let scale = 1, scaleWas = null, contentAt = null, resizing = null; // the stage's scale; when this scene's first content came
  let stretchAt = NEVER;                                             // when the last part or scene of the script began
  const resizes = [];
  const resized = () => {
    if (resizing && Math.abs(resizing.to / resizing.from - 1) >= RESIZE) resizes.push(resizing);
    resizing = null;
  };

  // when the script last changed a thing, or anything its line names
  const lastTouch = (id, depth = 0, seen = new Set()) => {
    if (seen.has(id) || depth > 3) return NEVER;
    seen.add(id);
    let last = touched.get(id) ?? NEVER;
    if (depth === 0) last = Math.max(last, (born.get(id) ?? first.get(id) ?? NEVER) + NEW - OWN);
    for (const other of names.get(id) ?? []) last = Math.max(last, lastTouch(other, depth + 1, seen));
    return last;
  };
  const close = (key, now) => {
    const run = runs.get(key);
    if (!run) return;
    runs.delete(key);
    const [x0, y0, w0, h0] = run.from, [x, y, w, h] = run.to;
    const far = Math.hypot(x - x0, y - y0);
    const ratio = w0 * h0 > 0 && w * h > 0 ? Math.sqrt((w * h) / (w0 * h0)) : 1;
    if (far >= FAR || Math.abs(ratio * ratio - 1) >= SIZE) moves.push({ t0: run.t0, t1: now, id: ownerOf(key), far, ratio, step: run.step });
  };
  const sample = () => {
    samples++;
    for (const [key, text] of lines) {
      const space1 = key.indexOf(' '), verb = space1 < 0 ? key : key.slice(0, space1);
      if (['camera', 'schema', 'scene'].includes(key.split('#')[0])) viewAt = t;
      if (!['mark', 'link', 'param', 'group'].includes(verb) || space1 < 0) continue;
      const id = key.slice(space1 + 1).split('#')[0];
      if (!first.has(id)) {
        first.set(id, t);
        if (verb === 'link') arrivals.push(t);
      } else {
        touched.set(id, t);
        changes.push(t);
      }
      names.set(id, new Set((text.match(/[A-Za-z_][A-Za-z0-9_]*/g) ?? []).filter((w) => w !== id)));
    }
    const now = new Map(was);
    for (const [key, box] of came) now.set(key, box);
    for (const key of went) now.delete(key);
    for (const [key, [x, y, w, h]] of now) {
      const before = was.get(key);
      if (!before) {
        if (key[0] === '0' && born.get(ownerOf(key)) !== t) { born.set(ownerOf(key), t); arrivals.push(t); }
        if (CONTENT.includes(key[0])) contentAt ??= t;
        continue;
      }
      const cx = x + w / 2, cy = y + h / 2, px = before[0] + before[2] / 2, py = before[1] + before[3] / 2;
      const step = Math.hypot(cx - px, cy - py);
      const moving = step > 0.5 || Math.abs(w - before[2]) + Math.abs(h - before[3]) > 0.5;
      if (key[0] === '6') {
        if (moving && t - viewAt > VIEW) frameMoves++;
      } else if (key[0] === '0') {
        const free = t - viewAt > VIEW && t - lastTouch(ownerOf(key)) > OWN;
        const run = runs.get(key);
        if (moving && free) {
          if (run) { run.to = [cx, cy, w, h]; run.step = Math.max(run.step, step); }
          else runs.set(key, { t0: t - STEP, from: [px, py, before[2], before[3]], to: [cx, cy, w, h], step });
        } else if (run && !free) runs.delete(key); // the script took it over: not the layout's move
        else close(key, t);
      }
    }
    for (const key of [...runs.keys()]) if (!now.has(key)) runs.delete(key);
    was = now;
    let empty = true; // nothing drawn on the stage: a scene has gone, and what comes next is first content again
    for (const key of now.keys()) if (CONTENT.includes(key[0])) { empty = false; break; }
    if (empty) contentAt = null;
    if (scaleWas !== null && Math.abs(scale - scaleWas) > 0.0015 && contentAt !== null && t - contentAt > FIRST) {
      resizing ??= { t0: t - STEP, from: scaleWas, opens: t - stretchAt <= OPENS + STEP / 2 };
      resizing.t1 = t; resizing.to = scale;
    } else resized();
    scaleWas = scale;
    const across = messages.filter((m) => kindOf(m) === THROUGH && !ghostly(m)); // counted apart: the checker's count leaves them out
    if (across.length) through++;
    for (const m of new Set(across.map(shape))) standing.set(m, (standing.get(m) ?? 0) + 1);
    const about = messages.filter((m) => kindOf(m) && kindOf(m) !== THROUGH);
    const kinds = new Set(about.map(kindOf));
    if (overlaps > 0 && kinds.size) {
      overlapped++;
      if (kinds.has('two bodies')) bodies++;
      const full = about.filter((m) => !ghostly(m));
      if (full.some((m) => kindOf(m) === 'a name')) inFull++;
      if (!full.length) ghostOnly++;
      for (const m of new Set(full.map(shape))) standing.set(m, (standing.get(m) ?? 0) + 1);
      const said = new Set();
      for (const w of whys) {
        if (w.ghost) continue;
        said.add(w.why);
        said.add(`${w.why}\t${w.why === 'fixed' ? w.detail : shape(`${w.a} overlaps ${w.b}`)}`);
      }
      for (const key of said) causes.set(key, (causes.get(key) ?? 0) + 1);
      episode ??= { t0: t, t1: t, messages: new Set(), kinds: new Set() };
      episode.t1 = t;
      for (const m of about) episode.messages.add(plain(m));
      for (const k of kinds) episode.kinds.add(k);
    } else if (episode) {
      collisions.push(episode);
      episode = null;
    }
  };

  let pending = false;
  for (const raw of trace.split('\n')) {
    const f = raw.split('\t');
    if (f[0] === 'S') {
      if (pending) sample();
      t = Number(f[1]); overlaps = Number(f[3]);
      came = new Map(); went = new Set(); lines = []; pending = true;
    } else if (f[0] === 'Z') scale = Number(f[1]);
    else if (f[0] === 'P') stretchAt = t;
    else if (f[0] === 'M') messages = f.slice(1).filter(Boolean);
    else if (f[0] === 'W') {
      whys = [];
      for (let i = 1; i + 3 < f.length; i += 4) whys.push({ ghost: ghostly(f[i]), why: plain(f[i]), detail: f[i + 1], a: f[i + 2], b: f[i + 3] });
    }
    else if (f[0] === 'I') came.set(f.slice(1, 4).join('\t'), f.slice(4, 8).map(Number));
    else if (f[0] === 'X') went.add(f.slice(1, 4).join('\t'));
    else if (f[0] === 'L') {
      lines.push([f[1], f.slice(2).join('\t')]);
      space ||= f[1].startsWith('schema') && raw.includes(' space');
    }
  }
  if (pending) sample();
  if (episode) collisions.push(episode);
  resized();
  for (const key of [...runs.keys()]) close(key, t);

  const jumped = (m) => m.step >= FAR && m.step >= JUMP * m.far;
  const shuffles = [];
  moves.sort((a, b) => a.t0 - b.t0 || a.t1 - b.t1 || (a.id < b.id ? -1 : a.id > b.id ? 1 : 0));
  for (const m of moves) {
    const last = shuffles.at(-1);
    if (last && m.t0 <= last.t1 + 0.3) {
      last.t1 = Math.max(last.t1, m.t1); last.who.add(m.id); last.far = Math.max(last.far, m.far); last.sizes.push(m.ratio); last.jump ||= jumped(m);
    } else shuffles.push({ t0: m.t0, t1: m.t1, who: new Set([m.id]), far: m.far, sizes: [m.ratio], jump: jumped(m) });
  }
  for (const s of shuffles) {
    s.why = between(arrivals, s.t0 - 1.0, s.t0 + 0.3) ? 'an arrival' : between(changes, s.t0 - 1.0, s.t0 + 0.3) ? 'a change' : 'nothing new';
    s.rescale = Math.abs(median(s.sizes) - 1) > 0.02;
    s.who = [...s.who].sort();
    delete s.sizes;
  }
  const moments = []; // arrivals within 0.3 s of each other are one moment
  for (const a of [...arrivals].sort((x, y) => x - y)) {
    if (moments.length && a - moments.at(-1)[1] <= 0.3) moments.at(-1)[1] = a;
    else moments.push([a, a]);
  }
  return {
    seconds: t, samples, overlapped, bodies, through, names: inFull, ghosts: ghostOnly, frameMoves, space,
    collisions: collisions.map((c) => ({
      t0: c.t0, dur: c.t1 - c.t0 + STEP, messages: [...c.messages].sort(),
      kind: c.kinds.has('two bodies') ? 'two bodies' : c.kinds.size === 1 && c.kinds.has('off the screen') ? 'off the screen' : 'a name',
      moving: between(arrivals, c.t0 - 1.0, c.t0 + 0.1) || between(changes, c.t0 - 1.0, c.t0 + 0.1) || shuffles.some((s) => s.t0 - 0.2 <= c.t0 && c.t0 <= s.t1 + 0.2),
    })),
    shuffles, resizes, moments: moments.length,
    pushed: moments.filter(([a, b]) => shuffles.some((s) => a - 0.3 <= s.t0 && s.t0 <= b + 1.0)).length,
    standing: Object.fromEntries(standing), causes: Object.fromEntries(causes),
  };
}

// A lesson's count as the few numbers one engine is held against another by.
export function numbers(r) {
  const brief = r.collisions.filter((c) => c.dur < SHORT);
  return {
    samples: r.samples, named: r.overlapped - r.bodies, bodies: r.bodies, through: r.through, names: r.names, ghosts: r.ghosts,
    brief: brief.length, lasting: r.collisions.length - brief.length,
    shuffles: r.space ? 0 : r.shuffles.length, jumps: r.space ? 0 : r.shuffles.filter((s) => s.jump).length,
    arrivals: r.space ? 0 : r.moments, pushed: r.space ? 0 : r.pushed,
    resizes: r.resizes.length, resizesInside: r.resizes.filter((z) => !z.opens).length, // (inside a part: not as it begins)
    flips: r.report?.labelFlips ?? 0, // a name changed side (the layout report's own count)
  };
}

// Several lessons' counts as one: what the report says of a group.
export function total(results) {
  const sum = (f) => results.reduce((a, r) => a + f(r), 0);
  const flat = results.filter((r) => !r.space);
  const collisions = results.flatMap((r) => r.collisions), brief = collisions.filter((c) => c.dur < SHORT);
  const shuffles = flat.flatMap((r) => r.shuffles);
  const samples = Math.max(sum((r) => r.samples), 1);
  const byWhy = {};
  for (const s of shuffles) byWhy[s.why] = (byWhy[s.why] ?? 0) + 1;
  const standing = {}, causes = {};
  for (const r of results) for (const [m, n] of Object.entries(r.standing)) standing[m] = (standing[m] ?? 0) + n;
  for (const r of results) for (const [m, n] of Object.entries(r.causes)) causes[m] = (causes[m] ?? 0) + n;
  return {
    lessons: results.length, minutes: sum((r) => r.seconds) / 60,
    overlapped: sum((r) => r.overlapped) / samples, bodies: sum((r) => r.bodies) / samples, named: sum((r) => r.overlapped - r.bodies) / samples,
    names: sum((r) => r.names) / samples, ghosts: sum((r) => r.ghosts) / samples, through: sum((r) => r.through) / samples,
    brief: brief.length, briefSeconds: brief.reduce((a, c) => a + c.dur, 0), briefMoving: brief.filter((c) => c.moving).length,
    lasting: collisions.length - brief.length, lessonsLasting: results.filter((r) => r.collisions.some((c) => c.dur >= SHORT)).length,
    flat: flat.length, flatMinutes: flat.reduce((a, r) => a + r.seconds, 0) / 60,
    shuffles: shuffles.length, byWhy, rescales: shuffles.filter((s) => s.rescale).length, jumps: shuffles.filter((s) => s.jump).length,
    things: shuffles.length ? median(shuffles.map((s) => s.who.length)) : 0, far: shuffles.length ? median(shuffles.map((s) => s.far)) : 0,
    arrivals: flat.reduce((a, r) => a + r.moments, 0), pushed: flat.reduce((a, r) => a + r.pushed, 0),
    frameSeconds: flat.reduce((a, r) => a + r.frameMoves, 0) * STEP,
    resizes: sum((r) => r.resizes.length), resizesInside: sum((r) => r.resizes.filter((z) => !z.opens).length),
    lessonsResized: results.filter((r) => r.resizes.some((z) => !z.opens)).length,
    flips: sum((r) => r.report?.labelFlips ?? 0),
    standing: Object.fromEntries(Object.entries(standing).map(([m, n]) => [m, n / samples])),
    causes: Object.fromEntries(Object.entries(causes).map(([m, n]) => [m, n / samples])),
  };
}

// ---------------------------------------------------------------------------------------- playing, and the report

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');

// Play one script through the engine; its layout report and its trace's count.
export function play(file, { tutor = path.join(ROOT, 'tutor'), box = os.tmpdir(), features = [], written = 0 } = {}) {
  const trace = path.join(box, `trace-${process.pid}-${Math.random().toString(36).slice(2)}`);
  return new Promise((done) => {
    const how = [...features.flatMap((name) => ['--feature', name]), ...(written > 0 ? ['--written', String(written)] : [])];
    const engine = spawn(tutor, [path.resolve(file), '--layout-report', '-', '--trace', trace, ...how], { cwd: path.dirname(tutor), stdio: ['ignore', 'pipe', 'pipe'] });
    let out = '', err = '';
    engine.stdout.on('data', (d) => { out += d; });
    engine.stderr.on('data', (d) => { err += d; });
    engine.on('error', (e) => done({ error: String(e.message) }));
    engine.on('close', () => {
      try {
        const report = JSON.parse(out.trim().split('\n').pop());
        const counted = count(fs.readFileSync(trace, 'utf8'));
        done({ report, ...counted });
      } catch (e) { done({ error: (err || out || String(e)).slice(-300) }); }
      fs.rmSync(trace, { force: true });
    });
  });
}

// Play many, a few at once; the answers in the order asked.
export async function playAll(files, { jobs = 4, ...how } = {}) {
  const results = new Array(files.length);
  let next = 0;
  await Promise.all(Array.from({ length: Math.max(1, Math.min(jobs, files.length)) }, async () => {
    while (next < files.length) { const i = next++; results[i] = await play(files[i], how); }
  }));
  return results;
}

const turnsOf = (dir) => (fs.existsSync(dir) ? fs.readdirSync(dir).filter((f) => /\.(dan|txt)$/.test(f)).sort() : []);
const joined = (dir, files) => files.map((f) => fs.readFileSync(path.join(dir, f), 'utf8') + '\n').join('');

// The lessons of a folder of chats, or of a folder of lessons kept as parts: each written as one script into `box`.
function gathered(root, kind, name, box) {
  const lessons = [];
  for (const one of fs.readdirSync(root).sort()) {
    const dir = kind === 'sessions' ? path.join(root, one, 'turns') : path.join(root, one);
    if (!fs.existsSync(dir) || !fs.statSync(dir).isDirectory()) continue;
    const files = kind === 'sessions' ? turnsOf(dir) : fs.readdirSync(dir).filter((f) => /^\d+\.dan$/.test(f)).sort((a, b) => parseInt(a) - parseInt(b));
    const text = joined(dir, files);
    if (!files.length || !/say/i.test(text)) continue;
    const file = path.join(box, `${name}-${one}.dan`);
    fs.writeFileSync(file, text);
    lessons.push({ group: name, name: one, file });
  }
  return lessons;
}

function said(name, n) {
  const pct = (x) => (100 * x).toFixed(1) + '%';
  const lines = [`\n== ${name}: ${n.lessons} lessons, ${n.minutes.toFixed(0)} minutes of stage time`,
    `  an overlap on the stage in ${pct(n.overlapped)} of moments: two bodies on each other ${pct(n.bodies)}, only a name ${pct(n.named)}`,
    `    a name stood on with both things drawn in full: ${pct(n.names)}; overlaps with a hidden thing's ghost and nothing else: ${pct(n.ghosts)}`,
    `    a line through a thing (no overlap by the checker's count): ${pct(n.through)}`,
    `    names changed side ${n.flips} times`,
    `  collisions under ${SHORT} s: ${n.brief}, ${(n.brief / Math.max(n.minutes, 1e-9)).toFixed(2)} a minute, ${n.brief ? (n.briefSeconds / n.brief).toFixed(2) : 0} s each; ${n.briefMoving} of them as something arrives, changes or is moved`,
    `  collisions of ${SHORT} s or more: ${n.lasting}, in ${n.lessonsLasting} of ${n.lessons} lessons`,
    `  moves without need (${n.flat} lessons with no 3D view, ${n.flatMinutes.toFixed(0)} minutes): ${n.shuffles} shuffles, ${(n.shuffles / Math.max(n.flatMinutes, 1e-9)).toFixed(2)} a minute`];
  if (n.shuffles) lines.push(`    things moved in one: median ${n.things}; farthest travel: median ${n.far.toFixed(0)} px`,
    `    set off by: ${Object.entries(n.byWhy).sort((a, b) => b[1] - a[1]).map(([k, v]) => `${k} ${v}`).join(', ')}; things changed size in ${n.rescales}; a jump in ${n.jumps}`);
  lines.push(`    moments something arrives: ${n.arrivals}; it pushes what is already there in ${n.pushed} (${(100 * n.pushed / Math.max(n.arrivals, 1)).toFixed(0)}%)`,
    `    a plot's frame moved or resized by the layout for ${n.frameSeconds.toFixed(0)} s`,
    `  the whole stage drawn at another scale after a scene's first moments: ${n.resizes} times; ${n.resizes - n.resizesInside} of them as a part begins, ${n.resizesInside} inside a part (in ${n.lessonsResized} of ${n.lessons} lessons)`);
  return lines.join('\n');
}

async function main(argv) {
  const value = (flag, otherwise) => { const i = argv.indexOf(flag); return i >= 0 ? argv[i + 1] : otherwise; };
  const home = (p) => path.resolve(p.replace(/^~(?=\/)/, os.homedir()));
  const box = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-transitions-'));
  // the joined lessons are somebody's chats: they do not outlive this run, also when it is stopped
  process.on('exit', () => fs.rmSync(box, { recursive: true, force: true }));
  for (const signal of ['SIGINT', 'SIGTERM', 'SIGHUP']) process.on(signal, () => process.exit(130));
  const lessons = [];
  const withValue = ['--sessions', '--parts', '--name', '--events', '--json', '--tutor', '--jobs', '--feature', '--written'];
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--sessions' || a === '--parts') {
      const named = argv[i + 2] === '--name' ? argv[i + 3] : a === '--sessions' ? 'kept' : 'parts';
      lessons.push(...gathered(home(argv[i + 1]), a.slice(2), named, box));
    }
    if (withValue.includes(a)) { i++; continue; }
    if (a.startsWith('--')) continue;
    const files = fs.statSync(a).isDirectory() ? fs.readdirSync(a).filter((f) => f.endsWith('.dan')).sort().map((f) => path.join(a, f)) : [a];
    for (const file of files) lessons.push({ group: path.basename(path.dirname(path.resolve(file))), name: path.basename(file, '.dan'), file });
  }
  if (!lessons.length) { console.error('usage: node tools/transitions.mjs FILE.dan… | DIR [--sessions DIR] [--parts DIR] [--name NAME] [--kinds] [--events N] [--json FILE] [--feature NAME] [--written PACE]'); process.exit(2); }
  const tutor = home(value('--tutor', path.join(ROOT, 'tutor')));
  const features = argv.flatMap((a, i) => (a === '--feature' && argv[i + 1] ? [argv[i + 1]] : []));
  const results = await playAll(lessons.map((l) => l.file), { tutor, box, features, written: Number(value('--written', 0)), jobs: Number(value('--jobs', 4)) });
  lessons.forEach((l, i) => Object.assign(l, { result: results[i] }));
  for (const l of lessons.filter((l) => l.result.error)) console.log(`no report: ${l.group}-${l.name}: ${l.result.error.trim().split('\n').pop()}`);
  const played = lessons.filter((l) => !l.result.error);
  const groups = [...new Set(played.map((l) => l.group))];
  for (const g of groups) console.log(said(g, total(played.filter((l) => l.group === g).map((l) => l.result))));
  if (groups.length > 1) console.log(said('all', total(played.map((l) => l.result))));
  if (argv.includes('--kinds')) {
    for (const g of groups) {
      console.log(`\n-- ${g}: the kinds of overlap that stand longest with both things drawn in full, as a share of all moments`);
      for (const [m, share] of Object.entries(total(played.filter((l) => l.group === g).map((l) => l.result)).standing).sort((a, b) => b[1] - a[1]).slice(0, 12)) console.log(`  ${(100 * share).toFixed(1).padStart(5)}%  ${m}`);
    }
  }
  if (argv.includes('--why')) {
    const WORDS = { fixed: 'the name is not the placer\'s to move', far: 'a free spot stood on the far rings', wide: 'a free spot only further out than the placer looks',
      near: 'a free spot stood near: it stays for the moment', nowhere: 'nothing free for this name alone', gliding: 'on its way to the spot chosen', blind: 'the thing it lies on is not in the placer\'s world' };
    for (const g of groups) {
      const causes = Object.entries(total(played.filter((l) => l.group === g).map((l) => l.result)).causes).sort((a, b) => b[1] - a[1]);
      console.log(`\n-- ${g}: why a name is stood on, both things drawn in full, as a share of all moments (a moment can hold several)`);
      for (const [why, share] of causes.filter(([k]) => !k.includes('\t'))) console.log(`  ${(100 * share).toFixed(1).padStart(5)}%  ${why.padEnd(8)} ${WORDS[why] ?? ''}`);
      console.log('   in detail');
      for (const [key, share] of causes.filter(([k]) => k.includes('\t')).slice(0, 24)) console.log(`  ${(100 * share).toFixed(1).padStart(5)}%  ${key.split('\t')[0].padEnd(8)} ${key.split('\t')[1]}`);
    }
  }
  const show = Number(value('--events', 0));
  if (show) {
    const events = [];
    for (const l of played) {
      const at = `${l.group}-${l.name}`;
      for (const s of l.result.space ? [] : l.result.shuffles) events.push(['shuffle', s.who.length * s.far, `${at}  ${s.t0.toFixed(1)} to ${s.t1.toFixed(1)} s  ${s.who.length} things (${s.who.slice(0, 5).join(', ')}), ${s.far.toFixed(0)} px, ${s.why}${s.rescale ? ', resized' : ''}${s.jump ? ', a jump' : ''}`]);
      for (const c of l.result.collisions) events.push([`${c.dur < SHORT ? 'brief ' : ''}collision of ${c.kind}`, c.dur, `${at}  ${c.t0.toFixed(1)} to ${(c.t0 + c.dur).toFixed(1)} s  ${c.messages.join('; ').slice(0, 120)}`]);
    }
    for (const l of played) for (const z of l.result.resizes) events.push(['resize', Math.abs(z.to / z.from - 1), `${l.group}-${l.name}  ${z.t0.toFixed(1)} to ${z.t1.toFixed(1)} s  the scale goes from ${z.from.toFixed(2)} to ${z.to.toFixed(2)}${z.opens ? ', as a part begins' : ''}`]);
    for (const kind of ['shuffle', 'resize', 'collision of two bodies', 'brief collision of two bodies', 'collision of a name', 'brief collision of a name']) {
      console.log(`\n-- the ${show} largest: ${kind}`);
      for (const e of events.filter((e) => e[0] === kind).sort((a, b) => b[1] - a[1]).slice(0, show)) console.log('  ' + e[2]);
    }
  }
  const json = value('--json');
  if (json) fs.writeFileSync(json, JSON.stringify(Object.fromEntries(played.map((l) => [`${l.group}-${l.name}`, numbers(l.result)])), null, 1) + '\n');
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) await main(process.argv.slice(2));
