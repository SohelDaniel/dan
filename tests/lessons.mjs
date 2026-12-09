// The Lessons page (chat/lessons.mjs): a chat read as a lesson, what the page puts on top and on which shelf, a
// card's side lesson under its lesson; the engine draws a cover; the page and the server have it.
//   node tests/lessons.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import * as chats from '../chat/chats.mjs';
import { turnsOf, lessonOf, page } from '../chat/lessons.mjs';
import { covers } from '../chat/covers.mjs';

const HERE = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'lessons-test-'));
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

const DAY = 864e5, now = Date.parse('2026-12-05T12:00:00Z');
const make = (id, meta, turns = [], map = '') => {
  fs.mkdirSync(path.join(root, id, 'turns'), { recursive: true });
  fs.writeFileSync(path.join(root, id, 'session.json'), JSON.stringify({ turn: turns.length, ...meta }));
  turns.forEach((t, i) => fs.writeFileSync(path.join(root, id, 'turns', String(i + 1).padStart(3, '0') + '.dan'), t));
  if (map) fs.writeFileSync(path.join(root, id, 'map.md'), map);
};
const scene = (title, tools = []) => `title "${title}"\npart "One"\nSay: "First."\n${tools.map((t) => `tool "${t}"\n`).join('')}Say: "Second."\n`;
const map = (states) => `# A lesson\nQuestion: why?\n## Parts\n${[...states].map((s, i) => `- [${s}] ${i + 1}. part ${i + 1}`).join('\n')}\n`;

make('a-bayes', { title: 'explain bayes theorem to me like', updated: now - 3600e3, subject: 'probability' },
  [scene('How worried should a positive test make me?', ['Fractions of a whole']), 'part "Two"\nSay: "On."\ntool "Conditional probability"\ntool "fractions of a whole"\n'], map('x> '));
make('b-side', { title: 'Conditional probability', updated: now - 1800e3, subject: 'probability', from: { chat: 'a-bayes', turn: 2, say: 0, tool: 'Conditional probability' } }, [scene('What does "given" mean?')]);
make('c-dot', { title: 'My own name for it', named: true, updated: now - 5 * DAY, subject: 'linear algebra', course: 'la' }, [scene('How do two lists become one number?')], map('xx'));
make('d-eig', { title: 'what is an eigenvector', updated: now - 3 * DAY, subject: 'linear algebra' }, [scene('Which arrows does a matrix only stretch?')], map('x'));
make('e-old', { title: 'something from long ago', updated: now - 90 * DAY }, ['mark a box label="no title here"\nSay: "Hello."\n']);
make('f-empty', { title: 'New chat', updated: now });
make('g-orphan', { title: 'A tool', updated: now - 10 * DAY, from: { chat: 'gone', turn: 1, say: 0, tool: 'A tool' } }, [scene('What is a tool?')]);

// ---- a chat as a lesson
const all = chats.list(root).flatMap((c) => lessonOf(root, c) || []);
const of = (id) => all.find((l) => l.id === id);
check('a chat with no answer is no lesson', !of('f-empty') && all.length === 6, all.map((l) => l.id));
check('a lesson is called by the question on its stage', of('a-bayes').title === 'How worried should a positive test make me?', of('a-bayes').title);
check('unless the learner named the chat', of('c-dot').title === 'My own name for it');
check('with no question on its stage, by what the chat is called', of('e-old').title === 'something from long ago');
check('it says its parts, and how many of its map are still to come', of('a-bayes').parts === 2 && of('a-bayes').toCome === 2 && of('c-dot').toCome === 0 && of('e-old').toCome === 0, of('a-bayes'));
check('and the tools its parts lean on, each once, with the part that names it first',
  JSON.stringify(of('a-bayes').tools) === JSON.stringify([{ name: 'Fractions of a whole', turn: 1 }, { name: 'Conditional probability', turn: 2 }]), of('a-bayes').tools);
check('a chat\'s scenes are read oldest first, and a chat without any has none', turnsOf(path.join(root, 'a-bayes')).length === 2 && turnsOf(path.join(root, 'nope')).length === 0);

// ---- the page
const p = page(all, [{ id: 'la', name: 'Linear algebra' }], now);
const ids = (ls) => ls.map((l) => l.id).join();
check('on top: the lessons with a part to come', ids(p.top.go) === 'a-bayes', ids(p.top.go));
check('then finished lessons last asked something days ago, the newest of them first, and not the ones from long ago', ids(p.top.again) === 'd-eig,c-dot,g-orphan', ids(p.top.again));
make('h-half', { title: 'half done', updated: now - 4 * DAY }, [scene('Half done?')], map('x '));
check('a lesson with a part to come is one to continue, however old, never one to come back to',
  ids(page([...all, lessonOf(root, chats.list(root).find((c) => c.id === 'h-half'))], [], now).top.go) === 'a-bayes,h-half' && !page([...all, lessonOf(root, chats.list(root).find((c) => c.id === 'h-half'))], [], now).top.again.some((l) => l.id === 'h-half'));
check('a shelf for each course, then for each subject, then the rest',
  p.shelves.map((s) => `${s.kind}:${s.name}:${ids(s.lessons)}`).join(' | ') === 'course:Linear algebra:c-dot | subject:linear algebra:d-eig | subject:probability:a-bayes | unfiled::g-orphan,e-old',
  p.shelves.map((s) => `${s.kind}:${s.name}:${ids(s.lessons)}`));
const sides = p.shelves[2].lessons[0].sides;
check('a card\'s side lesson hangs under its lesson, and a tool not opened yet is there as one to make',
  JSON.stringify(sides) === JSON.stringify([{ name: 'Conditional probability', id: 'b-side' }, { name: 'Fractions of a whole', turn: 1 }]), sides);
check('a side lesson whose lesson is gone stands by itself', p.shelves[3].lessons.some((l) => l.id === 'g-orphan'));
check('at most four of each kind on top', page([...Array(6)].map((_, i) => ({ ...of('a-bayes'), id: 'x' + i, from: null })), [], now).top.go.length === 4);
check('no lessons, an empty page', JSON.stringify(page([], [], now)) === JSON.stringify({ top: { go: [], again: [] }, shelves: [] }));

// ---- a cover, drawn by the engine: the video frame alone, half size
const tutor = path.join(HERE, 'tutor');
try {
  execFileSync(tutor, [path.join(HERE, 'scripts', 'zoom.dan'), '--snapshot', path.join(root, 'c'), '--cover', '--mute'], { stdio: 'ignore', timeout: 60000 });
  const png = fs.readFileSync(path.join(root, 'c_end.png'));
  check('the engine draws a cover: the lesson\'s frame without the caption band, 640 by 360', png.readUInt32BE(16) === 640 && png.readUInt32BE(20) === 360, [png.readUInt32BE(16), png.readUInt32BE(20)]);
} catch (e) {
  console.log(`skip a cover drawn by the engine (no window to draw in: ${e.status ?? e.code})`);
}

// ---- nobody waits for a cover (chat/covers.mjs): asked for one that is not drawn, the answer is there at once and
// the picture is drawn behind it. An engine that takes its time stands in for the real one.
{
  const dir = path.join(root, 'covers'), slow = path.join(root, 'slow-engine.mjs'), told = [];
  // tutor F --snapshot OUT …: half a second, then OUT_end.png; a script that says "never" does not end
  fs.writeFileSync(slow, `import fs from 'node:fs';
const [script, , out] = process.argv.slice(2), wait = (ms) => new Promise((r) => setTimeout(r, ms));
if (fs.readFileSync(script, 'utf8').includes('never')) await wait(30000);
await wait(500);
fs.writeFileSync(out + '_end.png', 'picture');
`);
  const until = async (there, ms) => { for (const t0 = Date.now(); !there() && Date.now() - t0 < ms;) await new Promise((r) => setTimeout(r, 50)); };
  const { ask } = covers({ dir, tutor: [process.execPath, slow], cwd: root, drawn: (tag) => told.push(tag), limit: 1500 });
  const t0 = Date.now(), first = ask({ text: 'title "a"', spec: 'folio:night', tag: { chat: 'a', turn: 0 } });
  check('a cover that is not drawn is answered at once, with no picture', first === null && Date.now() - t0 < 200, [first, Date.now() - t0]);
  ask({ text: 'title "a"', spec: 'folio:night', tag: { chat: 'a', turn: 1 } }); // the same picture, asked for from another place
  const stuck = ask({ text: 'never', spec: 'folio:night', tag: { chat: 'stuck', turn: 0 } });
  const after = ask({ text: 'title "b"', spec: 'folio:night', tag: { chat: 'b', turn: 0 } });
  await until(() => told.length >= 2, 6000); // (a slow machine starts the stand-in slowly: wait for the fact, not for a time)
  check('it is drawn behind the answer, once, and everyone who asked is told', JSON.stringify(told) === JSON.stringify([{ chat: 'a', turn: 0 }, { chat: 'a', turn: 1 }]), told);
  const again = ask({ text: 'title "a"', spec: 'folio:night', tag: { chat: 'a', turn: 0 } });
  check('asked again, the picture is there', again && fs.readFileSync(again, 'utf8') === 'picture', again);
  check('another look is another picture', ask({ text: 'title "a"', spec: 'folio:day', tag: { chat: 'a', turn: 0 } }) === null);
  await until(() => told.some((t) => t.chat === 'b'), 12000);
  check('an engine that does not end is given up, and the next cover is still drawn', stuck === null && after === null && told.some((t) => t.chat === 'b') && !told.some((t) => t.chat === 'stuck'), told);
  await until(() => fs.readdirSync(dir).every((f) => f.endsWith('.png')), 6000); // (the picture in the other look is the last to be drawn)
  check('and the scripts written for the engine are gone', fs.readdirSync(dir).every((f) => f.endsWith('.png')), fs.readdirSync(dir));
}

// ---- the page and the server have it
const web = fs.readFileSync(path.join(HERE, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(HERE, 'chat', 'server.mjs'), 'utf8');
check('the server lists the lessons and has their covers drawn', /url\.pathname === '\/api\/lessons'/.test(server) && /url\.pathname === '\/api\/cover'/.test(server) && server.includes('pictures.ask('));
check('a request for a cover never waits for the drawing, and the page fills the picture in when told',
  !/await cover\(/.test(server) && server.includes("broadcast({ t: 'cover', ...tag })") && web.includes("if (e.t === 'cover') return coverDrawn(e);"));
const code = web.slice(web.indexOf('// ---- the Lessons page'), web.indexOf("// ---- a course's page"));
check('the page has the Lessons page: covers from the engine, a lesson opened as a chat, never a video',
  web.includes('id="lessonsRow"') && code.includes("get('/api/lessons')") && code.includes('/api/cover?chat=') && code.includes("post('/api/open', { id })") && !/mp4|video/i.test(code));
check('a lesson\'s tile carries the chat\'s own menu (rename, move, delete), and the page is drawn again after a change',
  /class="ib more" data-more="\$\{esc\(l\.id\)\}"/.test(code) && code.includes('if (more) return openMenu(more);') &&
  web.includes("if (view === 'lessons') lessonsPage();") && web.includes('menuOn?.btn === btn'));
check('a tool not opened yet is made as its card would make it', web.includes("post('/api/card', { tool: make.dataset.make, turn: Number(make.dataset.turn) })"));
check('the pane lists the lesson\'s parts beside the transcript', web.includes('id="tabParts"') && web.includes('id="partsList"') && web.includes("press('to', { turn: Number(b.dataset.turn), say: 0 })"));
check('the pane opens on the parts, the transcript is the tab beside them, and news in the transcript brings it forward',
  /id="tabParts" class="on">Parts<\/button>.*<button type="button" id="tabTalk">Transcript/.test(web) && web.includes('<div id="log" hidden>') &&
  web.includes('let partsOn = true') && web.includes("if (partsOn || boardOn) $('#tabTalk').click();") && /e\.t === 'error'\) \{[^\n]*showTalk\(\)/.test(web));
check('the icon is a file of the icon set', fs.existsSync(path.join(HERE, 'chat', 'icons', 'library.svg')));

fs.rmSync(root, { recursive: true, force: true });
console.log(failed ? `${failed} FAILED` : 'lessons: all ok');
process.exit(failed ? 1 : 0);
