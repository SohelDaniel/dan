// The look: one theme for the page and the stage. A look is a file in themes/ (a ground, an ink, an accent, the
// ten colours a script may name; a [day] and a [night] version) and the engine is its only reader: the page's
// colours are worked out here from what the engine says the theme is (`tutor --theme SPEC --print-theme`).
// Which version is worn is the learner's to say too (Settings: light, dark, or as the Mac is, whose appearance
// the page reports). The learner picks a look by name; nobody picks colours.
// "My desktop" is one more look, offered when the desktop has a theme of its own (a `~/.config/desktop-rice`
// folder: the name of the theme in `current`, its palette in `themes/<name>.theme` as KEY="#rrggbb" lines, the
// font in `rice.conf`): the page wears the desktop's colours and font, and the stage its ground, ink and accent
// with Slate's colours for kinds of thing, which are known to stay apart.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const RICE = path.join(os.homedir(), '.config', 'desktop-rice');
export const LOOKS = [{ id: 'folio', name: 'Folio' }, { id: 'instrument', name: 'Instrument' }, { id: 'slate', name: 'Slate' }];
export const FIRST = 'folio'; // what a new install wears
// Which of a look's two versions is worn: the one picked in Settings whatever the Mac is in, or the Mac's (day
// while it is in its light appearance, night in its dark one). A new install wears the light one (the user,
// 2026-12-06: "make the default theme when someone downloads it be a folio light").
export const MODES = ['mac', 'day', 'night'];
export const FIRST_MODE = 'day';
export const modeOf = (m) => (MODES.includes(m) ? m : FIRST_MODE);
export const schemeOf = (mode, mac) => (modeOf(mode) === 'mac' ? (mac === 'day' ? 'day' : 'night') : modeOf(mode));

// KEY="value" lines, as a shell would read them (comments and anything else are skipped)
export function shellVars(text) {
  const out = {};
  for (const line of String(text).split('\n')) {
    const m = /^\s*([A-Z_][A-Z0-9_]*)=(?:"([^"]*)"|'([^']*)'|(\S*))/.exec(line);
    if (m) out[m[1]] = m[2] ?? m[3] ?? m[4] ?? '';
  }
  return out;
}

const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
const mix = (a, b, t) => '#' + rgb(a).map((v, i) => Math.round(v + (rgb(b)[i] - v) * t).toString(16).padStart(2, '0')).join('');
// WCAG's relative luminance: under 0.4 a ground is a dark board, over it paper (the engine draws the same line)
export function luminance(hex) {
  const [r, g, b] = rgb(hex).map((v) => (v / 255 <= 0.04045 ? v / 255 / 12.92 : ((v / 255 + 0.055) / 1.055) ** 2.4));
  return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

// The desktop's theme as the page wears it, or null when the desktop has none.
export function desktopTheme(root = RICE) {
  try {
    const name = fs.readFileSync(path.join(root, 'current'), 'utf8').trim();
    if (!/^[\w-]+$/.test(name)) return null;
    const v = shellVars(fs.readFileSync(path.join(root, 'themes', name + '.theme'), 'utf8'));
    const hex = (k, dflt) => (/^#[0-9a-f]{6}$/i.test(v[k] || '') ? v[k] : dflt);
    if (!hex('BG') || !hex('FG') || !hex('ACCENT')) return null;
    let font = '';
    try { font = shellVars(fs.readFileSync(path.join(root, 'rice.conf'), 'utf8')).FONT || ''; } catch {}
    return { name, bg: hex('BG'), dark: hex('BG_DARK', hex('BG')), raised: hex('BG_RAISED', hex('BG')), select: hex('SELECTION', hex('BG_RAISED', hex('BG'))),
      fg: hex('FG'), soft: hex('FG_SOFT', hex('FG')), muted: hex('COMMENT', hex('FG_SOFT', hex('FG'))), line: hex('LINE', hex('BG_RAISED', hex('BG'))),
      accent: hex('ACCENT'), error: hex('SYN_ERROR', hex('ANSI_1', '#ff6b6b')), ok: hex('SYN_OK', hex('ANSI_2', '#7fd1a0')),
      font: font.replace(/[^\w .-]/g, '') };
  } catch { return null; }
}

// The looks on offer, and the one a name means (a name not on offer means the first).
export const looks = (root = RICE) => [...LOOKS, ...(desktopTheme(root) ? [{ id: 'desktop', name: 'My desktop' }] : [])];
export const lookOf = (id, root = RICE) => (looks(root).some((l) => l.id === id) ? id : FIRST);

// The desktop's theme as a file the engine reads: one version of Slate (the dark or the light one, as the
// desktop's ground is), with the desktop's ground, ink and accent written after it, where a later line wins.
export function desktopStageTheme(d, slateText) {
  const night = luminance(d.bg) < 0.4, want = night ? 'night' : 'day';
  let section = '';
  const lines = [];
  for (const l of slateText.split('\n')) {
    const head = /^\s*\[(day|night)\]/.exec(l);
    if (head) section = head[1];
    else if (section === want && l.trim() && !l.trim().startsWith('#')) lines.push(l);
  }
  return ['# written by the tutor from the desktop\'s theme: its ground, ink and accent, Slate\'s colours for kinds of thing',
    ...lines, `ground ${d.bg}`, `ink ${d.fg}`, `soft ${d.muted}`, `grid ${d.line}`, `band ${d.dark}`, `well ${d.dark}`,
    `accent ${d.accent}`, `ui ${d.accent}`].join('\n') + '\n';
}

// What the stage is told (`--theme SPEC`, `#!theme SPEC`): a look's name and its version, or for the desktop's
// look a file written for it in `cache`.
export function stageSpec(look, scheme, { root = RICE, cache = path.join(ROOT, '.tutor_cache') } = {}) {
  const d = look === 'desktop' ? desktopTheme(root) : null;
  if (!d) return `${look === 'desktop' ? FIRST : look}:${scheme === 'day' ? 'day' : 'night'}`;
  const file = path.join(cache, 'desktop.theme');
  fs.mkdirSync(cache, { recursive: true });
  fs.writeFileSync(file, desktopStageTheme(d, fs.readFileSync(path.join(ROOT, 'themes', 'slate.theme'), 'utf8')));
  return file;
}

// The page's colours from a theme as the engine reads it. The accent is the one colour for the thing to do next
// and the place you are; the sidebar is a shade off the ground, a hovered row and a dialog a shade the other way.
export function pageColours(t) {
  const night = luminance(t.ground) < 0.4;
  return { bg: t.ground, dark: night ? mix(t.ground, '#000000', 0.22) : mix(t.ground, t.ink, 0.045), raised: mix(t.ground, t.ink, night ? 0.07 : 0.085),
    select: mix(t.ground, t.ui, 0.28), fg: t.ink, soft: mix(t.ink, t.soft, 0.5), muted: t.soft, line: t.grid, accent: t.ui, error: t.bad, ok: t.good };
}

// What the engine makes of a theme. Asked once for each spec: a look's file does not change while the tutor runs
// (the desktop's can, so its answer is not kept).
const asked = new Map();
export function engineTheme(tutor, spec) {
  if (asked.has(spec)) return asked.get(spec);
  let t = null;
  try { t = JSON.parse(execFileSync(tutor, ['--theme', spec, '--print-theme'], { cwd: ROOT, encoding: 'utf8', timeout: 5000, stdio: ['ignore', 'pipe', 'ignore'] })); } catch {}
  if (t && !path.isAbsolute(spec)) asked.set(spec, t);
  return t;
}

// The page's theme for a look and a version: its colours, its font, which looks there are to pick from, and what
// is picked (mode: the version as Settings has it; scheme: the one that makes it).
export function pageTheme({ look, scheme, mode, tutor, root = RICE }) {
  const id = lookOf(look, root), picked = { look: id, looks: looks(root), mode: modeOf(mode), scheme };
  if (id === 'desktop') return { ...picked, ...desktopTheme(root) };
  const t = engineTheme(tutor, stageSpec(id, scheme));
  return { ...picked, name: id, font: '', ...(t ? pageColours(t) : {}) };
}
