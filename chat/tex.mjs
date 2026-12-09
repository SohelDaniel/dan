// A formula as the page draws it: SVG from the stage's own typesetter (MathJax, set up as tools/tex/tex2paths.mjs
// sets it up for the engine), so a row on the board is the formula the stage wrote, glyph for glyph.
//
// Colours are the engine's to say (a part written in a thing's colour, markup/board.cpp): MathJax writes the name
// it was given, and here the name becomes the colour the engine gave it, or the formula's own ink when the name
// was only there to be pointed at.
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { HOME } from './paths.mjs';

let typesetter = null; // MathJax is 300 ms to load: only when a board is first shown
function ready() {
  typesetter ||= (async () => {
    const from = (f) => import(pathToFileURL(path.join(HOME, 'tools', 'tex', 'node_modules', 'mathjax-full', 'js', f)).href);
    const [{ mathjax }, { TeX }, { SVG }, { liteAdaptor }, { RegisterHTMLHandler }, { AllPackages }] = await Promise.all(
      ['mathjax.js', 'input/tex.js', 'output/svg.js', 'adaptors/liteAdaptor.js', 'handlers/html.js', 'input/tex/AllPackages.js'].map(from));
    const adaptor = liteAdaptor();
    RegisterHTMLHandler(adaptor);
    // (not `html`: a row goes into the page as it is, and \href or \style in a formula is not for a page to act on)
    const tex = new TeX({ packages: AllPackages.filter((p) => !['bussproofs', 'noerrors', 'noundefined', 'html'].includes(p)),
      formatError: (_jax, err) => { throw err; } });
    const doc = mathjax.document('', { InputJax: tex, OutputJax: new SVG({ fontCache: 'none' }) });
    return (src) => adaptor.innerHTML(doc.convert(src, { display: true }));
  })();
  return typesetter;
}

const drawn = new Map();
// The SVG of `tex`, its named colours as the engine gave them ({ name: '#rrggbb' }); '' when it cannot be typeset
// (the stage showed nothing either) or MathJax is not there.
export async function svg(tex, colours = {}) {
  const key = tex + '\n' + JSON.stringify(colours);
  if (drawn.has(key)) return drawn.get(key);
  let out = '';
  try {
    out = (await ready())(tex).replace(/\b(fill|stroke)="([^"]*)"/g, (all, attr, name) =>
      (name === 'currentColor' || name === 'none' ? all : `${attr}="${/^#[0-9a-f]{6}$/i.test(colours[name] || '') ? colours[name] : 'currentColor'}"`));
  } catch {}
  if (drawn.size > 2000) drawn.clear();
  drawn.set(key, out);
  return out;
}
