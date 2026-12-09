// A simulated student. There is no learner to test a lesson on, so a model sits in for one, under a rule a model
// can keep: it has "watched" the lesson (its sentences in order, a frame of the stage as each ends) and may answer
// ONLY from what the lesson said and showed. What comes out is not "how much a person learns". It is whether a
// careful newcomer could answer from this lesson alone, and where the lesson used something it had not explained.
//
//   node tools/eval/student.mjs --out DIR --variants full-opus-high,full-opus-medium [--only a,b] [--jobs 3]
//        [--student haiku] [--examiner sonnet] [--grader sonnet] [--control empty|other] [--runs 1]
//
// Three roles, three calls:
//   examiner  sees only the learner's question, never a lesson: six questions a good explanation of it should
//             let a newcomer answer (2 recall, 2 why, 2 apply to a new case), each with what a right answer must
//             contain. Written once for a question and kept in DIR/student-questions.json, so every variant of a
//             lesson is examined on the same questions.
//   student   watches one lesson and answers closed-book; it also says where it was lost.
//   grader    scores each answer 0, 1 or 2 against the examiner's reference, blind to which variant it is.
//
// The measure is checked by its controls, which must come out low or it means nothing:
//   --control empty   the student is shown no lesson (only the question): everything should be "the lesson did not say"
//   --control other   the student is shown another question's lesson
// and by what it must be able to tell apart:
//   --control half      only the first half of the lesson's sentences: it should score lower
//   --control words     the sentences with no pictures: what the stage itself carries
//   --control shuffled  the sentences in another order (each with its own picture): what the order carries
//
// Writes DIR/<variant>/<id>/student.json (student-empty.json, student-other.json for a control) and prints a table.
import fs from 'node:fs';
import path from 'node:path';
import { frames, ask } from './lesson.mjs';

const argv = process.argv.slice(2);
const flag = (n, d) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : d; };
const OUT = path.resolve(flag('--out', 'tools/eval/out'));
const variants = flag('--variants', 'full').split(',');
const only = flag('--only', '');
const jobs = Number(flag('--jobs', 3));
const control = flag('--control', '');
const runs = Number(flag('--runs', 1));
const models = { student: flag('--student', 'haiku'), examiner: flag('--examiner', 'sonnet'), grader: flag('--grader', 'sonnet') };
const KINDS = ['recall', 'why', 'apply'];

const EXAMINER = (q) => `A learner asked a tutor: "${q}"

Write 6 questions that test whether a short lesson answering this really taught it. You have not seen the lesson,
and there are several correct ways to explain this: every question, and what its answer must contain, has to hold
for ANY correct explanation. Never ask for a particular method, formula, theorem, name or example that a good
lesson could have done without, and never assume a particular picture or notation.
- 2 of kind "recall": what any such explanation has to state (the claim itself, the facts it rests on).
- 2 of kind "why": the reason it is so. A right answer is any valid reason, in any words.
- 2 of kind "apply": a small new case that someone who understood the idea can settle by thinking, numbers kept
  easy. Not a restatement, and not something that needs a formula the lesson may not have given.
For each give "q", "must" (what a correct answer must contain, one line, free of any one method) and "answer" (a
reference answer, one to three sentences).

Reply with ONLY JSON: {"questions":[{"n":1,"kind":"recall","q":"...","must":"...","answer":"..."}, ...]}`;

const STUDENT = (q, lesson, questions, pictures = true) => `You are a student. You are bright and willing and you know school mathematics and everyday things, but you have
never studied the topic of this lesson: anything about it that the lesson does not say or show is unknown to you.

You asked: "${q}"
${lesson
    ? `The tutor answered with a short spoken lesson${pictures ? ` on a stage. Below are its sentences in order. For each there is a
picture of the stage as that sentence ended: read every picture with the Read tool, in order, as if you were watching.` : '. Below are its sentences in order: you heard it and saw nothing.'}

${lesson}`
    : 'The tutor has not answered yet: there was no lesson.'}

Now do two things, as that student.
1. "lost": the moments where you would really have been lost: a technical term, a symbol or a step that the lesson
   leaned on before it had said or shown what it is. Everyday words, shapes and arithmetic from school are not such
   moments, and neither is a thing the same sentence explains or the picture shows as it is said. Give the sentence
   number, the thing, and why in a few words. At most 5, and none if there were none: most good lessons have few.
2. "answers": answer each question below using ONLY what this lesson said and showed. If the lesson did not give
   you enough, answer exactly "the lesson did not say", and you may add in a few words what was missing. Do not use
   anything you know from elsewhere: a right answer the lesson did not teach is a wrong answer here.

${questions.map((x) => `${x.n}. ${x.q}`).join('\n')}

Reply with ONLY JSON: {"lost":[{"i":3,"what":"...","why":"..."}],"answers":[{"n":1,"a":"..."}, ...]}`;

const GRADER = (questions, answers) => `You grade a student's answers after a lesson. For each question you have what a correct answer must contain, a
reference answer, and what the student wrote.
- 2: correct, and it has what it must contain (other words, and any other valid reasoning, are fine).
- 1: partly: the right direction with something essential missing or muddled.
- 0: wrong, empty, or the student said the lesson did not say.
Set "no" to true when the student said the lesson did not say (with or without a guess after it).

${questions.map((x) => `${x.n}. ${x.q}\n   must contain: ${x.must}\n   reference: ${x.answer}\n   student: ${JSON.stringify((answers.find((a) => a.n === x.n) || {}).a || '')}`).join('\n')}

Reply with ONLY JSON: {"scores":[{"n":1,"s":2,"no":false}, ...]}`;

// ---- the questions, once for each learner's question
const kept = path.join(OUT, 'student-questions.json');
const bank = fs.existsSync(kept) ? JSON.parse(fs.readFileSync(kept, 'utf8')) : {};
async function questionsFor(id, q) {
  if (!bank[id]) {
    const j = await ask(EXAMINER(q), { model: models.examiner, dir: OUT, what: `examiner ${id}` });
    const qs = (j.questions || []).filter((x) => KINDS.includes(x.kind) && x.q && x.must && x.answer);
    if (qs.length !== 6) return console.warn(`${id}: the examiner wrote ${qs.length} usable questions, not 6`), null;
    bank[id] = { q, questions: qs.map((x, i) => ({ ...x, n: i + 1 })) };
    fs.writeFileSync(kept, JSON.stringify(bank, null, 1));
  }
  return bank[id].questions;
}

// ---- one lesson, watched and examined
const lessons = [];
for (const v of variants) {
  const vd = path.join(OUT, v);
  if (!fs.existsSync(vd)) { console.warn(`no such variant here: ${v}`); continue; }
  for (const id of fs.readdirSync(vd).sort())
    if (fs.existsSync(path.join(vd, id, 'played.txt')) && (!only || only.split(',').includes(id))) lessons.push({ v, id, dir: path.join(vd, id) });
}
const metaOf = (dir) => JSON.parse(fs.readFileSync(path.join(dir, 'meta.json'), 'utf8'));
const shown = new Map(); // a lesson's sentences and frames are rendered once, whoever watches
const watch = (dir) => { if (!shown.has(dir)) shown.set(dir, frames(dir, 'student')); return shown.get(dir); };
// the same other order every time, by the lesson's name: a control is run again like anything else
function shuffled(list, seed) {
  let h = 2166136261;
  for (const c of seed) h = Math.imul(h ^ c.charCodeAt(0), 16777619);
  const out = [...list];
  for (let i = out.length - 1; i > 0; i--) { h = Math.imul(h ^ (h >>> 13), 1274126177); const j = (h >>> 0) % (i + 1); [out[i], out[j]] = [out[j], out[i]]; }
  return out;
}
const fileOf = (run) => `student${control ? '-' + control : ''}${run ? '-' + (run + 1) : ''}.json`;

async function examine({ v, id, dir }, run) {
  const name = `${v}/${id}`, to = path.join(dir, fileOf(run));
  if (fs.existsSync(to) && !argv.includes('--again')) return;
  const q = metaOf(dir).q, questions = await questionsFor(id, q);
  if (!questions) return;
  // what the student is shown: this lesson, no lesson, or (a control) the lesson of the question after it
  let from = dir;
  if (control === 'other') { const same = lessons.filter((l) => l.v === v); from = same[(same.findIndex((l) => l.id === id) + 1) % same.length].dir; }
  let lesson = '', seen = 0;
  if (control !== 'empty') {
    let ss = watch(from);
    if (!ss.length || !ss.every((s) => fs.existsSync(s.frame))) return console.warn(`${name}: frames failed to render`);
    if (control === 'half') ss = ss.slice(0, Math.ceil(ss.length / 2));
    if (control === 'shuffled') ss = shuffled(ss, id);
    seen = ss.length;
    lesson = ss.map((s, i) => `${i + 1}. "${s.text}"${control === 'words' ? '' : `\n   picture: ${s.frame}`}`).join('\n');
  }
  const st = await ask(STUDENT(q, lesson, questions, control !== 'words'), { model: models.student, dir: from, what: `student ${name}` });
  if (!Array.isArray(st.answers)) return console.warn(`${name}: the student did not answer (${JSON.stringify(st).slice(0, 120)})`);
  const gr = await ask(GRADER(questions, st.answers), { model: models.grader, dir, what: `grader ${name}` });
  if (!Array.isArray(gr.scores)) return console.warn(`${name}: the grader did not grade (${JSON.stringify(gr).slice(0, 120)})`);
  const answers = questions.map((x) => ({ n: x.n, kind: x.kind, a: (st.answers.find((a) => a.n === x.n) || {}).a || '',
    s: Math.max(0, Math.min(2, Number((gr.scores.find((g) => g.n === x.n) || {}).s) || 0)), no: !!(gr.scores.find((g) => g.n === x.n) || {}).no }));
  fs.writeFileSync(to, JSON.stringify({ id, variant: v, control: control || undefined, models, sentences: seen, lost: st.lost || [], answers }, null, 1));
  console.log(`${name}${control ? ' (' + control + ')' : ''}: ${answers.reduce((n, a) => n + a.s, 0)} of 12, "did not say" ${answers.filter((a) => a.no).length}, lost at ${(st.lost || []).length}`);
}

const queue = lessons.flatMap((l) => Array.from({ length: runs }, (_, run) => [l, run]));
await Promise.all(Array.from({ length: jobs }, async () => { while (queue.length) { const [l, run] = queue.shift(); await examine(l, run); } }));

// ---- the table: for each variant the share of the points to be had, by kind of question
const pct = (a, b) => (b ? Math.round((100 * a) / b) + '%' : '-');
const rows = [];
for (const v of variants) {
  const all = [];
  for (const l of lessons.filter((x) => x.v === v))
    for (let run = 0; run < runs; run++) { try { all.push(JSON.parse(fs.readFileSync(path.join(l.dir, fileOf(run)), 'utf8'))); } catch {} }
  if (!all.length) continue;
  const answers = all.flatMap((r) => r.answers), of = (k) => answers.filter((a) => !k || a.kind === k);
  const score = (k) => pct(of(k).reduce((n, a) => n + a.s, 0), 2 * of(k).length);
  rows.push({ variant: v + (control ? ' (' + control + ')' : ''), lessons: all.length, all: score(), recall: score('recall'), why: score('why'), apply: score('apply'),
    'did not say': pct(answers.filter((a) => a.no).length, answers.length), 'lost per lesson': (all.reduce((n, r) => n + r.lost.length, 0) / all.length).toFixed(1) });
}
console.table(rows);
fs.writeFileSync(path.join(OUT, `student-summary${control ? '-' + control : ''}.json`), JSON.stringify(rows, null, 1));
