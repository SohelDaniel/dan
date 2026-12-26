// Transitions regression: play every script through a trace (markup/trace.hpp) and hold what happens between
// the layout report's looks against a saved baseline: collisions under a second, collisions that stay, moments
// with a name or two bodies overlapped (`names`: a name, both things drawn in full), things the layout moved that
// the script did not touch.
//   node tests/transitions-scripts.mjs           report + compare (exit 1 if any script got worse)
//   node tests/transitions-scripts.mjs --save    save the current results as the baseline (only on purpose)
//   node tests/transitions-scripts.mjs --feature names   the same scripts with a change still being proven switched on
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { playAll, numbers } from '../tools/transitions.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const save = process.argv.includes('--save');
const BASE = path.join(ROOT, 'tests', 'golden', 'transitions.json');
const TOL = 3;                                             // samples of slack for a count of moments (sampling is time-based)
const COUNTED = ['brief', 'lasting', 'shuffles', 'resizes']; // must not rise at all (resizes: the whole stage at another scale mid-scene)
const MOMENTS = ['named', 'names', 'bodies'];              // may not rise by more than TOL

const files = [...fs.readdirSync(path.join(ROOT, 'scripts')).filter((f) => f.endsWith('.dan')).map((f) => 'scripts/' + f),
  ...['exemplars', 'examples'].flatMap((d) => fs.readdirSync(path.join(ROOT, 'chat', d)).filter((f) => f.endsWith('.dan')).map((f) => `chat/${d}/${f}`))].sort();
const tutor = path.join(ROOT, process.platform === 'win32' ? 'tutor.exe' : 'tutor');
const features = process.argv.flatMap((a, i) => (a === '--feature' && process.argv[i + 1] ? [process.argv[i + 1]] : []));
if (save && features.length) { console.error('the baseline is the engine as it is released: it is not saved with a feature switched on'); process.exit(2); }
const played = await playAll(files.map((f) => path.join(ROOT, f)), { tutor, features, jobs: 4 });
const base = fs.existsSync(BASE) ? JSON.parse(fs.readFileSync(BASE, 'utf8')) : {};

let worse = 0;
const now = {}, sum = Object.fromEntries([...COUNTED, ...MOMENTS, 'pushed', 'arrivals'].map((k) => [k, 0]));
const pad = (s, n) => String(s).padEnd(n);
console.log(pad('script', 34), pad('brief', 6), pad('stays', 6), pad('named', 6), pad('bodies', 7), pad('moved', 6), pad('pushed', 8), 'vs baseline');
files.forEach((f, i) => {
  if (played[i].error) { console.log(pad(f, 34), 'ERROR', played[i].error.trim().split('\n').pop()); worse++; return; }
  const n = now[f] = numbers(played[i]), b = base[f];
  for (const k of Object.keys(sum)) sum[k] += n[k];
  let verdict = '';
  if (b) {
    const up = [...COUNTED.filter((k) => n[k] > b[k]), ...MOMENTS.filter((k) => n[k] > b[k] + TOL)];
    const down = [...COUNTED.filter((k) => n[k] < b[k]), ...MOMENTS.filter((k) => n[k] < b[k] - TOL)];
    verdict = up.length ? `WORSE (${up.map((k) => `${k} ${b[k]} -> ${n[k]}`).join(', ')})` : down.length ? `better (${down.map((k) => `${k} ${b[k]} -> ${n[k]}`).join(', ')})` : 'same';
    if (up.length) worse++;
  }
  console.log(pad(f, 34), pad(n.brief, 6), pad(n.lasting, 6), pad(n.named, 6), pad(n.bodies, 7), pad(n.shuffles, 6), pad(`${n.pushed}/${n.arrivals}`, 8), verdict);
});
console.log(`\n${files.length} scripts: ${sum.brief} collisions under a second, ${sum.lasting} that stay, a name overlapped in ${sum.named} moments and two bodies in ${sum.bodies}, ` +
  `${sum.shuffles} moves without need, ${sum.pushed} of ${sum.arrivals} arrivals push what is there`);
if (save) {
  fs.writeFileSync(BASE, JSON.stringify(Object.fromEntries(Object.entries(now).map(([f, n]) => [f, Object.fromEntries([...COUNTED, ...MOMENTS].map((k) => [k, n[k]]))])), null, 1) + '\n');
  console.log('saved baseline', path.relative(ROOT, BASE));
}
process.exit(!save && worse ? 1 : 0);
