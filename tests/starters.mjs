// The lessons that come with the app (chat/starters.mjs, chat/starters/): each is a question and its parts, plays
// clean on the engine and holds nothing of one learner's; what an opened one's chat is made of; what the tutor is
// told in it; the server, the page and both packages have them.
//   node tests/starters.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { starters, untaken, tile, chatFiles, note } from '../chat/starters.mjs';
import { sayCount, lessonParts } from '../chat/player.mjs';
import { list } from '../chat/chats.mjs';
import { lessonOf } from '../chat/lessons.mjs';

const HERE = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- the lessons themselves
const dir = path.join(HERE, 'chat', 'starters'), all = starters(dir);
const folders = fs.readdirSync(dir).filter((d) => fs.statSync(path.join(dir, d)).isDirectory()).sort();
check('there are lessons, and the index names every folder once', all.length >= 10 && JSON.stringify(all.map((s) => s.name).sort()) === JSON.stringify(folders), { index: all.map((s) => s.name), folders });
check('each has a title, a question that was asked, and something said', all.every((s) => s.title.length > 5 && /^[A-Z].{10,120}[.?]$/.test(s.ask) && s.turns.every((t) => sayCount(t) >= 4)),
  all.filter((s) => !(s.title.length > 5 && /^[A-Z].{10,120}[.?]$/.test(s.ask) && s.turns.every((t) => sayCount(t) >= 4))).map((s) => s.name));
check('no two have one title', new Set(all.map((s) => s.title)).size === all.length);
check('a lesson\'s first part puts its question on the stage', all.every((s) => /^title "/m.test(s.turns[0])), all.filter((s) => !/^title "/m.test(s.turns[0])).map((s) => s.name));
check('a field is a few plain words, as the tutor names one', all.every((s) => /^[a-z ]{0,30}$/.test(s.subject)), all.map((s) => s.subject));
// what a learner's own lesson may hold and a lesson given to everybody may not
const own = /\byour (code|network|net|notes|course|exam|class|lecturer|homework|project|neurons|program)\b|last time|you've met|you already know|you asked|as we saw|\b(rusty|owns)\b|c\+\+ loop|\b(shit|fuck\w*|damn|crap)\b/i;
const told = all.filter((s) => own.test(s.turns.join('\n') + s.map));
check('nothing in them is about one learner', !told.length, told.map((s) => [s.name, (own.exec(s.turns.join('\n') + s.map) || [])[0]]));
check('a map says which parts are done, and counts those to come', all.filter((s) => s.map).length >= 3 && all.every((s) => !s.map || /^Question: .+\?/m.test(s.map)) &&
  all.find((s) => s.name === 'standard-deviation')?.toCome === 1 && all.find((s) => s.name === 'tour')?.toCome === 0, all.map((s) => [s.name, s.toCome]));
check('a lesson with no map has nothing to come', all.every((s) => s.map || s.toCome === 0));
const box = fs.mkdtempSync(path.join(os.tmpdir(), 'starters-test-'));
for (const s of all) {
  const f = path.join(box, s.name + '.dan');
  fs.writeFileSync(f, s.turns.join('\n'));
  const r = spawnSync(path.join(HERE, process.platform === 'win32' ? 'tutor.exe' : 'tutor'), [f, '--check'], { encoding: 'utf8' });
  const score = Number((/layout score: (\d+)\/100/.exec(r.stdout) || [])[1]);
  check(`the engine plays "${s.name}" clean: no axiom warning, no line refused, nothing with no value`,
    r.status === 0 && /axiom warnings: 0/.test(r.stdout) && score >= 90 && !/parse:|value:|draw:|relation:/.test(r.stdout + r.stderr), (r.stdout + r.stderr).trim().split('\n').slice(-5));
}

// ---- the list a folder gives
fs.mkdirSync(path.join(box, 'st', 'one'), { recursive: true });
fs.mkdirSync(path.join(box, 'st', 'empty'), { recursive: true });
fs.writeFileSync(path.join(box, 'st', 'one', '1.dan'), 'title "Why is the sky blue?"\nSay: "Light [s]scatters, and |b|blue scatters most."\n');
fs.writeFileSync(path.join(box, 'st', 'one', '2.dan'), 'part "At sunset"\nSay: "Low sun, a longer way through the air."\nSay: "So it is {1+1} times redder."\n');
fs.writeFileSync(path.join(box, 'st', 'one', 'map.md'), 'Question: Why is the sky blue?\n\n## This lesson\n- [x] scattering\n- [x] sunset\n- [>] why not violet\n- [ ] the sea\n');
fs.writeFileSync(path.join(box, 'st', 'index.json'), JSON.stringify([{ name: 'one', subject: 'physics', ask: 'Why is the sky blue?' }, { name: 'gone' }, { name: 'empty' }, { name: '../one', title: 'By another way' }, 'x', null]));
const made = starters(path.join(box, 'st')), one = made[0];
check('a starter is its parts in order, its title from its stage, its map\'s parts to come', one && one.name === 'one' && one.title === 'Why is the sky blue?' && one.parts === 2 && one.toCome === 2 && one.subject === 'physics', one && tile(one));
check('one the folder lacks, or with no part, is left out; a name is a folder\'s, never a path', made.length === 2 && made[1].name === 'one' && made[1].title === 'By another way', made.map((s) => s.name));
check('a folder with no index, or a broken one, gives none', starters(path.join(box, 'nowhere')).length === 0 && (fs.writeFileSync(path.join(box, 'st', 'empty', 'index.json'), '{'), starters(path.join(box, 'st', 'empty')).length === 0));
check('the page is given a starter without its text', JSON.stringify(Object.keys(tile(one))) === JSON.stringify(['name', 'title', 'subject', 'parts', 'toCome']));
check('the ones not opened yet are those no chat was made from', JSON.stringify(untaken(all, [{ id: 'a', starter: 'tour' }, { id: 'b', starter: '' }]).map((s) => s.name)) === JSON.stringify(all.map((s) => s.name).filter((n) => n !== 'tour')));

// ---- an opened one's chat
const files = chatFiles(one, 1700000000000), meta = JSON.parse(files['session.json']);
check('the chat has the parts as an answered chat keeps them, the map, and no picture of its own making',
  JSON.stringify(Object.keys(files).map((f) => f.replace(/\\/g, '/')).sort()) === JSON.stringify(['map.md', 'messages.jsonl', 'session.json', 'turn.dan', 'turns/001.dan', 'turns/002.dan']), Object.keys(files));
check('it says which starter it was, has no conversation yet, and is as new as the moment it was opened',
  meta.starter === 'one' && meta.sid === null && meta.home === 'shared' && meta.turn === 2 && meta.title === 'Why is the sky blue?' && meta.subject === 'physics' && meta.updated === 1700000000000, meta);
const msgs = files['messages.jsonl'].trim().split('\n').map((l) => JSON.parse(l));
check('its transcript is the question, each part\'s sentences as heard, and Continue between the parts',
  msgs.length === 4 && msgs[0].role === 'user' && msgs[0].text === 'Why is the sky blue?' && msgs[2].text === 'Continue.' &&
  JSON.stringify(msgs[1].spoken) === JSON.stringify(['Light scatters, and blue scatters most.']) && msgs[3].spoken.length === 2, msgs);
check('a starter with no map makes a chat with none', !('map.md' in chatFiles({ ...one, map: '' })));
// the chat as the rest of the tutor reads it
const root = path.join(box, 'sessions');
for (const [f, text] of Object.entries(files)) { fs.mkdirSync(path.dirname(path.join(root, 'c1', f)), { recursive: true }); fs.writeFileSync(path.join(root, 'c1', f), text); }
const row = list(root)[0], lesson = lessonOf(root, row);
check('the chat list says which starter a chat came from', row?.starter === 'one' && list(root).length === 1, row);
check('and it is a lesson like any other: its title, its parts, what is still to come', lesson?.title === 'Why is the sky blue?' && lesson.parts === 2 && lesson.toCome === 2 && lessonParts([one.turns[1]])[0].name === 'At sunset', lesson);

// ---- what the tutor is told in it
const n = note(one);
check('the tutor is told what was asked and what each part said, in words only', n.startsWith('<lesson_so_far>') && n.includes('Asked: Why is the sky blue?') && n.includes('Part 2:\nLow sun, a longer way through the air.') &&
  n.includes('Light scatters, and blue scatters most.') && !/\[s\]|\|b\|/.test(n), n);

// ---- the server, the page and the packages have them
const read = (...p) => fs.readFileSync(path.join(HERE, ...p), 'utf8');
const server = read('chat', 'server.mjs'), web = read('chat', 'index.html');
check('the server reads them from its own folder, beside the openings', server.includes("starters(path.join(HERE, 'starters'))"));
check('the Lessons page is given the ones not opened yet', server.includes('starters: untaken(STARTERS, all).map(starterTile)'));
check('one not opened yet has a cover, drawn from the app\'s copy', server.includes("id.startsWith('starter:') && STARTERS.find((s) => s.name === id.slice(8))"));
check('a click makes it a chat, once, and plays it from its first sentence', server.includes("if (url.pathname === '/api/starter') return json(res, await openStarter(String(b.name || '')));") &&
  server.includes('listSessions().find((c) => c.starter === s.name)?.id') && server.includes('loadStage(turnFiles()[0], [1]);'));
check('a chat keeps which starter it was when it is saved again', server.includes('starter: S.starter || undefined') && server.includes("starter: meta.starter || ''"));
check('the tutor is told what the lesson said until the chat has a conversation of its own', server.includes('if (S.starter && !S.sid) parts.push(aboutStarter(S.starter));'));
check('the page has a shelf for them, last, and a click asks for one', web.includes('data-starter="${esc(s.name)}"') && web.includes("post('/api/starter', { name: came.dataset.starter })") &&
  /\(mine \|\| '<p class="question none">[^']+<\/p>'\) \+ came/.test(web));
check('they are no part of what the tutor is taught: the prompt reads its examples and never these', !/starters/.test(read('chat', 'system-prompt.mjs')) && !fs.existsSync(path.join(HERE, 'chat', 'examples', 'index.json')));
check('both packages carry them and check them', read('tools', 'release.sh').includes('$REPO/chat/starters') && read('tools', 'windows', 'release.sh').includes('"$REPO/chat/starters"') &&
  [read('tools', 'release.sh'), read('tools', 'windows', 'release.sh')].every((t) => t.includes('want "the lessons that come with it check clean" "$failed" ""')));

fs.rmSync(box, { recursive: true, force: true });
console.log(failed ? `starters: ${failed} FAILED` : 'starters: all ok');
process.exit(failed ? 1 : 0);
