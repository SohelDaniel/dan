// A blind reader of "what does this quantity mean" lessons. For each lesson it marks (1) the sentences that first
// say what an axis, a symbol or a new word means, (2) every everyday word used for a technical quantity and whether
// the stage shows what it means within two sentences, (3) whether the stage ever writes the general statement in
// letters. What follows a defining sentence (a rest or not) is counted from the script, not asked of the judge.
//   node tools/eval/meaning-judge.mjs --out DIR --variants a,b [--model sonnet]
import fs from 'node:fs';
import path from 'node:path';
import { ask } from './lesson.mjs';
const argv = process.argv.slice(2);
const flag = (n, d) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : d; };
const OUT = path.resolve(flag('--out', '.')), variants = flag('--variants', '').split(','), model = flag('--model', 'sonnet');
const RUBRIC = `You are reading the script of a short narrated, animated lesson. Lines that start with "Say:" are spoken, in order; I have numbered them S1, S2, ... The other lines are what the stage draws or changes between sentences (mark = a new thing, morph = a change, tex = a formula, wait = a silent rest, @name = happens on that spoken word).

Answer with ONE JSON object and nothing else:
{
 "defining": [{"say": 3, "what": "the vertical axis"}],
 "everyday": [{"say": 2, "word": "crowded", "for": "density", "shown": false, "how": ""}],
 "general": false,
 "generalLine": ""
}
- "defining": every sentence that, for the FIRST time, tells the learner what an axis, a symbol, a letter or a new technical word MEANS. Not sentences that merely use it.
- "everyday": every everyday word, image or metaphor the narrator uses to stand for a technical quantity (for example "crowded" for density, "push" for voltage, "surprise" for entropy), at its FIRST use. "shown" is true only if, in that sentence or the two sentences after it, the stage draws or changes something that lets the learner SEE or COUNT what the word means (for example dots piling up where it is "crowded"); a label, a formula or the narrator's words alone do not count. "how": a few words on what is shown, or "".
- "general": true only if some tex line on the stage states the general rule or definition in letters (for example P(a \\le X \\le b) = \\int_a^b f(x) dx), not only worked numbers. "generalLine": that line, or "".
Be strict and literal. Here is the script:
`;
const rows = [];
for (const v of variants) {
  const dirs = fs.readdirSync(path.join(OUT, v)).filter((d) => fs.existsSync(path.join(OUT, v, d, 'scene.txt')));
  await Promise.all(dirs.map(async (id) => {
    const dir = path.join(OUT, v, id), scene = fs.readFileSync(path.join(dir, 'scene.txt'), 'utf8').split('\n');
    let n = 0;
    const numbered = scene.map((l) => (/^\s*say\b/i.test(l) ? `S${++n} ${l.trim()}` : l)).join('\n');
    const kept = path.join(dir, 'meaning.json');
    const j = fs.existsSync(kept) ? JSON.parse(fs.readFileSync(kept, 'utf8')) : await ask(RUBRIC + numbered, { model, dir, what: `judge ${v}/${id}` });
    fs.writeFileSync(kept, JSON.stringify(j, null, 1));
    // from the script: after sentence k, is there a rest of a second or more (a wait, or the moment's own beat) before the next sentence?
    const rest = new Map();
    let k = 0, cur = 0;
    for (const l of scene) {
      if (/^\s*say\b/i.test(l)) { k++; cur = 0; rest.set(k, 0); continue; }
      const w = l.match(/^\s*wait\s+([\d.]+)\s*s/i);
      if (w && k) rest.set(k, (rest.get(k) || 0) + Number(w[1]));
    }
    const def = (j.defining || []).filter((d) => rest.has(d.say));
    const ev = j.everyday || [];
    rows.push({ v, id, says: n, defining: def.length, rested: def.filter((d) => rest.get(d.say) >= 1).length, everyday: ev.length, shown: ev.filter((e) => e.shown).length,
      words: ev.map((e) => `${e.word}${e.shown ? '+' : '-'}`).join(' '), general: !!j.general, waits: [...rest.values()].filter((x) => x > 0).length });
  }));
}
for (const v of variants) {
  const r = rows.filter((x) => x.v === v).sort((a, b) => a.id.localeCompare(b.id));
  const sum = (k) => r.reduce((s, x) => s + x[k], 0);
  console.log(`\n${v}: ${r.length} lessons | defining sentences ${sum('defining')}, followed by a rest of 1 s or more ${sum('rested')} | everyday words ${sum('everyday')}, shown within two sentences ${sum('shown')} | the general statement on the stage in ${r.filter((x) => x.general).length} | rests written ${sum('waits')}`);
  for (const x of r) console.log(`  ${x.id.padEnd(12)} says ${String(x.says).padStart(2)} | defining ${x.defining} rested ${x.rested} | everyday ${x.everyday} shown ${x.shown} (${x.words}) | general ${x.general ? 'yes' : 'no'} | rests ${x.waits}`);
}
