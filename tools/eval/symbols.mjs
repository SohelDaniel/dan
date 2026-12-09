// The moment a formula arrives. A learner who meets "z = (x - μ) / σ" on the stage needs to know, then, what z,
// x, μ and σ are and where each is in the picture. This counts how often a lesson has said so by that moment.
//
//   node tools/eval/symbols.mjs --out DIR --variants full-opus-high,… [--only a,b] [--jobs 3] [--student haiku] [--again]
//
// Which symbols, and when each arrives, is the engine's to say (`tutor F --board`: every state every formula held
// and the sentence it came in), so the list is the same whoever reads the lesson. Whether the lesson had said what
// a symbol stands for by then is read by the simulated student of student.mjs: a model that watched the lesson
// (its sentences, a frame of the stage as each ends) and may use nothing else.
//
// For each symbol: "yes" (said or shown by the end of the sentence it arrived in), "later" (only in a later
// sentence), "never"; and whether the lesson tied it to something drawn (a colour, a label, an arrow, the pointer).
// Writes DIR/<variant>/<id>/symbols.json and prints a table.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { frames, ask, TUTOR, ROOT } from './lesson.mjs';

const GREEK = 'alpha beta gamma delta epsilon varepsilon zeta eta theta vartheta kappa lambda mu nu xi rho sigma tau phi varphi chi psi omega Gamma Delta Theta Lambda Sigma Phi Psi Omega'.split(' ');
const SHOWN = { alpha: 'α', beta: 'β', gamma: 'γ', delta: 'δ', epsilon: 'ε', varepsilon: 'ε', zeta: 'ζ', eta: 'η', theta: 'θ', vartheta: 'θ', kappa: 'κ', lambda: 'λ', mu: 'μ', nu: 'ν', xi: 'ξ', rho: 'ρ',
  sigma: 'σ', tau: 'τ', phi: 'φ', varphi: 'φ', chi: 'χ', psi: 'ψ', omega: 'ω', Gamma: 'Γ', Delta: 'Δ', Theta: 'Θ', Lambda: 'Λ', Sigma: 'Σ', Phi: 'Φ', Psi: 'Ψ', Omega: 'Ω' };

// The symbols a formula's source writes: letters that stand for something. Words set as words (\text{…}), the
// names of colours, commands and numbers are none; a run of four letters or more is a word somebody forgot to set
// as one; π and the e of e^… are constants.
export function symbolsOf(tex) {
  let t = String(tex);
  for (let was = ''; was !== t;) { was = t; t = t.replace(/\\(?:text|textbf|textit|textrm|mathrm|operatorname|mbox)\s*\{[^{}]*\}/g, ' '); }
  t = t.replace(/\\(?:textcolor|color)\s*\{[^{}]*\}/g, ' ').replace(/\\(?:begin|end)\s*\{[^{}]*\}/g, ' ');
  const out = new Set();
  t = t.replace(/\\([A-Za-z]+)/g, (_, name) => { if (GREEK.includes(name)) out.add(SHOWN[name]); return ' '; });
  t = t.replace(/e\s*\^/g, ' ^');
  for (const run of t.match(/[A-Za-z]+/g) || []) if (run.length < 4) for (const c of run) out.add(c);
  return [...out];
}

// Each symbol with the sentence it first stood on the stage in (counted from 1 among `says` sentences of this
// answer; `before` sentences came in earlier answers), from the engine's report.
export function arrivals(report, before = 0) {
  const states = (report.cards || []).flatMap((c) => c.states).filter((s) => s.tex).sort((a, b) => a.say - b.say || a.cued - b.cued);
  const first = new Map();
  for (const s of states) for (const sym of symbolsOf(s.tex)) if (!first.has(sym)) first.set(sym, { sym, say: s.say - before + 1, formula: s.tex });
  return [...first.values()].filter((x) => x.say >= 1);
}

const STUDENT = (q, lesson, list) => `You are a student. You are bright and willing and you know school mathematics and everyday things, but you have
never studied the topic of this lesson: anything about it that the lesson does not say or show is unknown to you.

You asked: "${q}"
The tutor answered with a short spoken lesson on a stage. Below are its sentences in order. For each there is a
picture of the stage as that sentence ended: read every picture with the Read tool, in order, as if you were watching.

${lesson}

The stage wrote formulas as the lesson went. Each symbol below first stood on the stage during the sentence given.
For each symbol say, as that student and from this lesson only:
- "by": "yes" if by the END of that sentence the lesson had said or shown what the symbol stands for; "later" if it
  said so only in a later sentence (give that sentence's number in "at"); "never" if it never did. A symbol whose
  meaning you would know only from having studied the subject before is "never".
- "means": what it stands for, in the lesson's own words ("" for never).
- "where": if the lesson tied the symbol to something drawn (the same colour, a label on the thing, an arrow, a
  pointer on it as it was said), what that thing is; "" if it never did.

${list.map((x, i) => `${i + 1}. the symbol ${x.sym}, first on the stage during sentence ${x.say}, in: ${x.formula}`).join('\n')}

Reply with ONLY JSON: {"symbols":[{"n":1,"by":"yes","at":0,"means":"...","where":"..."}, ...]}`;

const main = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (main) {
  const argv = process.argv.slice(2);
  const flag = (n, d) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : d; };
  const OUT = path.resolve(flag('--out', 'tools/eval/out')), variants = flag('--variants', 'full').split(','), only = flag('--only', ''), jobs = Number(flag('--jobs', 3));
  const model = flag('--student', 'haiku');
  const lessons = [];
  for (const v of variants) {
    const vd = path.join(OUT, v);
    if (!fs.existsSync(vd)) { console.warn(`no such variant here: ${v}`); continue; }
    for (const id of fs.readdirSync(vd).sort())
      if (fs.existsSync(path.join(vd, id, 'played.txt')) && (!only || only.split(',').includes(id))) lessons.push({ v, id, dir: path.join(vd, id) });
  }

  async function read({ v, id, dir }) {
    const to = path.join(dir, 'symbols.json'), name = `${v}/${id}`;
    if (fs.existsSync(to) && !argv.includes('--again')) return;
    let report;
    try { report = JSON.parse(spawnSync(TUTOR, [path.join(dir, 'played.txt'), '--board'], { cwd: ROOT, encoding: 'utf8', maxBuffer: 1 << 26 }).stdout); } catch { return console.warn(`${name}: the engine said nothing of what it wrote`); }
    const ss = frames(dir, 'student');
    if (!ss.length || !ss.every((s) => fs.existsSync(s.frame))) return console.warn(`${name}: frames failed to render`);
    const list = arrivals(report, (report.says ?? ss.length) - ss.length).filter((x) => x.say <= ss.length);
    let symbols = [];
    if (list.length) {
      const lesson = ss.map((s, i) => `${i + 1}. "${s.text}"\n   picture: ${s.frame}`).join('\n');
      const q = JSON.parse(fs.readFileSync(path.join(dir, 'meta.json'), 'utf8')).q;
      const st = await ask(STUDENT(q, lesson, list), { model, dir, what: `symbols ${name}` });
      if (!Array.isArray(st.symbols)) return console.warn(`${name}: the student did not answer (${JSON.stringify(st).slice(0, 120)})`);
      symbols = list.map((x, i) => { const a = st.symbols.find((y) => y.n === i + 1) || {}; return { ...x, by: ['yes', 'later', 'never'].includes(a.by) ? a.by : 'never', at: Number(a.at) || 0, means: a.means || '', where: a.where || '' }; });
    }
    fs.writeFileSync(to, JSON.stringify({ id, variant: v, model, sentences: ss.length, symbols }, null, 1));
    const n = (k) => symbols.filter((x) => x.by === k).length;
    console.log(`${name}: ${symbols.length} symbols, said by then ${n('yes')}, later ${n('later')}, never ${n('never')}, tied to the picture ${symbols.filter((x) => x.where).length}`);
  }
  const queue = [...lessons];
  await Promise.all(Array.from({ length: jobs }, async () => { while (queue.length) await read(queue.shift()); }));

  const pct = (a, b) => (b ? Math.round((100 * a) / b) + '%' : '-');
  const rows = [];
  for (const v of variants) {
    const all = [];
    for (const l of lessons.filter((x) => x.v === v)) { try { all.push(JSON.parse(fs.readFileSync(path.join(l.dir, 'symbols.json'), 'utf8'))); } catch {} }
    const syms = all.flatMap((r) => r.symbols), n = (k) => syms.filter((x) => x.by === k).length;
    if (all.length) rows.push({ variant: v, lessons: all.length, 'with a formula': all.filter((r) => r.symbols.length).length, symbols: syms.length, 'said by then': pct(n('yes'), syms.length), later: pct(n('later'), syms.length),
      never: pct(n('never'), syms.length), 'tied to the picture': pct(syms.filter((x) => x.where).length, syms.length) });
  }
  console.table(rows);
  fs.writeFileSync(path.join(OUT, 'symbols-summary.json'), JSON.stringify(rows, null, 1));
}
