// The board beside the stage: what the stage has written, kept (the user, 2026-12-09: "all formulas and equations
// basically get pinned over there … the student can press like to delete something").
//
// A formula that is replaced is gone from the stage, and a learner still reading it has to hold it in mind. The
// board keeps every line a formula has held, the worked numbers above the general letters. It is a function of
// the script alone: the engine says what was written and in which sentence (`tutor F --board`, markup/board.cpp),
// and this file lays that out as cards of rows. The tutor writes nothing for it and is never shown it.
//
// Pure, but for `boards`, which asks the engine as chat/covers.mjs asks it for a cover: nobody waits.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { spawn } from './system.mjs';

// ---- a formula's source, read only as far as rows need: where it is set apart, what stands either side of "="

// The pieces of `tex` between the places `at(i)` says are a break, counted only outside braces and environments.
function apart(tex, at) {
  const out = [];
  let depth = 0, env = 0, from = 0;
  for (let i = 0; i < tex.length; i++) {
    const c = tex[i];
    if (c === '\\') {
      if (tex.startsWith('\\begin{', i)) env++;
      else if (tex.startsWith('\\end{', i)) env--;
      const n = depth === 0 && env === 0 ? at(i) : 0;
      if (n) { out.push(tex.slice(from, i)); from = i + n; i += n - 1; } else if (!/[a-zA-Z]/.test(tex[i + 1] || '')) i++; // \{ \} \\ \, : not a brace
    } else if (c === '{') depth++;
    else if (c === '}') depth--;
    else if (depth === 0 && env === 0) { const n = at(i); if (n) { out.push(tex.slice(from, i)); from = i + n; i += n - 1; } }
  }
  out.push(tex.slice(from));
  return out.map((s) => s.trim());
}
const word = (tex, i, w) => (tex.startsWith(w, i) && !/[a-zA-Z]/.test(tex[i + w.length] || '') ? w.length : 0);

// A state of a formula as the things it sets side by side: `\qquad` is how a script sets two apart. A piece
// that says nothing by itself (an arrow between two) means the state is one thing after all.
export function pieces(tex) {
  if (!tex.trim()) return [];
  const got = apart(tex, (i) => word(tex, i, '\\qquad')).filter(Boolean);
  return got.length > 1 && got.every((p) => /[0-9A-Za-z]/.test(p.replace(/\\[a-zA-Z]+/g, ''))) ? got : [tex.trim()];
}
const bare = (tex) => tex.replace(/\s+/g, '');
const sides = (tex) => apart(tex, (i) => (tex[i] === '=' ? 1 : 0)).map(bare);
const same = (a, b) => bare(a) === bare(b);
// `to` only adds to `from`: a derivation that got its next line, a sum its next term. Nothing was lost.
function grows(from, to) {
  const a = bare(from).replace(/\\end\{[a-z*]+\}$/, ''), b = bare(to);
  if (!a || b.length <= a.length || !b.startsWith(a)) return false;
  return !(/[0-9A-Za-z.]/.test(a.at(-1)) && /[0-9A-Za-z.]/.test(b[a.length])); // 1 -> 12 is another number, not more of the same
}
// `to` is `from` with its working left out: "middle = 64 × ½ = 32" then "middle = 32". The row with the working stays.
function shortens(from, to) {
  const a = sides(from), b = sides(to);
  return a.length > 2 && b.length === 2 && a[0] === b[0] && a.at(-1) === b[1];
}

// A sentence, and whether a thing came on one of its words or as it began, as one number to compare by.
export const posOf = (say, cued = false) => 2 * say + (cued ? 1 : 0);

// The rows of one formula from the states the engine saw ({ say, cued, tex }, tex "" when it left the stage):
// every line it has held, in the order written, each with when it was on the stage ([from, until) in `posOf`
// numbers, until null while it is still there). A piece that only grows a row is that row; one that only
// shortens it leaves it as it is; one that was there before is the same row, back.
export function rowsOf(states) {
  const rows = [];
  for (const s of states) {
    const at = posOf(s.say, s.cued), there = rows.filter((r) => r.spans.at(-1)[1] === null), kept = new Set();
    for (const p of pieces(s.tex)) {
      const free = (r) => !kept.has(r);
      let row = there.find((r) => free(r) && same(r.tex, p)) || there.find((r) => free(r) && (grows(r.tex, p) || shortens(r.tex, p)));
      if (row && grows(row.tex, p)) row.tex = p;
      if (!row && (row = rows.find((r) => free(r) && !there.includes(r) && same(r.tex, p)))) row.spans.push([at, null]);
      if (!row) rows.push(row = { tex: p, say: s.say, spans: [[at, null]] });
      kept.add(row);
    }
    for (const r of there) if (!kept.has(r)) r.spans.at(-1)[1] = at;
  }
  return rows;
}

// A sentence counted through the whole lesson, from a part and a sentence of it, and back. parts: lessonParts().
export const lessonSays = (parts) => parts.reduce((n, p) => n + p.says, 0);
// How far a lesson has been heard when all of its finished parts have: the place of its last sentence, said out.
// A lesson with nothing said has been heard nowhere: its board shows nothing until the voice gets there.
export const heardAll = (parts) => posOf(lessonSays(parts)) - 1;

export const throughOf = (parts, { turn, say }) => parts.filter((p) => p.turn < turn).reduce((n, p) => n + p.says, 0) + say;
export function placeOf(parts, through) {
  let before = 0;
  for (const p of parts) { if (through < before + p.says) return { turn: p.turn, say: through - before }; before += p.says; }
  const last = parts.at(-1);
  return last ? { turn: last.turn, say: Math.max(0, last.says - 1) } : { turn: 1, say: 0 };
}

// The engine's report as cards: one a formula, named by its scene and id (ids start fresh with a scene), with
// the part it was first written in and, for each row, the sentence that wrote it (what a click on it plays).
export function boardOf(report, parts) {
  return (report?.cards || []).map((c) => {
    const rows = rowsOf(c.states).map((r) => ({ tex: r.tex, spans: r.spans, ...placeOf(parts, r.say) }));
    return { key: `${c.scene}:${c.id}`, id: c.id, ink: c.ink || '', colours: c.colours || {}, turn: rows[0]?.turn || 1, rows };
  }).filter((c) => c.rows.length);
}

// What the learner did with their board: cards taken off, cards kept on top. { removed: [key], top: [key] }
export const KEPT = { removed: [], top: [] };
export function keep(kept, what, key) {
  const k = String(key || ''), without = (l) => (l || []).filter((x) => x !== k);
  const removed = without(kept?.removed), top = without(kept?.top);
  if (!/^\d+:[^\s]{1,80}$/.test(k)) return { removed, top };
  if (what === 'remove') removed.push(k); // off the board, and no longer on top of it
  else if (what === 'top') top.unshift(k);
  return { removed, top }; // 'back' and 'down' only take the key out of the list it was in
}
// The cards in the order the board shows them: those kept on top first, the rest as written. Removed ones apart.
export function laidOut(cards, kept) {
  const off = new Set(kept?.removed || []), top = (kept?.top || []).filter((k) => !off.has(k));
  const on = cards.filter((c) => !off.has(c.key));
  return { cards: [...top.map((k) => on.find((c) => c.key === k)).filter(Boolean).map((c) => ({ ...c, top: true })), ...on.filter((c) => !top.includes(c.key))],
    removed: cards.filter((c) => off.has(c.key)) };
}

// ---- asking the engine. dir: where reports are kept. tutor: the engine (a test's stand-in may be a program and
// the arguments it begins with). cwd: where it runs (it reads themes/ from there). made(tag): a report asked for
// earlier is there. Reports are kept under a hash of the script and the look (a part's colours are the look's).
export function boards({ dir, tutor, cwd, made = () => {}, limit = 30000 }) {
  const waiting = new Map(); // tag -> the newest script asked for under it and not yet read
  const last = new Map();    // tag -> the newest report read for it
  let line = Promise.resolve();
  const [program, ...first] = [].concat(tutor);
  const fileOf = (key) => path.join(dir, key + '.json');
  const readKept = (key) => { try { return JSON.parse(fs.readFileSync(fileOf(key), 'utf8')); } catch { return null; } };

  function read(key, text, spec) {
    return new Promise((done) => {
      fs.mkdirSync(dir, { recursive: true });
      const script = path.join(dir, key + '.dan');
      fs.writeFileSync(script, text);
      let out = '';
      const engine = spawn(program, [...first, script, '--board', '--theme', spec], { cwd, stdio: ['ignore', 'pipe', 'ignore'] });
      const late = setTimeout(() => engine.kill('SIGKILL'), limit);
      engine.stdout.on('data', (d) => (out += d));
      const end = () => {
        clearTimeout(late);
        fs.rmSync(script, { force: true });
        try { const report = JSON.parse(out); if (Array.isArray(report.cards)) fs.writeFileSync(fileOf(key), JSON.stringify(report)); } catch {}
        done();
      };
      engine.on('error', end).on('close', end);
    });
  }

  // One tag's scripts are read one after another, the newest asked for and none of those it overtook.
  const busy = new Set();
  async function work(tag) {
    for (let now; (now = waiting.get(tag));) {
      await read(now.key, now.text, now.spec);
      if (waiting.get(tag)?.key === now.key) waiting.delete(tag);
      const report = readKept(now.key);
      if (report) { last.set(tag, report); made(tag); }
    }
    busy.delete(tag);
  }

  // The board of a script in a look: the engine's report, or, while it is being read, the last one made under
  // this tag (a lesson that has grown shows the board it had), with `made(tag)` called when the new one is there.
  function ask({ text, spec, theme = '', tag }) {
    const key = crypto.createHash('sha1').update([spec, theme, text].join('\n')).digest('hex').slice(0, 16);
    const kept = readKept(key);
    if (kept) { last.set(tag, kept); waiting.delete(tag); return kept; }
    waiting.set(tag, { key, text, spec });
    if (!busy.has(tag)) { busy.add(tag); line = line.then(() => work(tag)); }
    return last.get(tag) || null;
  }

  return { ask };
}
