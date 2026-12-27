// How much of the algebra a lesson writes can a small grammar read, and how often is a step of it false?
// The count the plan asks for before any engine code (milestone 4.0).
//
//   node research_notes/algebra/measure/steps.mjs BOARDS… [--list] [--declined]
//   node research_notes/algebra/measure/steps.mjs --self-test
//
// BOARDS are files written by `./tutor LESSON.dan --board`: every state each formula of a lesson held, its
// \val{} values worked out. A state is cut into statements (at \qquad, \Rightarrow, the lines of an aligned
// block); a statement is a chain of sides joined by relations (a = b = c, x < 3).
//
// What is counted:
//   read          every side of every statement of the state is read by the grammar below
//   declined      one is not: by what stood in the way (a sum, an integral, a matrix, dots, …)
//   a numeric link    two neighbouring sides with no letters in them: both are numbers, so the relation between
//                     them is true or false. "True to the digits shown" when a number written with d decimals is
//                     the other side rounded to d decimals; "rounded wrongly" when it is off by less than one unit
//                     in its last digit; "true behind the digits" when it is false for the numbers as written and
//                     true for some numbers that round to them (0.29 / 0.2 = 1.43: the stage wrote each of three
//                     values rounded by itself); "still being written" when a later state of the same formula
//                     carries the line on (1/2 + 1/3 = 3/6, and then + 2/6); "false" beyond all that
//   an identity       two neighbouring sides over the same letters that agree at three random points
//   an equation       two sides over letters that do not: a definition or a condition, which nobody can call
//                     false by itself
//   a solving step    two statements that follow each other in one formula, each an equation in the same single
//                     letter: the step is sound when every root of the second is a root of the first. A first
//                     statement that only gives the letter a number (t = 0, and later t = 1) is a value shown,
//                     not a line of a derivation, and begins no step
//
// The grammar: numbers, letters with indices, Greek, \frac \sqrt ^ _ ( ) [ ] | |, + - \cdot \times / \div,
// products written side by side, \sin \cos \tan \ln \log \exp, e^x, \pi, n!, \binom, a percent sign, words in
// \text{} (a unit after a number, else a name), f(x) for the letters f g h F G Q N (tried also as f times x), and
// P(…), E[…], Var(…), Cov(…) as the name of one quantity, whatever stands in the bracket. A question mark is a
// name too: "= ?" asks, and states nothing to judge.
// It reads; it does not simplify. Two sides are compared by their values at random points, which is what tells
// an identity from a slip with chance next to one.
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

// ------------------------------------------------------------------------------------------------ the reader

class Declined extends Error {}
const decline = (why) => { throw new Declined(why); };

const SPACES = new Set(['\\,', '\\;', '\\!', '\\:', '\\ ', '\\quad', '\\enspace', '\\displaystyle', '\\textstyle', '\\limits', '\\nolimits']);
const SIZERS = new Set(['\\left', '\\right', '\\big', '\\Big', '\\bigg', '\\Bigg', '\\bigl', '\\bigr', '\\Bigl', '\\Bigr', '\\biggl', '\\biggr']);
const RELATIONS = { '=': '=', '\\neq': '!=', '\\ne': '!=', '<': '<', '>': '>', '\\le': '<=', '\\leq': '<=', '\\ge': '>=', '\\geq': '>=', '\\approx': '~', '\\simeq': '~', '≈': '~', '≤': '<=', '≥': '>=', '≠': '!=' };
const BREAKS = new Set(['\\qquad', '\\Rightarrow', '\\implies', '\\iff', '\\Longrightarrow', '\\Leftrightarrow', '\\therefore', '⇒']);
const GREEK = new Set('alpha beta gamma delta epsilon varepsilon zeta eta theta vartheta iota kappa lambda mu nu xi rho sigma tau upsilon phi varphi chi psi omega Gamma Delta Theta Lambda Xi Pi Sigma Upsilon Phi Psi Omega ell hbar'.split(' ').map((n) => '\\' + n));
const FUNCTIONS = { '\\sin': Math.sin, '\\cos': Math.cos, '\\tan': Math.tan, '\\ln': Math.log, '\\exp': Math.exp, '\\arctan': Math.atan, '\\sinh': Math.sinh, '\\cosh': Math.cosh, '\\tanh': Math.tanh };
const ACCENTS = new Set(['\\bar', '\\overline', '\\hat', '\\vec', '\\tilde', '\\mathbf', '\\boldsymbol', '\\mathbb', '\\mathcal', '\\dot', '\\ddot', '\\widehat', '\\underline']);
const QUANTITIES = new Set(['P', 'E', 'Pr', 'Var', 'Cov', 'Corr', 'SD', 'sd']); // with a bracket: the name of one quantity
const WORDS = new Set(['\\text', '\\mathrm', '\\operatorname', '\\textbf', '\\textit', '\\mathit', '\\textrm', '\\mathsf', '\\textsf', '\\texttt', '\\mathtt']);
const BEYOND = {
  'a sum, product, integral or limit': ['\\sum', '\\prod', '\\int', '\\iint', '\\oint', '\\lim', '\\partial', '\\nabla', '\\infty', '\\max', '\\min', '\\arg', '\\sup', '\\inf'],
  'a matrix or cases': ['\\begin', '\\end', '\\matrix', '\\pmatrix', '\\bmatrix'],
  'dots': ['\\dots', '\\ldots', '\\cdots', '\\vdots', '\\ddots', '…'],
  'sets, logic or arrows': ['\\in', '\\notin', '\\cup', '\\cap', '\\subset', '\\subseteq', '\\to', '\\rightarrow', '\\leftarrow', '\\mapsto', '\\mid', '\\land', '\\lor', '\\neg', '\\forall', '\\exists', '\\emptyset', '\\setminus', '→', '\\gets', '\\propto', '\\sim', '\\equiv', '\\cong', '\\perp', '\\parallel', '\\angle', '\\triangle'],
  'plus-or-minus, degrees or a struck term': ['\\pm', '\\mp', '\\circ', '\\cancel', '\\bcancel', '\\xcancel', '\\not'],
};
const beyond = (token) => { for (const [why, list] of Object.entries(BEYOND)) if (list.includes(token)) return why; return null; };

// tex -> tokens; \textcolor{name}{…} and sizers are dropped here, so a coloured term reads as the term
export function tokens(tex) {
  const out = [];
  for (let i = 0; i < tex.length;) {
    const c = tex[i];
    if (/\s/.test(c)) { i++; continue; }
    if (c === '\\') {
      const word = /^\\[a-zA-Z]+/.exec(tex.slice(i));
      const tok = word ? word[0] : tex.slice(i, i + 2);
      i += tok.length;
      if (tok === '\\\\') { out.push('\\\\'); continue; }
      if (SPACES.has(tok) || SIZERS.has(tok)) continue;
      if (tok === '\\textcolor' || tok === '\\color') { // its first group is a name: skipped
        while (/\s/.test(tex[i] || '')) i++;
        if (tex[i] === '{') i = tex.indexOf('}', i) + 1 || tex.length;
        continue;
      }
      if (WORDS.has(tok)) { // the words of a group, as one token
        while (/\s/.test(tex[i] || '')) i++;
        if (tex[i] !== '{') decline('a matrix or cases'); // A^{\mathsf T}: a letter in another face is a transpose here
        const end = tex.indexOf('}', i);
        out.push('"' + tex.slice(i + 1, end < 0 ? tex.length : end).trim());
        i = end < 0 ? tex.length : end + 1;
        continue;
      }
      out.push(tok === '\\dfrac' || tok === '\\tfrac' ? '\\frac' : tok === '\\times' || tok === '\\cdot' ? '*' : tok === '\\div' ? '/' : tok);
      if (out.at(-1) === '\\frac' || tok === '\\binom') // \tfrac12 is a half: with no braces each digit is an argument
        for (let arg = 0; arg < 2; arg++) {
          while (/\s/.test(tex[i] || '')) i++;
          if (/\d/.test(tex[i] || '')) out.push('#' + tex[i++]);
          else break;
        }
      continue;
    }
    const number = /^(\d+(?:[.,]\d{3})*(?:\.\d+)?|\.\d+)/.exec(tex.slice(i));
    if (number && /\d/.test(c + (tex[i + 1] || ''))) {
      // 1,000 and 1{,}000 are one number; 0.5 keeps its digits as written (how many were shown matters)
      let text = /^\d{1,3}(,\d{3})+(\.\d+)?/.test(number[0]) ? number[0] : /^(\d+(\.\d+)?|\.\d+)(e[-+]?\d+)?/.exec(tex.slice(i))[0]; // (3.67e-06: a value near zero, as the stage writes one)
      i += text.length;
      while (tex.slice(i, i + 3) === '{,}' && /^\d{3}/.test(tex.slice(i + 3))) { text += tex.slice(i + 3, i + 6); i += 6; }
      out.push('#' + text.replace(/,/g, ''));
      continue;
    }
    out.push(c === '×' || c === '·' || c === '⋅' ? '*' : c === '−' || c === '–' ? '-' : c === '÷' ? '/' : c);
    i++;
  }
  return out;
}

// The statements of a state: split where the script set things apart, and an aligned block's lines. A line that
// begins with a relation carries on the chain of the line before it.
export function statements(tex) {
  const stripped = tex.replace(/\\begin\{(aligned|align\*?|gathered|split)\}/g, '').replace(/\\end\{(aligned|align\*?|gathered|split)\}/g, '');
  const toks = tokens(stripped);
  const parts = [[]];
  let depth = 0, bracket = 0;
  for (const t of toks) {
    if (t === '{') depth++;
    if (t === '}') depth--;
    if (t === '(' || t === '[') bracket++;
    if (t === ')' || t === ']') bracket = Math.max(0, bracket - 1);
    if (depth === 0 && (BREAKS.has(t) || t === '\\\\')) { parts.push([]); bracket = 0; continue; }
    if (depth === 0 && bracket === 0 && (t === ',' || t === ';' || t === ':')) { parts.push([]); continue; } // n = 3, j = 2: …
    if (t === '&') continue;
    parts.at(-1).push(t);
  }
  const out = [];
  for (const p of parts.filter((p) => p.length)) {
    if (RELATIONS[p[0]] && out.length) out.at(-1).push(...p);
    else out.push(p);
  }
  return out;
}

// a statement's sides and the relations between them, at the top level of its groups
export function chain(toks) {
  const sides = [[]], rels = [];
  let depth = 0;
  for (const t of toks) {
    if (t === '{' || t === '(' || t === '[') depth++;
    if (t === '}' || t === ')' || t === ']') depth--;
    if (depth === 0 && RELATIONS[t]) { rels.push(RELATIONS[t]); sides.push([]); continue; }
    sides.at(-1).push(t);
  }
  return { sides, rels };
}

// one side -> a tree: {num, shown}, {sym}, {op, a, b}, {neg}, {fn, arg}, {call, name, args}, {unit}
export function read(toks, { calls = true } = {}) {
  let i = 0;
  const peek = () => toks[i], take = () => toks[i++];
  const startsFactor = (t) => t !== undefined && (t[0] === '#' || t[0] === '"' || /^[a-zA-Z]$/.test(t) || t === '(' || t === '[' || t === '{' || t === '|' && false ||
    t === '\\frac' || t === '\\sqrt' || t === '\\binom' || t === '\\pi' || GREEK.has(t) || FUNCTIONS[t] || t === '\\log' || ACCENTS.has(t) || t === '\\lfloor' || t === '\\lceil' || t === '\\underbrace' || t === '\\overbrace' || t === '\\boxed');
  const group = () => { // {…} or one token
    if (peek() === '{') { take(); const e = expr(); if (take() !== '}') decline('a group that does not close'); return e; }
    return atom();
  };
  const whole = () => { // a bracket and all it holds, as writing: the (X = 3) of P(X = 3)
    const open = take(), close = open === '(' ? ')' : ']';
    let s = open, deep = 1;
    while (i < toks.length && deep > 0) { const t = take(); if (t === open) deep++; if (t === close) deep--; s += String(t).replace(/^[#"]/, ''); }
    if (deep > 0) decline('a bracket that does not close');
    return s;
  };
  const name = () => { // what an index holds, as writing: x_{12}, x_{\text{max}}, \sigma_x
    if (peek() !== '{') return String(take()).replace(/^[#"]/, '');
    take();
    let s = '', depth = 1;
    while (i < toks.length && depth > 0) { const t = take(); if (t === '{') depth++; if (t === '}' && --depth === 0) break; s += String(t).replace(/^[#"]/, ''); }
    return s;
  };
  function atom() {
    const t = take();
    if (t === undefined) decline('a side that ends early');
    const far = beyond(t);
    if (far) decline(far);
    if (t[0] === '#') return { num: Number(t.slice(1)), shown: /e/.test(t) ? 99 : (t.split('.')[1] || '').length };
    if (t[0] === '"') return QUANTITIES.has(t.slice(1)) && (peek() === '(' || peek() === '[') ? { sym: t.slice(1) + whole() } : { word: t.slice(1) };
    if (t === '?') return { sym: '?' };
    if (t === '(' || t === '[') { const e = expr(); const c = take(); if (c !== ')' && c !== ']') decline(c === ',' ? 'a vector, a point or a list in a bracket' : 'a bracket that does not close'); return e; }
    if (t === '{') { const e = expr(); if (take() !== '}') decline('a group that does not close'); return e; }
    if (t === '|') { const e = expr(); if (take() !== '|') decline('a bar that does not close'); return { fn: Math.abs, arg: e }; }
    if (t === '\\lfloor') { const e = expr(); if (take() !== '\\rfloor') decline('a floor that does not close'); return { fn: Math.floor, arg: e }; }
    if (t === '\\lceil') { const e = expr(); if (take() !== '\\rceil') decline('a ceiling that does not close'); return { fn: Math.ceil, arg: e }; }
    if (t === '\\frac') { const a = group(), b = group(); return { op: '/', a, b }; }
    if (t === '\\binom') { const a = group(), b = group(); return { call: 'binom', args: [a, b] }; }
    if (t === '\\sqrt') {
      let n = null;
      if (peek() === '[') { take(); n = expr(); if (take() !== ']') decline('a root with no index'); }
      const a = group();
      return n ? { op: '^', a, b: { op: '/', a: { num: 1, shown: 0 }, b: n } } : { fn: Math.sqrt, arg: a };
    }
    if (t === '\\underbrace' || t === '\\overbrace' || t === '\\boxed') {
      const e = group();
      if ((peek() === '_' || peek() === '^') && t !== '\\boxed') { take(); name(); } // its label is writing, not algebra
      return e;
    }
    if (t === '\\pi') return { num: Math.PI, shown: 99 };
    if (FUNCTIONS[t] || t === '\\log') {
      let power = null, base = null;
      if (t === '\\log' && peek() === '_') { take(); base = group(); }
      if (peek() === '^') { take(); power = group(); }
      const arg = peek() === '(' || peek() === '{' ? atom() : product(true); // \sin 2x is the sine of 2x
      const fn = t === '\\log' ? Math.log10 : FUNCTIONS[t];
      let e = base ? { op: '/', a: { fn: Math.log, arg }, b: { fn: Math.log, arg: base } } : { fn, arg };
      if (power) e = { op: '^', a: e, b: power };
      return e;
    }
    if (ACCENTS.has(t)) { const inner = name(); return symbol(t.slice(1) + '(' + inner + ')'); }
    if (GREEK.has(t)) return symbol(t.slice(1));
    if (/^[a-zA-Z]$/.test(t)) return symbol(t);
    if (t === '\\%' || t === '%') decline('a percent sign with nothing before it');
    decline(/^\\/.test(t) ? `a command the grammar has no reading for (${t})` : `a sign the grammar has no reading for (${t})`);
  }
  function symbol(base) {
    let sym = base;
    while (peek() === "'") { take(); sym += "'"; }
    if (peek() === '_') { take(); sym += '_' + name(); }
    while (peek() === "'") { take(); sym += "'"; }
    if (QUANTITIES.has(base) && (peek() === '(' || peek() === '[')) return { sym: sym + whole() }; // P(X = 3), E[X]
    // f(x): a function of x for the letters that are usually one; else f times (x)
    if (calls && /^[fghFGQN]('*)(_.*)?$/.test(sym) && peek() === '(') {
      take();
      const args = [expr()];
      while (peek() === ',') { take(); args.push(expr()); }
      if (take() !== ')') decline('a bracket that does not close');
      return { call: sym, args };
    }
    return { sym };
  }
  function postfix() {
    let e = atom();
    for (;;) {
      if (peek() === '^') {
        take();
        const p = group();
        e = e.sym === 'e' ? { fn: Math.exp, arg: p } : { op: '^', a: e, b: p };
      } else if (peek() === '!') { take(); e = { call: 'fact', args: [e] }; }
      else if (peek() === '\\%' || peek() === '%') { take(); e = { op: '/', a: e, b: { num: 100, shown: 0 }, percent: true }; }
      else if (peek() === '_' && e.num === undefined) { take(); name(); } // an index on a bracket: writing
      else break;
    }
    return e;
  }
  function unary() {
    if (peek() === '-') { take(); return { neg: unary() }; }
    if (peek() === '+') { take(); return unary(); }
    return postfix();
  }
  function product(juxtaposedOnly = false) { // a b c, a * b, a / b
    let e = unary();
    for (;;) {
      const t = peek();
      if (!juxtaposedOnly && (t === '*' || t === '/')) { take(); e = { op: t, a: e, b: unary() }; continue; }
      if (startsFactor(t)) {
        const b = postfix();
        e = b.word !== undefined && (e.num !== undefined || e.op) ? { op: '*', a: e, b: { unit: b.word } } : { op: '*', a: e, b };
        continue;
      }
      break;
    }
    return e;
  }
  function expr() {
    let e = product();
    while (peek() === '+' || peek() === '-') { const op = take(); e = { op, a: e, b: product() }; }
    return e;
  }
  if (!toks.length) decline('an empty side');
  const e = expr();
  if (i < toks.length) {
    const far = beyond(toks[i]);
    decline(far || (toks[i] === ',' || toks[i] === ';' ? 'a list' : toks[i] === ':' ? 'a colon' : `something left over (${toks[i]})`));
  }
  return e;
}

// ------------------------------------------------------------------------------------------------ values

const hash = (s) => { let h = 2166136261; for (const c of s) { h ^= c.charCodeAt(0); h = Math.imul(h, 16777619); } return ((h >>> 0) % 100000) / 100000; };
const fact = (n) => { if (n < 0 || n !== Math.round(n) || n > 170) return NaN; let f = 1; for (let k = 2; k <= n; k++) f *= k; return f; };

export function letters(e, into = new Set()) {
  if (!e || typeof e !== 'object') return into;
  if (e.sym !== undefined) into.add(e.sym);
  if (e.word !== undefined) into.add('"' + e.word);
  if (e.call !== undefined && e.call !== 'fact' && e.call !== 'binom') into.add(e.call + '()');
  for (const k of ['a', 'b', 'arg', 'neg']) letters(e[k], into);
  for (const a of e.args || []) letters(a, into);
  return into;
}

// the value of a tree where each letter is the number `at` gives it (a name -> a number; `seed` tells points apart)
export function value(e, at) {
  if (e.num !== undefined) return e.num;
  if (e.unit !== undefined) return 1;
  if (e.sym !== undefined) return at(e.sym);
  if (e.word !== undefined) return at('"' + e.word);
  if (e.neg) return -value(e.neg, at);
  if (e.fn) return e.fn(value(e.arg, at));
  if (e.call === 'fact') return fact(value(e.args[0], at));
  if (e.call === 'binom') { const n = value(e.args[0], at), k = value(e.args[1], at); return fact(n) / (fact(k) * fact(n - k)); }
  if (e.call) return 0.5 + 2 * hash(e.call + ':' + e.args.map((a) => value(a, at).toPrecision(9)).join(',') + ':' + at('')); // a function nobody defined: the same for the same arguments
  const a = value(e.a, at), b = value(e.b, at);
  return e.op === '+' ? a + b : e.op === '-' ? a - b : e.op === '*' ? a * b : e.op === '/' ? a / b : Math.pow(a, b);
}
const point = (seed) => (name) => (name === '' ? seed : 0.6 + 1.7 * hash(name + '#' + seed));

// a side that is one written number: {value, shown decimals}; null otherwise
const literal = (e) => (e.num !== undefined && e.shown < 99 ? e : e.neg && e.neg.num !== undefined ? { num: -e.neg.num, shown: e.neg.shown }
  : e.op === '*' && e.b.unit !== undefined ? literal(e.a) : e.percent && e.a.num !== undefined ? { num: e.a.num / 100, shown: e.a.shown + 2 } : null);

// two numbers under a relation: 'true', 'shown' (true to the digits written), 'rounded' (off by under one unit of
// the last digit written), 'false'
export function holds(rel, a, b, la, lb) {
  if (!Number.isFinite(a) || !Number.isFinite(b)) return 'unread';
  const close = Math.abs(a - b) <= 1e-9 * Math.max(1, Math.abs(a), Math.abs(b));
  if (rel === '<') return a < b ? 'true' : 'false';
  if (rel === '>') return a > b ? 'true' : 'false';
  if (rel === '<=') return a <= b || close ? 'true' : 'false';
  if (rel === '>=') return a >= b || close ? 'true' : 'false';
  if (rel === '!=') return close ? 'false' : 'true';
  if (close) return 'true';
  const units = [la, lb].filter(Boolean).map((l) => Math.pow(10, -l.shown));
  const unit = units.length ? Math.max(...units) : 0; // the coarser of the two written numbers
  if (rel === '~') return Math.abs(a - b) <= Math.max(unit, 0.02 * Math.max(Math.abs(a), Math.abs(b))) ? 'true' : 'false';
  if (unit && Math.abs(a - b) <= 0.5000001 * unit) return 'shown';
  if (unit && Math.abs(a - b) < unit) return 'rounded';
  return 'false';
}

// The values a side can have when each number written with decimals stands for any number that rounds to it
// ([lo, hi]); null where that cannot be followed through (a letter, a function that turns, a divisor that can be 0).
export function range(e) {
  if (e.num !== undefined) { const half = e.shown >= 1 && e.shown < 99 ? 0.5 * Math.pow(10, -e.shown) : 0; return [e.num - half, e.num + half]; }
  if (e.unit !== undefined) return [1, 1];
  if (e.neg) { const r = range(e.neg); return r && [-r[1], -r[0]]; }
  if (e.fn === Math.sqrt || e.fn === Math.exp || e.fn === Math.log || e.fn === Math.log10) { const r = range(e.arg); return r && r[0] > 0 ? [e.fn(r[0]), e.fn(r[1])] : null; }
  if (!e.op) return null;
  const a = range(e.a), b = range(e.b);
  if (!a || !b) return null;
  if (e.op === '+') return [a[0] + b[0], a[1] + b[1]];
  if (e.op === '-') return [a[0] - b[1], a[1] - b[0]];
  if (e.op === '/' && b[0] <= 0 && b[1] >= 0) return null;
  if (e.op === '^' && !(a[0] > 0)) return b[0] === b[1] && a[0] === a[1] ? [Math.pow(a[0], b[0]), Math.pow(a[0], b[0])] : null;
  const f = e.op === '*' ? (x, y) => x * y : e.op === '/' ? (x, y) => x / y : Math.pow;
  const ends = [f(a[0], b[0]), f(a[0], b[1]), f(a[1], b[0]), f(a[1], b[1])];
  return ends.every(Number.isFinite) ? [Math.min(...ends), Math.max(...ends)] : null;
}
const meet = (a, b) => a && b && a[0] <= b[1] + 1e-12 && b[0] <= a[1] + 1e-12;

// where a tree of one letter is zero between -50 and 50 (for a solving step): by sign changes on a fine grid
function roots(e, letter) {
  const f = (x) => value(e, (name) => (name === letter ? x : NaN));
  const found = [];
  let px = -50, pf = f(px);
  for (let k = 1; k <= 4000; k++) {
    const x = -50 + k * 0.025, fx = f(x);
    if (Number.isFinite(pf) && Number.isFinite(fx) && (pf === 0 || (pf < 0) !== (fx < 0))) {
      let lo = px, hi = x, flo = pf;
      for (let s = 0; s < 60; s++) { const mid = (lo + hi) / 2, fm = f(mid); if ((fm < 0) === (flo < 0)) { lo = mid; flo = fm; } else hi = mid; }
      const r = (lo + hi) / 2;
      if (Math.abs(f(r)) < 1e-6 && !found.some((q) => Math.abs(q - r) < 1e-4)) found.push(r);
    }
    px = x; pf = fx;
  }
  return found;
}

// ------------------------------------------------------------------------------------------------ one state

// What a state of a formula says, statement by statement. For each: its sides read (or why not), and for each
// pair of neighbouring sides what could be told.
export function judge(tex) {
  const out = { read: true, declined: null, links: [], equations: [], texts: [] };
  let parts;
  try { parts = statements(tex); } catch (e) { if (!(e instanceof Declined)) throw e; return { ...out, read: false, declined: e.message }; }
  for (const toks of parts) {
    out.texts.push(toks.join(' '));
    const { sides, rels } = chain(toks);
    const readAll = (calls) => sides.map((s) => read(s, { calls }));
    let trees;
    try { trees = readAll(true); } catch (e) { if (!(e instanceof Declined)) throw e; out.read = false; out.declined ??= e.message; continue; }
    let plain = null; // every letter before a bracket read as a factor
    try { plain = readAll(false); } catch { plain = null; }
    for (let k = 0; k < rels.length; k++) {
      const link = (ts) => {
        const [a, b] = [ts[k], ts[k + 1]];
        const names = new Set([...letters(a), ...letters(b)]);
        if (!names.size) {
          const verdict = holds(rels[k], value(a, point(1)), value(b, point(1)), literal(a), literal(b));
          const behind = (verdict === 'false' || verdict === 'rounded') && (rels[k] === '=' || rels[k] === '~') && meet(range(a), range(b));
          return { kind: 'numeric', verdict: behind ? 'behind' : verdict };
        }
        const same = [...letters(a)].every((n) => letters(b).has(n)) && [...letters(b)].every((n) => letters(a).has(n));
        if (!same || rels[k] !== '=') return { kind: 'equation' };
        const agree = [1, 2, 3].every((seed) => holds('=', value(a, point(seed)), value(b, point(seed))) === 'true');
        return { kind: agree ? 'identity' : 'equation' };
      };
      let l = link(trees);
      if (plain && (l.kind === 'equation' || l.verdict === 'false' || l.verdict === 'behind')) { const other = link(plain); if (other.kind === 'identity' || other.verdict === 'true' || other.verdict === 'shown') l = other; }
      out.links.push({ ...l, rel: rels[k], text: toks.join(' ') });
    }
    // an equation in one letter, for the step from the statement before: left minus right
    if (rels.length === 1 && rels[0] === '=') {
      const names = [...new Set([...letters(trees[0]), ...letters(trees[1])])];
      const gives = trees[0].sym !== undefined && !letters(trees[1]).size; // t = 0: a value shown
      if (names.length === 1 && /^[A-Za-z]/.test(names[0]) && !/[("?]/.test(names[0])) out.equations.push({ letter: names[0], gives, tree: { op: '-', a: trees[0], b: trees[1] }, text: toks.join(' ') });
      else out.equations.push(null);
    } else out.equations.push(null);
  }
  return out;
}

// the solving steps among statements that follow each other (within a state, and from a state's last to the next
// state's first): same single letter on both, the roots compared
export function solvingSteps(judged) {
  const eqs = judged.flatMap((j) => (j.read ? j.equations : [null]));
  const steps = [];
  for (let k = 1; k < eqs.length; k++) {
    const [a, b] = [eqs[k - 1], eqs[k]];
    if (!a || !b || a.letter !== b.letter || a.text === b.text || a.gives) continue;
    const ra = roots(a.tree, a.letter), rb = roots(b.tree, b.letter);
    if (!ra.length || !rb.length) continue; // nothing found in reach: not judged
    const sound = rb.every((r) => ra.some((q) => Math.abs(q - r) < 1e-3)); // a step may lose no root it keeps: every root after was one before
    steps.push({ sound, from: a.text, to: b.text });
  }
  return steps;
}

// ------------------------------------------------------------------------------------------------ the count

function selfTest() {
  let failed = 0;
  const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
  const kinds = (tex) => { const j = judge(tex); return j.read ? j.links.map((l) => l.kind + (l.verdict ? ':' + l.verdict : '')).join(' ') : 'declined: ' + j.declined; };
  check('a sum of numbers that is right', kinds('2 + 3 = 5') === 'numeric:true', kinds('2 + 3 = 5'));
  check('and one that is wrong', kinds('2 + 3 = 6') === 'numeric:false', kinds('2 + 3 = 6'));
  check('a chain: each link by itself', kinds('64 \\times \\tfrac{1}{2} = 32 = 2^5') === 'numeric:true numeric:true', kinds('64 \\times \\tfrac{1}{2} = 32 = 2^5'));
  check('a number rounded to the digits shown', kinds('\\frac{1}{3} = 0.33') === 'numeric:shown', kinds('\\frac{1}{3} = 0.33'));
  check('a number cut off where it should be rounded', kinds('\\frac{2}{3} = 0.66') === 'numeric:rounded', kinds('\\frac{2}{3} = 0.66'));
  check('a number that is neither', kinds('\\frac{2}{3} = 0.76') === 'numeric:false', kinds('\\frac{2}{3} = 0.76'));
  check('about equal is looser', kinds('\\pi \\approx 3.14') === 'numeric:true' && kinds('\\sqrt{2} \\approx 1.2') === 'numeric:false', [kinds('\\pi \\approx 3.14'), kinds('\\sqrt{2} \\approx 1.2')]);
  check('an identity over letters', kinds('a(b + c) = ab + ac') === 'identity', kinds('a(b + c) = ab + ac'));
  check('a wrong one is only an equation: nobody can call it false by itself', kinds('(a + b)^2 = a^2 + b^2') === 'equation', kinds('(a + b)^2 = a^2 + b^2'));
  check('a definition is an equation', kinds('E = \\frac{1}{2} m v^2') === 'equation', kinds('E = \\frac{1}{2} m v^2'));
  check('a coloured term reads as the term', kinds('\\textcolor{mass}{m} \\cdot 2 = 2\\textcolor{mass}{m}') === 'identity', kinds('\\textcolor{mass}{m} \\cdot 2 = 2 m'));
  check('indices are part of a name', kinds('x_1 + x_2 = x_2 + x_1') === 'identity' && kinds('x_1 = x_2') === 'equation', kinds('x_1 = x_2'));
  check('f(x) is a function of x, the same for the same x', kinds('f(x + 0) = f(x)') === 'identity', kinds('f(x + 0) = f(x)'));
  check('a unit after a number is a unit', kinds('0.5 \\cdot 2 \\cdot 3^2\\,\\text{J} = 9\\,\\text{J}') === 'numeric:true', kinds('0.5 \\cdot 2 \\cdot 3^2\\,\\text{J} = 9\\,\\text{J}'));
  check('words are names', kinds('\\text{distance} = \\text{speed} \\times \\text{time}') === 'equation', kinds('\\text{distance} = \\text{speed} \\times \\text{time}'));
  check('a percent', kinds('\\frac{6}{25} = 24\\%') === 'numeric:true', kinds('\\frac{6}{25} = 24\\%'));
  check('thousands', kinds('1{,}000 \\times 3 = 3,000') === 'numeric:true', kinds('1{,}000 \\times 3 = 3,000'));
  check('powers, roots, e and a factorial', kinds('e^{0} + \\sqrt{16} + 3! + \\sqrt[3]{8} = 13') === 'numeric:true', kinds('e^{0} + \\sqrt{16} + 3! + \\sqrt[3]{8} = 13'));
  check('an inequality of numbers', kinds('3 < 5') === 'numeric:true' && kinds('7 \\le 5') === 'numeric:false', [kinds('3 < 5'), kinds('7 \\le 5')]);
  check('the lines of an aligned block, and a line that carries a chain on', judge('\\begin{aligned} 2x + 3 &= 11 \\\\ 2x &= 8 \\\\ x &= 4 \\end{aligned}').links.length === 3 && kinds('\\begin{aligned} 6 \\cdot 7 &= 40 + 2 \\\\ &= 42 \\end{aligned}') === 'numeric:true numeric:true', kinds('\\begin{aligned} 6 \\cdot 7 &= 40 + 2 \\\\ &= 42 \\end{aligned}'));
  check('what is set apart is its own statement', judge('a = 1 \\qquad b = 2').links.length === 2 && judge('2n = 6 \\;\\Rightarrow\\; n = 3').links.length === 2, judge('a = 1 \\qquad b = 2').links.length);
  check('a sum is declined, and says why', kinds('\\sum_{k=1}^{n} k = \\frac{n(n+1)}{2}') === 'declined: a sum, product, integral or limit', kinds('\\sum_{k=1}^{n} k = \\frac{n(n+1)}{2}'));
  check('so are a matrix and dots', /^declined: a matrix/.test(kinds('A = \\begin{bmatrix} 1 & 2 \\end{bmatrix}')) && kinds('1 + 2 + \\cdots + n') === 'declined: dots', [kinds('A = \\begin{bmatrix} 1 & 2 \\end{bmatrix}'), kinds('1 + 2 + \\cdots + n')]);
  check('a chance is one quantity, whatever its bracket holds', kinds('P(\\text{sum} \\ge 10) = \\frac{6}{36} = \\frac{1}{6}') === 'equation numeric:true' && kinds('E[X] = 3.5') === 'equation', kinds('P(\\text{sum} \\ge 10) = \\frac{6}{36} = \\frac{1}{6}'));
  check('a question asked states nothing', kinds('\\frac{1}{2} + \\frac{1}{3} = \\;?') === 'equation', kinds('\\frac{1}{2} + \\frac{1}{3} = \\;?'));
  check('a comma or a colon outside brackets sets statements apart', kinds('n = 3,\\ j = 2:\\quad \\frac{\\binom{3}{2}}{2^{3}} = \\frac{3}{8}') === 'equation equation numeric:true', kinds('n = 3,\\ j = 2:\\quad \\frac{\\binom{3}{2}}{2^{3}} = \\frac{3}{8}'));
  check('each value rounded by itself: false as written, true behind the digits', kinds('\\frac{0.29}{0.2} = 1.43') === 'numeric:behind' && kinds('\\frac{0.29}{0.20} = 1.63') === 'numeric:false', [kinds('\\frac{0.29}{0.2} = 1.43'), kinds('\\frac{0.29}{0.20} = 1.63')]);
  check('whole numbers are as written: nothing behind them', kinds('3 \\times 4 = 13') === 'numeric:false', kinds('3 \\times 4 = 13'));
  check('a fraction written with no braces', kinds('\\tfrac12(-1.5) + \\tfrac12(-1.5) = -1.5') === 'numeric:true', kinds('\\tfrac12(-1.5) + \\tfrac12(-1.5) = -1.5'));
  check('a vector is declined as one', kinds('p = (5,\\ 4)') === 'declined: a vector, a point or a list in a bracket', kinds('p = (5,\\ 4)'));
  check('a value near zero as the stage writes one', kinds('3 \\cdot 2e-06 = 6e-06') === 'numeric:true', kinds('3 \\cdot 2e-06 = 6e-06'));
  const steps = (...texs) => solvingSteps(texs.map(judge)).map((s) => s.sound);
  check('a solving step that keeps the root', JSON.stringify(steps('2x + 3 = 11', '2x = 8', 'x = 4')) === '[true,true]', steps('2x + 3 = 11', '2x = 8', 'x = 4'));
  check('and one that does not', JSON.stringify(steps('2x + 3 = 11', '2x = 14')) === '[false]', steps('2x + 3 = 11', '2x = 14'));
  check('a letter given one number and then another is a value shown, not a step', steps('t = 0', 't = 1', 't = 2').length === 0 && JSON.stringify(steps('2t = 4', 't = 2', 't = 3')) === '[true]', steps('2t = 4', 't = 2', 't = 3'));
  check('steps inside one aligned block', JSON.stringify(steps('\\begin{aligned} 3t - 6 &= 0 \\\\ t &= 2 \\end{aligned}')) === '[true]', steps('\\begin{aligned} 3t - 6 &= 0 \\\\ t &= 2 \\end{aligned}'));
  console.log(failed ? `\n${failed} FAILED` : '\nall ok');
  process.exit(failed ? 1 : 0);
}

function main(argv) {
  if (argv.includes('--self-test')) return selfTest();
  const files = argv.filter((a) => !a.startsWith('--'));
  if (!files.length) { console.error('usage: node steps.mjs BOARDS… [--list] [--declined]   (boards: ./tutor LESSON.dan --board > FILE)'); process.exit(2); }
  const n = { lessons: 0, withFormula: 0, formulas: 0, states: 0, read: 0, links: 0, numeric: 0, identity: 0, equation: 0, steps: 0, unsound: 0 };
  const verdicts = { true: 0, shown: 0, rounded: 0, behind: 0, unfinished: 0, false: 0, unread: 0 }, why = new Map(), found = [];
  for (const file of files) {
    let board;
    try { board = JSON.parse(fs.readFileSync(file, 'utf8')); } catch { continue; }
    n.lessons++;
    if (board.cards.length) n.withFormula++;
    for (const card of board.cards) {
      n.formulas++;
      const seen = new Set(), judged = [];
      for (const state of card.states) {
        if (seen.has(state.tex)) continue; // a line that comes back is the line it was
        seen.add(state.tex);
        n.states++;
        const j = judge(state.tex);
        judged.push(j);
        if (!j.read) why.set(j.declined, (why.get(j.declined) || 0) + 1);
        else n.read++;
      }
      judged.forEach((j, at) => {
        if (!j.read) return;
        // a line a later state of this formula carries on was not finished when it was read
        const carriedOn = (text) => judged.slice(at + 1).some((later) => later.texts.some((t) => t.startsWith(text + ' ')));
        for (const l of j.links) {
          n.links++;
          n[l.kind]++;
          if (l.kind !== 'numeric') continue;
          const verdict = (l.verdict === 'false' || l.verdict === 'behind') && carriedOn(l.text) ? 'unfinished' : l.verdict;
          verdicts[verdict]++;
          if (['false', 'rounded', 'behind', 'unfinished'].includes(verdict)) found.push(`${verdict}  ${file.split('/').pop()}  ${card.id}: ${l.text}`);
        }
      });
      for (const s of solvingSteps(judged)) { n.steps++; if (!s.sound) { n.unsound++; found.push(`step   ${file.split('/').pop()}  ${card.id}: ${s.from}   ->   ${s.to}`); } }
    }
  }
  const pct = (a, b) => (b ? `${Math.round((100 * a) / b)}%` : '-');
  console.log(`${n.lessons} lessons, ${n.withFormula} with a formula; ${n.formulas} formulas, ${n.states} different states`);
  console.log(`read on every side: ${n.read} of ${n.states} states (${pct(n.read, n.states)}); declined: ${n.states - n.read}`);
  if (argv.includes('--declined')) for (const [w, c] of [...why].sort((a, b) => b[1] - a[1])) console.log(`    ${String(c).padStart(4)}  ${w}`);
  console.log(`in the states read: ${n.links} relations between two sides`);
  console.log(`  both sides numbers: ${n.numeric}: true ${verdicts.true}, true to the digits shown ${verdicts.shown}, rounded wrongly ${verdicts.rounded}, true behind the digits ${verdicts.behind}, still being written ${verdicts.unfinished}, false ${verdicts.false}, not worked out ${verdicts.unread}`);
  console.log(`  the same letters on both sides and equal at three random points (an identity): ${n.identity}`);
  console.log(`  an equation (a definition or a condition: not to be judged alone): ${n.equation}`);
  console.log(`solving steps (two equations in one letter that follow each other): ${n.steps}, of which the root is not kept in ${n.unsound}`);
  if (argv.includes('--list')) for (const f of found) console.log('  ' + f);
}

if (process.argv[1] === fileURLToPath(import.meta.url)) main(process.argv.slice(2));
