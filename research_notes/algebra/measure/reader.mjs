// The reader held against every formula of the kept lessons (the bar's lines 1 and 2):
//   node research_notes/algebra/measure/reader.mjs FORMULAS.txt [HELPER_BEFORE.mjs]
// FORMULAS.txt: one formula's source a line. For each: the reply with its terms is the plain reply with terms
// added (the same glyphs in the same order), every glyph's term is one of the list or none, and, given the
// typesetter as it was before (a copy of the old tools/tex/tex2paths.mjs beside the new one), the plain reply is
// that one's reply byte for byte.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../..');
const [list, before] = process.argv.slice(2);
const helperOf = (file) => {
  const p = spawn(process.execPath, [file], { stdio: ['pipe', 'pipe', 'inherit'] });
  const waiting = [];
  let buffer = '';
  p.stdout.on('data', (d) => {
    buffer += d;
    for (let nl; (nl = buffer.indexOf('\n')) >= 0; buffer = buffer.slice(nl + 1)) waiting.shift()(buffer.slice(0, nl));
  });
  return { ask: (tex, terms) => new Promise((done) => { waiting.push(done); p.stdin.write(JSON.stringify({ tex, display: true, ...(terms ? { terms: true } : {}) }) + '\n'); }), end: () => p.stdin.end() };
};
const now = helperOf(path.join(root, 'tools/tex/tex2paths.mjs')), was = before ? helperOf(path.resolve(before)) : null;
const formulas = fs.readFileSync(list, 'utf8').split('\n').filter(Boolean);
let read = 0, refused = 0, other = 0, range = 0, changed = 0, terms = 0, inTerms = 0, glyphs = 0;
const bad = [];
for (const tex of formulas) {
  const plainText = await now.ask(tex, false), plain = JSON.parse(plainText), withTerms = JSON.parse(await now.ask(tex, true));
  if (was && (await was.ask(tex, false)) !== plainText) { changed++; bad.push(['plain reply changed', tex]); }
  if (!plain.ok) { refused++; if (withTerms.ok) bad.push(['refused plain, read with terms', tex]); continue; }
  if (!withTerms.ok || !Array.isArray(withTerms.terms)) { bad.push(['not read with terms', tex]); continue; }
  read++;
  const bare = JSON.stringify({ ...withTerms, terms: undefined, glyphs: withTerms.glyphs.map(({ t, ...g }) => g) });
  if (bare !== JSON.stringify(plain)) { other++; bad.push(['other glyphs with terms', tex]); }
  if (withTerms.glyphs.some((g) => g.t !== undefined && !(Number.isInteger(g.t) && g.t >= 0 && g.t < withTerms.terms.length))) { range++; bad.push(['a term out of range', tex]); }
  terms += withTerms.terms.length; glyphs += withTerms.glyphs.length; inTerms += withTerms.glyphs.filter((g) => g.t !== undefined).length;
}
now.end(); was?.end();
console.log(`${formulas.length} formulas: ${read} read with their terms, ${refused} the typesetter refuses either way`);
console.log(`${other} with other glyphs when terms are asked for, ${range} with a term out of range${was ? `, ${changed} whose plain reply is not the reply of the typesetter before` : ''}`);
console.log(`${terms} terms in all, ${(terms / Math.max(1, read)).toFixed(1)} a formula; ${inTerms} of ${glyphs} glyphs in a term`);
for (const [why, tex] of bad.slice(0, 12)) console.log(`  ${why}: ${tex.slice(0, 100)}`);
process.exit(bad.length ? 1 : 0);
