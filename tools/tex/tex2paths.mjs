// TeX -> glyph outlines for the tutor engine.
//
// A long-lived helper: one JSON request per stdin line, one JSON reply per stdout line.
//   in:  {"tex": "\\frac{a}{b}", "display": true}
//   out: {"ok": true, "w": 1234, "h": 900, "base": 650,
//         "glyphs": [{"k": "1D44E", "s": 0, "x": 12.5, "y": 650, "c": "red"}, ...],
//         "shapes": [{"id": "9f..", "pts": [[x,y,x,y,...], ...]}]}
//      or {"ok": false, "error": "Undefined control sequence \\fracc"}
// A character MathJax's fonts have no outline for (a Hebrew letter in \text{}) cannot be given as a shape: the reply
// names such characters in "dropped", and the formula is laid out without them.
// Units are MathJax's: 1000 per em, y down, origin at the top-left of the formula box.
// A glyph is shape `s` translated by (x, y); shapes are deduplicated so the engine can
// rasterize each distinct outline once. `k` is the character code (MathJax's data-c), or
// "rect" for rules (fraction bars, radicals), and lets the engine match glyphs across formulas.
//
// Asked with "terms": true, the reply also says which term each glyph belongs to, read off the typesetter's own
// tree: "terms": ["mn(32) mi(1D465)", ...] (a term's shape, the same text for the same term wherever it stands)
// and "t": <index into terms> on each glyph of a term. A term is a run of a formula's line between its relations,
// its plus and minus signs, its commas and its wide spaces, brackets kept whole; the lines of an aligned block
// are read cell by cell. The signs themselves belong to no term.
import { mathjax } from 'mathjax-full/js/mathjax.js';
import { TeX } from 'mathjax-full/js/input/tex.js';
import { SVG } from 'mathjax-full/js/output/svg.js';
import { liteAdaptor } from 'mathjax-full/js/adaptors/liteAdaptor.js';
import { RegisterHTMLHandler } from 'mathjax-full/js/handlers/html.js';
import { AllPackages } from 'mathjax-full/js/input/tex/AllPackages.js';
import { createHash } from 'node:crypto';
import readline from 'node:readline';

const adaptor = liteAdaptor();
RegisterHTMLHandler(adaptor);
const tex = new TeX({
  packages: AllPackages.filter((p) => !['bussproofs', 'noerrors', 'noundefined'].includes(p)),
  formatError: (_jax, err) => { throw err; },
});
const doc = mathjax.document('', { InputJax: tex, OutputJax: new SVG({ fontCache: 'none' }) });

// ---------------------------------------------------------------- affine [a b c d e f]
const mul = (m, n) => [
  m[0] * n[0] + m[2] * n[1], m[1] * n[0] + m[3] * n[1],
  m[0] * n[2] + m[2] * n[3], m[1] * n[2] + m[3] * n[3],
  m[0] * n[4] + m[2] * n[5] + m[4], m[1] * n[4] + m[3] * n[5] + m[5],
];
const ID = [1, 0, 0, 1, 0, 0];
function parseTransform(s) {
  let m = ID;
  if (!s) return m;
  for (const [, fn, args] of s.matchAll(/(\w+)\(([^)]*)\)/g)) {
    const v = args.split(/[\s,]+/).filter(Boolean).map(Number);
    if (fn === 'translate') m = mul(m, [1, 0, 0, 1, v[0] || 0, v[1] || 0]);
    else if (fn === 'scale') m = mul(m, [v[0], 0, 0, v.length > 1 ? v[1] : v[0], 0, 0]);
    else if (fn === 'matrix') m = mul(m, v);
    else if (fn === 'rotate') {
      const r = (v[0] * Math.PI) / 180, c = Math.cos(r), s2 = Math.sin(r);
      m = mul(m, [c, s2, -s2, c, 0, 0]);
    }
  }
  return m;
}

// ---------------------------------------------------------------- path data -> polylines
function flatten(d) {
  const toks = d.match(/[a-zA-Z]|-?(?:\d+\.?\d*|\.\d+)(?:e-?\d+)?/g) || [];
  const out = [];
  let cur = null, x = 0, y = 0, sx = 0, sy = 0, cmd = '', i = 0, lcx = 0, lcy = 0, lastCtl = '';
  const num = () => Number(toks[i++]);
  const push = (px, py) => cur.push(px, py);
  const curve = (pts, n) => { // de Casteljau sampling of a bezier with control points pts
    for (let s = 1; s <= n; s++) {
      const t = s / n;
      let p = pts.map((q) => q.slice());
      while (p.length > 1) p = p.slice(1).map((q, k) => [p[k][0] + (q[0] - p[k][0]) * t, p[k][1] + (q[1] - p[k][1]) * t]);
      push(p[0][0], p[0][1]);
    }
  };
  const segs = (pts) => Math.max(2, Math.min(16, Math.ceil(Math.hypot(pts.at(-1)[0] - pts[0][0], pts.at(-1)[1] - pts[0][1]) / 40)));
  while (i < toks.length) {
    if (/[a-zA-Z]/.test(toks[i])) cmd = toks[i++];
    const rel = cmd === cmd.toLowerCase(), C = cmd.toUpperCase();
    const ox = rel ? x : 0, oy = rel ? y : 0;
    if (C === 'Z') { if (cur && cur.length > 4) out.push(cur); cur = null; x = sx; y = sy; lastCtl = ''; continue; }
    if (C === 'M') {
      if (cur && cur.length > 4) out.push(cur);
      x = ox + num(); y = oy + num(); sx = x; sy = y; cur = [x, y];
      cmd = rel ? 'l' : 'L'; lastCtl = ''; continue;
    }
    if (!cur) cur = [x, y];
    if (C === 'L') { x = ox + num(); y = oy + num(); push(x, y); lastCtl = ''; }
    else if (C === 'H') { x = ox + num(); push(x, y); lastCtl = ''; }
    else if (C === 'V') { y = oy + num(); push(x, y); lastCtl = ''; }
    else if (C === 'Q' || C === 'T') {
      let cx, cy;
      if (C === 'Q') { cx = ox + num(); cy = oy + num(); }
      else if (lastCtl === 'Q') { cx = 2 * x - lcx; cy = 2 * y - lcy; }
      else { cx = x; cy = y; }
      const ex = ox + num(), ey = oy + num();
      const pts = [[x, y], [cx, cy], [ex, ey]];
      curve(pts, segs(pts));
      lcx = cx; lcy = cy; x = ex; y = ey; lastCtl = 'Q';
    } else if (C === 'C' || C === 'S') {
      let c1x, c1y;
      if (C === 'C') { c1x = ox + num(); c1y = oy + num(); }
      else if (lastCtl === 'C') { c1x = 2 * x - lcx; c1y = 2 * y - lcy; }
      else { c1x = x; c1y = y; }
      const c2x = ox + num(), c2y = oy + num(), ex = ox + num(), ey = oy + num();
      const pts = [[x, y], [c1x, c1y], [c2x, c2y], [ex, ey]];
      curve(pts, segs(pts));
      lcx = c2x; lcy = c2y; x = ex; y = ey; lastCtl = 'C';
    } else if (C === 'A') { // rare in MathJax: approximate arcs by their chord
      i += 5; x = ox + num(); y = oy + num(); push(x, y); lastCtl = '';
    } else i++; // unknown token: skip
  }
  if (cur && cur.length > 4) out.push(cur);
  return out;
}

// ---------------------------------------------------------------- the terms of a formula, from the typesetter's tree
const element = (n) => adaptor.kind(n) !== '#text' && adaptor.kind(n) !== '#comment';
const mml = (n) => adaptor.getAttribute(n, 'data-mml-node') || '';
// the typesetter's nodes directly under one (groups that are only there for a transform are looked through)
const members = (n) => adaptor.childNodes(n).filter(element).flatMap((c) => (mml(c) ? [c] : adaptor.kind(c) === 'g' ? members(c) : []));
const codes = (n) => (adaptor.kind(n) === 'path' ? [adaptor.getAttribute(n, 'data-c') || 'path']
  : adaptor.kind(n) === 'rect' || adaptor.kind(n) === 'line' ? ['rect'] : adaptor.childNodes(n).filter(element).flatMap(codes));
const SEEN_THROUGH = new Set(['mstyle', 'TeXAtom', 'mpadded']); // a colour or a spacing round a thing is not its shape
const shapeOf = (n) => {
  const inner = () => adaptor.childNodes(n).filter(element).map(shapeOf).filter(Boolean).join(' ');
  if (adaptor.kind(n) === 'path') return adaptor.getAttribute(n, 'data-c') || 'path';
  if (adaptor.kind(n) === 'rect' || adaptor.kind(n) === 'line') return 'rect';
  return !mml(n) || SEEN_THROUGH.has(mml(n)) ? inner() : `${mml(n)}(${inner()})`;
};
const RELATION = new Set(['3D', '3C', '3E', '2264', '2265', '2248', '2260', '2261', '223C', '221D', '2192', '2190', '21D2', '21D4', '21A6', '2208']);
const SIGN = new Set(['2B', '2212', 'B1', '2213']);
const BETWEEN = new Set(['2C', '3B']);
const OPENS = new Set(['28', '5B', '7B', '27E8', '2308', '230A']), CLOSES = new Set(['29', '5D', '7D', '27E9', '2309', '230B']);

// the lines of a formula as the typesetter laid them: its one line, or the cells of an aligned block in order
function linesOf(n) {
  let line = members(n);
  while (line.length === 1 && (SEEN_THROUGH.has(mml(line[0])) || mml(line[0]) === 'mrow' || mml(line[0]) === 'math')) line = members(line[0]);
  if (line.length === 1 && mml(line[0]) === 'mtable') return members(line[0]).flatMap((row) => members(row).flatMap(linesOf));
  return [line];
}
// the terms of one line: runs of nodes between the signs that part them, with whatever stands in brackets kept whole
function termsOf(line) {
  const terms = [];
  let run = [], depth = 0;
  const close = () => { if (run.length) terms.push(run); run = []; };
  for (const n of line) {
    const kind = mml(n), c = codes(n), one = kind === 'mo' && c.length === 1 ? c[0] : '';
    const space = kind === 'mspace' || (SEEN_THROUGH.has(kind) && members(n).length === 1 && mml(members(n)[0]) === 'mspace');
    if (depth === 0 && (space || RELATION.has(one) || SIGN.has(one) || BETWEEN.has(one))) { close(); continue; }
    run.push(n);
    // a closing bracket may carry a power or an index: msup(mo(29) mn(32))
    const scripted = /^msu[bp]|^msubsup/.test(kind) && members(n).length && mml(members(n)[0]) === 'mo' && CLOSES.has(c[0]);
    if (OPENS.has(one)) depth++;
    else if (CLOSES.has(one) || scripted) depth = Math.max(0, depth - 1);
  }
  close();
  return terms;
}

// ---------------------------------------------------------------- walk the SVG tree
function convert(src, display, wantTerms) {
  const node = doc.convert(src, { display });
  doc.clear(); // don't accumulate math items between requests
  const svg = adaptor.firstChild(node);
  const vb = (adaptor.getAttribute(svg, 'viewBox') || '0 0 0 0').split(/\s+/).map(Number);
  const [minX, minY, w, h] = vb;
  const glyphs = [], shapes = [], shapeIx = new Map(), dropped = [];
  const r1 = (v) => Math.round(v * 10) / 10;
  const terms = [], termOf = new Map(); // a term's shape; the term each of its top nodes belongs to
  if (wantTerms)
    for (const line of linesOf(svg))
      for (const run of termsOf(line)) {
        if (!run.some((n) => codes(n).length)) continue; // nothing drawn (the empty item an alignment begins a cell with)
        for (const n of run) termOf.set(n, terms.length);
        terms.push(run.map(shapeOf).filter(Boolean).join(' '));
      }

  const addShape = (key, contours) => {
    if (shapeIx.has(key)) return shapeIx.get(key);
    const id = createHash('sha1').update(key).digest('hex').slice(0, 16);
    shapes.push({ id, pts: contours.map((c) => c.map(r1)) });
    shapeIx.set(key, shapes.length - 1);
    return shapes.length - 1;
  };
  // contours under linear part L (no translation), so equal glyphs at equal sizes share a shape
  const emit = (k, keySrc, contours, m, color, term) => {
    const L = [m[0], m[1], m[2], m[3]];
    const lk = L.map((v) => v.toFixed(4)).join(',');
    const tc = contours.map((c) => {
      const o = new Array(c.length);
      for (let j = 0; j < c.length; j += 2) {
        o[j] = L[0] * c[j] + L[2] * c[j + 1];
        o[j + 1] = L[1] * c[j] + L[3] * c[j + 1];
      }
      return o;
    });
    const s = addShape(keySrc + '|' + lk, tc);
    glyphs.push({ k, s, x: r1(m[4] - minX), y: r1(m[5] - minY), c: color, ...(term >= 0 ? { t: term } : {}) });
  };

  const walk = (n, m, color, term) => {
    if (adaptor.kind(n) === '#text' || adaptor.kind(n) === '#comment') return;
    const kind = adaptor.kind(n);
    if (termOf.has(n)) term = termOf.get(n);
    const fill = adaptor.getAttribute(n, 'fill');
    if (fill && fill !== 'currentColor' && fill !== 'none') color = fill;
    let mm = mul(m, parseTransform(adaptor.getAttribute(n, 'transform')));
    if (kind === 'svg' && n !== svg) { // nested svg (mpadded and friends): x/y offset
      mm = mul(mm, [1, 0, 0, 1, Number(adaptor.getAttribute(n, 'x') || 0), Number(adaptor.getAttribute(n, 'y') || 0)]);
    }
    if (kind === 'text') { // a character with no outline: MathJax leaves it to a browser's own fonts, and there is none here
      dropped.push(adaptor.textContent(n));
      return;
    }
    if (kind === 'path') {
      const d = adaptor.getAttribute(n, 'd') || '';
      if (d) emit(adaptor.getAttribute(n, 'data-c') || 'path', d, flatten(d), mm, color, term);
      return;
    }
    if (kind === 'rect') {
      const rx = Number(adaptor.getAttribute(n, 'x') || 0), ry = Number(adaptor.getAttribute(n, 'y') || 0);
      const rw = Number(adaptor.getAttribute(n, 'width') || 0), rh = Number(adaptor.getAttribute(n, 'height') || 0);
      if (rw > 0 && rh > 0) emit('rect', `rect${rw}x${rh}`, [[0, 0, rw, 0, rw, rh, 0, rh]], mul(mm, [1, 0, 0, 1, rx, ry]), color, term);
      return;
    }
    if (kind === 'line') { // rules drawn as strokes (\cancel, borders): a thin quad
      const x1 = +adaptor.getAttribute(n, 'x1') || 0, y1 = +adaptor.getAttribute(n, 'y1') || 0;
      const x2 = +adaptor.getAttribute(n, 'x2') || 0, y2 = +adaptor.getAttribute(n, 'y2') || 0;
      const sw = Number(adaptor.getAttribute(n, 'stroke-width') || 40) / 2;
      const len = Math.hypot(x2 - x1, y2 - y1) || 1, nx = (-(y2 - y1) / len) * sw, ny = ((x2 - x1) / len) * sw;
      emit('rect', `line${x1},${y1},${x2},${y2},${sw}`,
        [[x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny]], mm, color, term);
      return;
    }
    for (const c of adaptor.childNodes(n)) walk(c, mm, color, term);
  };
  walk(svg, ID, null, -1);
  return { ok: true, w: r1(w), h: r1(h), base: r1(-minY), glyphs, shapes, ...(dropped.length ? { dropped: dropped.join('') } : {}),
    ...(wantTerms ? { terms } : {}) };
}

process.stdout.on('error', () => process.exit(0)); // the engine went away: just stop
const rl = readline.createInterface({ input: process.stdin });
rl.on('line', (line) => {
  let reply;
  try {
    const req = JSON.parse(line);
    reply = convert(String(req.tex ?? ''), req.display !== false, req.terms === true);
  } catch (e) {
    reply = { ok: false, error: String(e?.message || e).split('\n')[0] };
  }
  process.stdout.write(JSON.stringify(reply) + '\n');
});
