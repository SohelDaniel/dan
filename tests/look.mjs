// The look (chat/theme.mjs, themes/, the engine's reader): the looks on offer, what the stage is told, the page's
// colours from the same theme, the desktop's look, and the built-in Slate against its file.
//   node tests/look.mjs        (make test runs it; the colours' distances are tools/palette/check.py's to hold)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';
import * as look from '../chat/theme.mjs';
import { choices } from '../chat/settings.mjs';

const here = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const tutor = path.join(here, 'tutor');
const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'look-test-'));
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const engine = (...args) => JSON.parse(execFileSync(tutor, [...args, '--print-theme'], { cwd: here, encoding: 'utf8' }));
const contrast = (a, b) => { const [x, y] = [look.luminance(a), look.luminance(b)].sort((p, q) => q - p); return (x + 0.05) / (y + 0.05); };

// the desktop's own theme
check('shell-style lines are read, comments skipped', JSON.stringify(look.shellVars('BG="#05182e"  # page\n# ACCENT="#000000"\nFONT=\'Mono\'\n')) === '{"BG":"#05182e","FONT":"Mono"}');
const rice = path.join(scratch, 'rice'), none = path.join(scratch, 'nothing');
fs.mkdirSync(path.join(rice, 'themes'), { recursive: true });
fs.writeFileSync(path.join(rice, 'current'), 'night\n');
fs.writeFileSync(path.join(rice, 'themes', 'night.theme'), 'BG="#05182e"\nFG="#f6dcac"\nACCENT="#faa968"\nLINE="#2a6b78"\n');
fs.writeFileSync(path.join(rice, 'rice.conf'), 'FONT="JetBrainsMono Nerd Font"\n');
const d = look.desktopTheme(rice);
check('the desktop\'s theme is read when there is one', d?.name === 'night' && d.accent === '#faa968' && d.font === 'JetBrainsMono Nerd Font' && d.raised === '#05182e', d);
check('and there is none when the desktop has none', look.desktopTheme(none) === null);

// the looks on offer
check('three looks of the tutor\'s own, Folio first', look.looks(none).map((l) => l.id).join() === 'folio,instrument,slate' && look.FIRST === 'folio', look.looks(none));
check('and the desktop\'s, where the desktop has a theme', look.looks(rice).map((l) => l.id).join() === 'folio,instrument,slate,desktop');
check('a look that is not on offer means the first', look.lookOf('nonsense', none) === 'folio' && look.lookOf(undefined, none) === 'folio' && look.lookOf('desktop', none) === 'folio' && look.lookOf('desktop', rice) === 'desktop' && look.lookOf('slate', none) === 'slate');
check('the stage is told a look by its name and its version', look.stageSpec('folio', 'night') === 'folio:night' && look.stageSpec('instrument', 'day') === 'instrument:day' && look.stageSpec('slate') === 'slate:night');

// every look, in both versions, as the engine reads it and as the page wears it
for (const { id } of look.LOOKS) for (const scheme of ['day', 'night']) {
  const t = engine('--theme', look.stageSpec(id, scheme)), p = look.pageColours(t), dark = look.luminance(t.ground) < 0.4;
  check(`${id} by ${scheme}: a ${scheme === 'night' ? 'dark' : 'light'} ground, ten colours by name, ten to give out`,
    dark === (scheme === 'night') && Object.keys(t.named).length === 10 && t.hues.length === 10 && new Set(t.hues).size === 10, t);
  check(`${id} by ${scheme}: the page stands on the stage's ground, in its ink, with its accent`, p.bg === t.ground && p.fg === t.ink && p.accent === t.ui && p.line === t.grid, p);
  check(`${id} by ${scheme}: writing reads on the page (ink 7:1, quiet ink and the accent 4.5:1)`,
    contrast(p.fg, p.bg) >= 7 && contrast(p.muted, p.bg) >= 4.5 && contrast(p.accent, p.bg) >= 4.5 && contrast(p.muted, p.dark) >= 4.5,
    [contrast(p.fg, p.bg), contrast(p.muted, p.bg), contrast(p.accent, p.bg), contrast(p.muted, p.dark)].map((x) => x.toFixed(1)));
}
check('the built-in look is Slate at night, as its file has it', JSON.stringify(engine()) === JSON.stringify(engine('--theme', 'themes/slate.theme:night')));
check('a theme the engine cannot read is no theme, not an error', look.engineTheme(tutor, 'no-such-look:night') === null);

// the desktop's look on the stage: its ground, ink and accent, Slate's colours for kinds of thing
const cache = path.join(scratch, 'cache'), spec = look.stageSpec('desktop', 'day', { root: rice, cache });
const onStage = engine('--theme', spec), slate = engine('--theme', 'slate:night');
check('the desktop\'s look is a file written for the stage', spec === path.join(cache, 'desktop.theme') && fs.existsSync(spec), spec);
check('with the desktop\'s ground, ink and accent', onStage.ground === '#05182E' && onStage.ink === '#F6DCAC' && onStage.accent === '#FAA968' && onStage.ui === '#FAA968', onStage);
check('and Slate\'s colours of the same kind of ground, which are known to stay apart', JSON.stringify(onStage.hues) === JSON.stringify(slate.hues) && onStage.named.teal === slate.named.teal);
check('without a desktop theme the desktop\'s look is the first', look.stageSpec('desktop', 'night', { root: none, cache }) === 'folio:night');
const worn = look.pageTheme({ look: 'desktop', scheme: 'night', tutor, root: rice });
check('the page wears the desktop\'s own colours and font then', worn.look === 'desktop' && worn.bg === '#05182e' && worn.font === 'JetBrainsMono Nerd Font' && worn.looks.length === 4, worn);
const folio = look.pageTheme({ look: 'folio', scheme: 'night', tutor, root: none });
check('and a look of the tutor\'s in the system\'s font', folio.look === 'folio' && folio.bg === '#1C1915' && folio.font === '' && folio.looks.length === 3, folio);

// the page and the server
// ---- which version is worn: the one picked in Settings, or the Mac's (the user, 2026-12-05, on a Mac in its dark
// appearance: "I'm unable to choose the Folio light")
check('a new install wears Folio in its light version, whatever the Mac is in', look.FIRST === 'folio' && look.FIRST_MODE === 'day' && look.modeOf(undefined) === 'day' && look.schemeOf(undefined, 'night') === 'day' && look.schemeOf(undefined, undefined) === 'day');
check('picked "As the Mac is", a look follows the Mac', look.schemeOf('mac', 'day') === 'day' && look.schemeOf('mac', 'night') === 'night' && look.schemeOf('mac', undefined) === 'night');
check('picked in Settings, light is light and dark is dark whatever the Mac is in', look.schemeOf('day', 'night') === 'day' && look.schemeOf('night', 'day') === 'night');
check('a choice that means nothing is a new install\'s', look.modeOf('noon') === 'day' && look.modeOf('mac') === 'mac' && look.modeOf('night') === 'night' && look.MODES.join() === 'mac,day,night');
check('Settings may change it, and only to one of the three', choices({ mode: 'day' }).mode === 'day' && !('mode' in choices({ mode: 'noon' })) && !('mode' in choices({})));
const light = look.pageTheme({ look: 'folio', scheme: look.schemeOf('day', 'night'), mode: 'day', tutor, root: none });
check('Folio picked light on a dark Mac is paper, and the page is told what is picked', look.luminance(light.bg) > 0.4 && light.mode === 'day' && light.scheme === 'day', light);

const page = fs.readFileSync(path.join(here, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(here, 'chat', 'server.mjs'), 'utf8');
// until the server has said which look is worn, the page wears its stylesheet's own colours: a new install's
const own = Object.fromEntries([...page.match(/:root \{([^}]*)\}/)[1].matchAll(/--(\w+): (#[0-9a-f]{6})/g)].map((m) => [m[1], m[2]]));
check('the page\'s own colours are what a new install wears', ['bg', 'dark', 'raised', 'select', 'fg', 'soft', 'muted', 'line', 'accent', 'error', 'ok'].every((k) => own[k] === String(light[k]).toLowerCase()), own);
check('the page says which version the Mac is in, and asks again when that changes', page.includes("'/api/theme?scheme='") && page.includes("darkMac.addEventListener('change', wear)"));
check('Settings has the choice, and the server takes it', page.includes('<select id="mode">') && page.includes("post('/api/look', { mode: e.target.value })") && server.includes('wear({ look: b.look, mode: b.mode })'));
check('the server tells a stage its look when it starts one, and when the look changes', server.includes("'--theme', stageSpec(look, scheme())") && (server.match(/stageSend\('#!theme '/g) || []).length === 2);

fs.rmSync(scratch, { recursive: true, force: true });
console.log(failed ? `${failed} FAILED` : 'look: all ok');
process.exit(failed ? 1 : 0);
