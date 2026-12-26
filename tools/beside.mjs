// A change that is still being proven, for the eye: the same script drawn by the engine as released and with the
// change switched on, the two side by side. The checker's numbers say how often things overlap; whether the new
// picture is the better one is somebody's to look at.
//
//   node tools/beside.mjs FILE.dan --feature NAME [--at 12,40,end] [--out DIR] [--tutor BIN] [--theme folio:day] [--video]
//     --at       the moments to draw, in seconds of the script's own time (and "end"); default: end
//     --out      where the pictures go (default: a folder beside the script, FILE.beside)
//     --video    also the whole script as one silent recording, the two stages side by side (slow: it plays twice)
//
// It opens hidden windows, so the display has to be awake. Needs ImageMagick (magick); --video needs ffmpeg.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const argv = process.argv.slice(2);
const value = (name, otherwise) => { const i = argv.indexOf(name); return i >= 0 ? argv[i + 1] : otherwise; };
const features = argv.flatMap((a, i) => (a === '--feature' ? [argv[i + 1]] : []));
const withValue = ['--feature', '--at', '--out', '--tutor', '--theme'];
const file = argv.find((a, i) => !a.startsWith('--') && !withValue.includes(argv[i - 1]));
if (!file || !features.length) {
  console.error('usage: node tools/beside.mjs FILE.dan --feature NAME [--at 12,40,end] [--out DIR] [--tutor BIN] [--theme LOOK] [--video]');
  process.exit(2);
}
const tutor = path.resolve(value('--tutor', path.join(ROOT, 'tutor')));
const script = path.resolve(file);
const out = path.resolve(value('--out', script.replace(/\.[^.]+$/, '') + '.beside'));
const at = value('--at', 'end');
const look = value('--theme') ? ['--theme', value('--theme')] : [];
const on = features.flatMap((f) => ['--feature', f]);
fs.mkdirSync(out, { recursive: true });

// the engine, in the folder it finds its own files from
function engine(args) {
  const r = spawnSync(tutor, [script, ...args, ...look], { cwd: path.dirname(tutor), encoding: 'utf8' });
  if (r.status !== 0) { console.error((r.stderr || '').split('\n').filter((l) => !/^(WARNING|INFO|lint)/.test(l)).slice(-4).join('\n')); process.exit(1); }
}
function tool(name, args) {
  const r = spawnSync(name, args, { encoding: 'utf8' });
  if (r.error) { console.error(`${name} is not installed`); process.exit(1); }
  if (r.status !== 0) { console.error((r.stderr || '').trim().split('\n').slice(-3).join('\n')); process.exit(1); }
}

engine(['--snapshot', path.join(out, 'released'), '--at', at]);
engine(['--snapshot', path.join(out, 'changed'), '--at', at, ...on]);
// a strip over each picture that says which it is, where a font for it is at hand (ImageMagick brings none):
// without one the released picture is the left one
const font = ['/System/Library/Fonts/Supplemental/Arial.ttf', '/Library/Fonts/Arial.ttf', 'C:\\Windows\\Fonts\\arial.ttf',
  '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'].find((f) => fs.existsSync(f));
const named = (file, words) => (font
  ? ['(', file, '-gravity', 'North', '-background', '#222', '-fill', '#eee', '-font', font, '-pointsize', '26', '-splice', '0x40', '-annotate', '+0+6', words, ')']
  : [file]);
for (const moment of at.split(',')) {
  const [a, b] = ['released', 'changed'].map((w) => path.join(out, `${w}_${moment}.png`));
  if (!fs.existsSync(a) || !fs.existsSync(b)) { console.error(`no picture at ${moment} (is the display asleep?)`); process.exit(1); }
  const pair = path.join(out, `beside_${moment}.png`);
  tool('magick', [...named(a, 'as released'), ...named(b, `with ${features.join(', ')}`), '+append', pair]);
  console.log(pair);
}
if (argv.includes('--video')) {
  const [a, b] = ['released', 'changed'].map((w) => path.join(out, `${w}.mp4`));
  engine(['--record', a, '--mute']);
  engine(['--record', b, '--mute', ...on]);
  const pair = path.join(out, 'beside.mp4');
  tool('ffmpeg', ['-y', '-loglevel', 'error', '-i', a, '-i', b, '-filter_complex', '[0:v][1:v]hstack=inputs=2', '-an', pair]);
  console.log(pair);
}
