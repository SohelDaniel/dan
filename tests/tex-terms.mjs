// The terms of a formula, as the typesetter reads them off its own tree (tools/tex/tex2paths.mjs with "terms"):
// what a term is, where it stands, and that a formula asked for without its terms is the reply it always was.
import { spawn } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const helper = spawn(process.execPath, [path.join(root, 'tools/tex/tex2paths.mjs')], { stdio: ['pipe', 'pipe', 'inherit'] });
const waiting = [];
let buffer = '';
helper.stdout.on('data', (d) => {
  buffer += d;
  for (let nl; (nl = buffer.indexOf('\n')) >= 0; buffer = buffer.slice(nl + 1)) waiting.shift()(JSON.parse(buffer.slice(0, nl)));
});
const ask = (tex, terms) => new Promise((done) => { waiting.push(done); helper.stdin.write(JSON.stringify({ tex, display: true, ...(terms ? { terms: true } : {}) }) + '\n'); });

let failed = 0;
const check = (name, ok, got) => {
  if (!ok) failed++;
  console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`);
};
// a formula's terms as the characters of their glyphs, in the order they stand
const read = async (tex) => {
  const r = await ask(tex, true);
  const said = r.terms.map(() => '');
  for (const g of r.glyphs) if (g.t !== undefined) said[g.t] += String.fromCodePoint(parseInt(g.k.split('-').pop(), 16) || 63);
  return { r, said, loose: r.glyphs.filter((g) => g.t === undefined).length };
};

{
  const { r, said, loose } = await read('3x + 2 = 2x + 7');
  check('a line\'s terms are what stands between its signs and its relation: 3x, 2, 2x, 7', said.length === 4 && r.terms[0] !== r.terms[1] && r.terms[1] !== r.terms[3], said);
  check('the signs and the relation belong to no term', loose === 3, loose);
  const moved = await read('3x - 2x = 7 - 2');
  check('a term has the same shape wherever it stands and whatever sign is before it', moved.r.terms[1] === r.terms[2] && moved.r.terms[3] === r.terms[1], [moved.r.terms, r.terms]);
}
{
  const { said, loose } = await read('2(x + 1) = 6');
  check('what stands in brackets is kept whole, with what it is multiplied by', said.length === 2 && loose === 1, [said, loose]);
  const frac = await read('\\frac{a + b}{2} - c = 0');
  check('a fraction is one term, whatever is added inside it', frac.said.length === 3 && frac.r.glyphs.filter((g) => g.t === 0).length >= 4, frac.said);
  const cells = await read('\\begin{aligned} a &= b & + c \\end{aligned}');
  check('a relation parts terms in whatever cell it stands', cells.said.length === 3, cells.said);
  const lead = await read('-x + 3 = 0');
  check('a minus a line begins with is a sign, not a part of its term', lead.said.length === 3 && lead.loose === 3, [lead.said, lead.loose]);
}
{
  const { r, said } = await read('\\begin{aligned} y &= 2x + 1 \\\\ y - 1 &= 2x \\end{aligned}');
  check('an aligned block is read cell by cell: y, 2x, 1, then y, 1, 2x', said.length === 6, said);
  check('and 2x is the same term in both rows', r.terms[1] === r.terms[5] && r.terms[2] === r.terms[4], r.terms);
  const list = await read('a = 1, b = 2');
  const apart = await read('a = 1 \\qquad b = 2');
  check('a comma and a wide space part terms as a sign does, each by itself', list.said.length === 4 && apart.said.length === 4, [list.said, apart.said]);
}
{
  const plain = await ask('3x + 2 = 2x + 7', false), withTerms = await ask('3x + 2 = 2x + 7', true);
  check('asked without its terms a formula says nothing of them', !('terms' in plain) && plain.glyphs.every((g) => !('t' in g)), Object.keys(plain));
  const bare = (r) => JSON.stringify({ ...r, terms: undefined, glyphs: r.glyphs.map(({ t, ...g }) => g) });
  check('and with them it is the same formula: the same glyphs in the same order', bare(plain) === bare(withTerms), null);
  const empty = await ask('', true);
  check('a formula of nothing has no terms and is no error', empty.ok === true && empty.terms.length === 0 && empty.glyphs.length === 0, empty);
}

helper.stdin.end();
console.log(failed ? `\n${failed} FAILED` : '\nall ok');
process.exit(failed ? 1 : 0);
