// A new chat's opening (chat/opening.mjs, chat/openings/): every scene is a question and a silent picture the engine
// plays clean; which one a chat opens on; the server shows it and clears it for the first answer; the page offers
// its question to tap.
//   node tests/opening.mjs        (make test runs it)
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { askOf, openings, pick, named } from '../chat/opening.mjs';
import { sayCount } from '../chat/player.mjs';

const HERE = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- the scenes
const dir = path.join(HERE, 'chat', 'openings'), all = openings(dir);
check('there are openings, each a file with a question on top', all.length >= 4 && all.length === fs.readdirSync(dir).filter((f) => f.endsWith('.dan')).length, all.map((o) => o.name));
check('each question is one a learner could ask, and no two are the same', all.every((o) => /^[A-Z].{15,70}\?$/.test(o.ask)) && new Set(all.map((o) => o.ask)).size === all.length, all.map((o) => o.ask));
check('an opening is silent: nothing is asked of the voice', all.every((o) => sayCount(o.text) === 0 && !/^\s*(with\s+)?say\b/im.test(o.text)), all.filter((o) => sayCount(o.text)).map((o) => o.name));
check('and it is no lesson: no part, tool or answer line', all.every((o) => !/^\s*(part|tool|answer)\s+"/m.test(o.text)));
for (const o of all) {
  const r = spawnSync(path.join(HERE, 'tutor'), [path.join(dir, o.name + '.dan'), '--check'], { encoding: 'utf8' });
  check(`the engine plays "${o.name}" clean: no axiom warning, nothing overlapping`,
    r.status === 0 && /axiom warnings: 0/.test(r.stdout) && /layout score: 100\/100/.test(r.stdout) && !/parse:/.test(r.stderr), (r.stdout + r.stderr).trim().split('\n').slice(-4));
}

// ---- which one
const three = [{ name: 'a' }, { name: 'b' }, { name: 'c' }];
check('the next chat opens on the one after the last shown, round again at the end', pick(three, 'x', 'a').name === 'b' && pick(three, 'x', 'c').name === 'a');
check('with none shown yet it is the chat\'s own, the same each time', pick(three, '20261206-101500').name === pick(three, '20261206-101500').name && three.includes(pick(three, 'anything', 'gone')));
check('a tutor with no openings shows an empty stage', pick([], 'x') === null);
check('the question is the title, wherever the title stands', askOf('# a note\ntitle "Why is the sky blue?"\nmark a dot\n') === 'Why is the sky blue?' && askOf('mark a dot\n') === '');
check('a chat made for one thing opens on its name, which cannot break the line', named('The "dot"\nproduct') === 'title "The \'dot\' product"\n');

// ---- the server and the page have it
const server = fs.readFileSync(path.join(HERE, 'chat', 'server.mjs'), 'utf8'), web = fs.readFileSync(path.join(HERE, 'chat', 'index.html'), 'utf8');
check('a chat nobody has asked anything in is shown an opening, new or opened again', /if \(name\) loadStage\(named\(name\)\); else showOpening\(\);/.test(server) && /if \(state\.trim\(\)\) loadStage\(state\); else showOpening\(\);/.test(server));
check('nothing says "Ask me anything" any more', !/Ask me anything/.test(server + web));
check('the opening is the stage\'s alone: any other load ends it', /sideOnStage = false;\n  opening = null;/.test(server));
check('the answer\'s first words clear it: before the first sentence is announced, and before the first line is shown',
  /if \(!S\.cut\) \{ clearOpening\(\); stageSend\('#!voice ' \+ say\); \}/.test(server) && /nothing more is shown\n    clearOpening\(\);/.test(server));
check('a card\'s side lesson opens on the tool\'s name', server.includes('newSession(origin.course, card.name);'));
check('a stage started again in an empty chat shows its opening again', (server.match(/fs\.writeFileSync\(file\('live\.dan'\), atRest\(\)\);/g) || []).length === 2);
check('the page is told the opening\'s question', server.includes('opening: opening && { ask: opening.ask }'));
check('and offers it to tap, as an example, until something is asked', web.includes("info.opening ? [info.opening.ask] : []") && web.includes("classList.toggle('eg'") && /#answers\.eg::before \{ content: 'For example'/.test(web));
check('the row it stands in is always there, so the stage does not move when the first part comes', !/id="turnRow" hidden/.test(web) && !web.includes("$('#turnRow').hidden"));

console.log(failed ? `opening: ${failed} FAILED` : 'opening: all ok');
process.exit(failed ? 1 : 0);
