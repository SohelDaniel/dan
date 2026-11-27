// The interface's colours. When the desktop has a theme of its own (a `~/.config/desktop-rice` folder: the name of
// the theme in `current`, its palette in `themes/<name>.theme` as KEY="#rrggbb" lines, the font in `rice.conf`),
// the app wears it, and changes with it. Otherwise it wears the stage's own colours.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const STAGE = { name: 'stage', bg: '#12141a', dark: '#0d0f14', raised: '#1b1e27', select: '#2a3350', fg: '#e8e9ee', soft: '#b4b8c4',
  muted: '#7d8394', line: '#2a2e3a', accent: '#6f9bff', error: '#ff6b6b', ok: '#7fd1a0', font: '' };

// KEY="value" lines, as a shell would read them (comments and anything else are skipped)
export function shellVars(text) {
  const out = {};
  for (const line of String(text).split('\n')) {
    const m = /^\s*([A-Z_][A-Z0-9_]*)=(?:"([^"]*)"|'([^']*)'|(\S*))/.exec(line);
    if (m) out[m[1]] = m[2] ?? m[3] ?? m[4] ?? '';
  }
  return out;
}

export function readTheme(root = path.join(os.homedir(), '.config', 'desktop-rice')) {
  try {
    const name = fs.readFileSync(path.join(root, 'current'), 'utf8').trim();
    if (!/^[\w-]+$/.test(name)) return STAGE;
    const v = shellVars(fs.readFileSync(path.join(root, 'themes', name + '.theme'), 'utf8'));
    const hex = (k, dflt) => (/^#[0-9a-f]{6}$/i.test(v[k] || '') ? v[k] : dflt);
    if (!hex('BG') || !hex('FG') || !hex('ACCENT')) return STAGE;
    let font = '';
    try { font = shellVars(fs.readFileSync(path.join(root, 'rice.conf'), 'utf8')).FONT || ''; } catch {}
    return { name, bg: hex('BG'), dark: hex('BG_DARK', hex('BG')), raised: hex('BG_RAISED', hex('BG')), select: hex('SELECTION', hex('BG_RAISED', hex('BG'))),
      fg: hex('FG'), soft: hex('FG_SOFT', hex('FG')), muted: hex('COMMENT', hex('FG_SOFT', hex('FG'))), line: hex('LINE', hex('BG_RAISED', hex('BG'))),
      accent: hex('ACCENT'), error: hex('SYN_ERROR', hex('ANSI_1', STAGE.error)), ok: hex('SYN_OK', hex('ANSI_2', STAGE.ok)),
      font: font.replace(/[^\w .-]/g, '') };
  } catch { return STAGE; }
}
