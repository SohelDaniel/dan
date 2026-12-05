// What data exists for training a model to write Dan: counts only, nothing from a chat is printed.
// Run from the repo's root:  node research_notes/fine-tuning/measure/count.mjs
// It runs `./tutor FILE --check` on each real turn (the turns so far, as the stage played them) and on each
// script; it starts no window and calls no model. The chats are personal and stay on this machine.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';

const ROOT = process.cwd();
const TUTOR = path.join(ROOT, 'tutor');
const TMP = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-count-'));
const SESS = path.join(ROOT, 'chat', 'sessions');
const med = (a) => (a.length ? [...a].sort((x, y) => x - y)[Math.floor(a.length / 2)] : null);
const sum = (a) => a.reduce((x, y) => x + y, 0);
const isSay = (l) => /^\s*(?:@\w+\s+|with\s+)?say[: ]/i.test(l);
const pointed = (l) => /\[[A-Za-z_][\w\[\]:.]*\]\S/.test(l); // [id]word, [a[3]]word, [M[1][0]]word
const check = (f) => {
  const r = spawnSync(TUTOR, [f, '--check'], { cwd: ROOT, encoding: 'utf8', timeout: 60000 });
  return { ok: r.status === 0, out: (r.stdout || '') + (r.stderr || '') };
};
const lintKinds = (out) => {
  const k = {};
  for (const l of out.split('\n')) { const m = l.match(/^\s+(\w+):/) || l.match(/^(parse):/); if (m) k[m[1]] = (k[m[1]] || 0) + 1; }
  return k;
};
// the eras of the prompt, by the day a chat was started
const era = (day) => day < '20261117' ? '1 before 2026-11-17' : day < '20261128' ? '2 arrival on the word (11-17)'
  : day < '20261201' ? '3 plain talk and the pointer (11-28)' : '4 the working, small (12-01)';

// ---------------------------------------------------------------- the real chats
const T = { chats: 0, withTurns: 0, turns: 0, pass: 0, parse: 0, chars: [], says: [], words: [], lints: {}, eras: {} };
const M = { user: 0, assistant: 0, okThen: 0, okKnown: 0, errors: 0, plans: 0, planChars: 0, first: [], voice: [], done: [], days: new Set() };
for (const s of fs.existsSync(SESS) ? fs.readdirSync(SESS).sort() : []) {
  const dir = path.join(SESS, s);
  if (!fs.statSync(dir).isDirectory()) continue;
  T.chats++;
  const log = path.join(dir, 'messages.jsonl');
  if (fs.existsSync(log)) for (const line of fs.readFileSync(log, 'utf8').split('\n').filter(Boolean)) {
    let m; try { m = JSON.parse(line); } catch { continue; }
    if (m.role === 'user') M.user++;
    if (m.role !== 'assistant') continue;
    M.assistant++;
    M.days.add(new Date(m.ts).toISOString().slice(0, 10));
    if (m.error) M.errors++;
    if (typeof m.stage?.ok === 'boolean') { M.okKnown++; if (m.stage.ok) M.okThen++; }
    if (typeof m.plan === 'string' && m.plan) { M.plans++; M.planChars += m.plan.length; }
    for (const k of ['first', 'voice', 'done']) if (typeof m.meta?.[k] === 'number') M[k].push(m.meta[k]);
  }
  const td = path.join(dir, 'turns');
  const turns = fs.existsSync(td) ? fs.readdirSync(td).filter((f) => /\.(dan|txt)$/.test(f)).sort() : [];
  if (!turns.length) continue;
  T.withTurns++;
  const e = (T.eras[era(s.slice(0, 8))] ||= { turns: 0, pass: 0, chars: 0, says: 0, pointed: 0 });
  let soFar = '';
  for (const t of turns) {
    const own = fs.readFileSync(path.join(td, t), 'utf8');
    soFar += own + '\n';
    const f = path.join(TMP, 'turn.dan');
    fs.writeFileSync(f, soFar);
    const r = check(f);
    const kinds = lintKinds(r.out);
    const says = own.split('\n').filter(isSay);
    T.turns++; e.turns++;
    if (r.ok) { T.pass++; e.pass++; }
    if (kinds.parse) T.parse++;
    for (const [k, v] of Object.entries(kinds)) T.lints[k] = (T.lints[k] || 0) + v;
    T.chars.push(own.length); e.chars += own.length;
    T.says.push(says.length); e.says += says.length; e.pointed += says.filter(pointed).length;
    T.words.push(sum(says.map((l) => (l.match(/"(.*)"/)?.[1] || '').replace(/\[[^\]]*\]|\|[^|]*\||\{[^}]*\}/g, ' ').split(/\s+/).filter(Boolean).length)));
  }
}
console.log('real chats', {
  chats: T.chats, withTurns: T.withTurns, turnFiles: T.turns, passCheckToday: T.pass, turnsWithParseError: T.parse,
  chars: sum(T.chars), charsMedian: med(T.chars), charsLargest: Math.max(0, ...T.chars),
  sayLines: sum(T.says), sayMedian: med(T.says), spokenWords: sum(T.words), spokenWordsMedian: med(T.words), lintLines: T.lints,
});
console.log('by era of the prompt', T.eras);
console.log('message logs', {
  questions: M.user, answers: M.assistant, checkedOkWhenGiven: `${M.okThen}/${M.okKnown}`, errors: M.errors,
  plansKept: M.plans, planChars: M.planChars, daysWithAnswers: M.days.size,
  secondsToFirstText: med(M.first), toVoice: med(M.voice), toDone: med(M.done),
});

// ---------------------------------------------------------------- scripts, examples, toolbox
const dans = (d) => (fs.existsSync(d) ? fs.readdirSync(d).filter((f) => f.endsWith('.dan')).map((f) => path.join(d, f)) : []);
for (const [name, dir] of [['scripts', 'scripts'], ['worked examples', 'chat/examples']]) {
  const files = dans(path.join(ROOT, dir));
  console.log(name, { files: files.length, passCheck: files.filter((f) => check(f).ok).length,
    chars: sum(files.map((f) => fs.statSync(f).size)), sayLines: sum(files.map((f) => fs.readFileSync(f, 'utf8').split('\n').filter(isSay).length)) });
}
const toolbox = fs.readFileSync(path.join(ROOT, 'chat', 'toolbox.md'), 'utf8');
console.log('toolbox', { moves: (toolbox.match(/^### /gm) || []).length, chars: toolbox.length });

// ---------------------------------------------------------------- scenes kept from evals (tools/eval/out*/, not in git)
const E = { scenes: 0, passCheck: 0, judged: 0, allFourOrMore: 0, allFourAndPass: 0, teachAndAccurateAndPass: 0, chars: 0 };
const DIMS = ['fit', 'binding', 'natural', 'picture', 'layout', 'accuracy', 'teaching'];
const walk = (d) => {
  if (!fs.existsSync(d) || !fs.statSync(d).isDirectory()) return;
  if (fs.existsSync(path.join(d, 'meta.json')) && fs.existsSync(path.join(d, 'played.txt'))) {
    const meta = JSON.parse(fs.readFileSync(path.join(d, 'meta.json'), 'utf8'));
    E.scenes++; E.chars += fs.statSync(path.join(d, 'played.txt')).size;
    if (meta.ok) E.passCheck++;
    if (fs.existsSync(path.join(d, 'score.json'))) {
      const sc = JSON.parse(fs.readFileSync(path.join(d, 'score.json'), 'utf8'));
      const all = DIMS.every((k) => sc[k] >= 4);
      E.judged++;
      if (all) E.allFourOrMore++;
      if (all && meta.ok) E.allFourAndPass++;
      if (meta.ok && sc.teaching >= 4 && sc.accuracy >= 4) E.teachAndAccurateAndPass++;
    }
    return;
  }
  for (const f of fs.readdirSync(d)) walk(path.join(d, f));
};
for (const d of fs.readdirSync(path.join(ROOT, 'tools', 'eval')).filter((f) => f.startsWith('out'))) walk(path.join(ROOT, 'tools', 'eval', d));
console.log('scenes kept from evals', E);

fs.rmSync(TMP, { recursive: true, force: true });
