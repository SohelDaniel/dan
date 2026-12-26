// Why names are stood on: the diagnosis lines of a measuring build (see the README beside this), summed.
//   node names.mjs DIR [--longest]    DIR holds, for each lesson, NAME.trace and NAME.names
// A line: t, then for each of the two inks what the placer knew of it as a name (class, detail; "-" when it is no
// name), the two inks as the checker calls them, and how strongly each is drawn (under 0.3 it is a hidden thing's ghost).
import fs from 'node:fs';
import path from 'node:path';

const dir = process.argv[2];
const FAINT = 0.3;
const shape = (m) => m.replace(/'[^']*'/g, 'X').replace(/[0-9]+(\.[0-9]+)?/g, 'N').replace(/link [^ ]+->[^ ]+/g, 'link');
const lessons = fs.readdirSync(dir).filter((f) => f.endsWith('.names')).map((f) => f.slice(0, -6)).sort();
let samples = 0;
const sets = { any: new Set(), seen: new Set(), faint: new Set() };
const byClass = new Map(), byDetail = new Map(), byShape = new Map(), longest = new Map(), perLesson = new Map();
const add = (map, key, moment) => { if (!map.has(key)) map.set(key, new Set()); map.get(key).add(moment); };
for (const [n, lesson] of lessons.entries()) {
  const own = fs.readFileSync(path.join(dir, lesson + '.trace'), 'utf8').split('\n').filter((l) => l.startsWith('S\t')).length;
  samples += own;
  perLesson.set(lesson, { samples: own, seen: new Set() });
  for (const line of fs.readFileSync(path.join(dir, lesson + '.names'), 'utf8').split('\n')) {
    if (!line) continue;
    const [t, ca, da, cb, db, a, b, sa, sb] = line.split('\t');
    const sides = [[ca, da], [cb, db]].filter(([c]) => c !== '-');
    const moving = sides.filter(([c]) => c !== 'fixed');
    const rank = { known: 0, blind: 1, gliding: 2 };
    const [cls, detail] = moving.length ? moving.sort((x, y) => rank[x[0]] - rank[y[0]])[0] : sides[0];
    const moment = `${n}@${t}`, what = shape(`${a} overlaps ${b}`);
    const words = detail.replace(/ covered=.*/, '');
    sets.any.add(moment);
    if (Math.min(Number(sa), Number(sb)) < FAINT) { sets.faint.add(moment); continue; } // a ghost is in it: counted apart
    sets.seen.add(moment);
    perLesson.get(lesson).seen.add(t);
    add(byClass, cls === 'known' ? `known, a free spot ${words}` : cls, moment);
    add(byShape, what, moment);
    add(byDetail, `${cls}\t${words}\t${what}`, moment);
    add(longest, `${lesson}\t${cls} ${words}\t${a} overlaps ${b}`, moment);
  }
}
const pct = (set) => (100 * set.size / samples).toFixed(1).padStart(5) + '%';
const onlyFaint = new Set([...sets.faint].filter((m) => !sets.seen.has(m)));
console.log(`${lessons.length} lessons, ${samples} moments`);
console.log(`  a name stood on:                         ${pct(sets.any)}`);
console.log(`  with both things drawn in full:          ${pct(sets.seen)}`);
console.log(`  only where one of the two is a ghost:    ${pct(onlyFaint)}`);
const shares = [...perLesson.values()].map((l) => 100 * l.seen.size / l.samples).sort((x, y) => x - y);
console.log(`  per lesson, in full: median ${shares[shares.length >> 1].toFixed(1)}%, most ${shares.at(-1).toFixed(1)}%, lessons over 5%: ${shares.filter((s) => s > 5).length}`);
console.log('\n-- drawn in full, by what the placer knew (a moment can hold several)');
for (const [k, v] of [...byClass].sort((x, y) => y[1].size - x[1].size)) console.log(`  ${pct(v)}  ${k}`);
console.log('\n-- drawn in full, by kind of overlap');
for (const [k, v] of [...byShape].sort((x, y) => y[1].size - x[1].size).slice(0, 14)) console.log(`  ${pct(v)}  ${k}`);
console.log('\n-- drawn in full, in detail');
for (const [k, v] of [...byDetail].sort((x, y) => y[1].size - x[1].size).slice(0, 32)) { const [c, d, w] = k.split('\t'); console.log(`  ${pct(v)}  ${c.padEnd(8)} ${d.padEnd(40)} ${w}`); }
if (process.argv.includes('--longest')) {
  console.log('\n-- drawn in full: the cases that stand longest');
  for (const [k, v] of [...longest].sort((x, y) => y[1].size - x[1].size).slice(0, 30)) { const [l, c, m] = k.split('\t'); const ts = [...v].map((x) => Number(x.split('@')[1])); console.log(`  ${(v.size / 10).toFixed(0).padStart(4)} s  ${l}  from ${Math.min(...ts).toFixed(1)} s  ${c}: ${m}`); }
}
