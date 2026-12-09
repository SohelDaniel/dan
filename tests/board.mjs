// The board beside the stage (chat/board.mjs, markup/board.cpp): what the engine says the stage wrote, the rows
// that makes, where the stage is among them, what the learner keeps and takes off; nobody waits for the engine;
// a row is typeset as the stage typesets it; the page and the server have it.
//   node tests/board.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { pieces, rowsOf, posOf, boardOf, throughOf, placeOf, lessonSays, heardAll, keep, laidOut, KEPT, boards } from '../chat/board.mjs';
import { lessonParts, sayCount } from '../chat/player.mjs';
import { svg } from '../chat/tex.mjs';

const HERE = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'board-test-'));
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const st = (say, tex, cued = false) => ({ say, cued, tex });

// ---- a state as the things it sets side by side
check('a state is split where the script set two things apart', same(pieces('a = 1 \\qquad b = 2\\qquad c = 3'), ['a = 1', 'b = 2', 'c = 3']));
check('never inside braces or an environment', same(pieces('\\frac{a \\qquad b}{c}'), ['\\frac{a \\qquad b}{c}']) &&
  same(pieces('\\begin{aligned} a &= 1 \\qquad b \\\\ c &= 2 \\end{aligned}'), ['\\begin{aligned} a &= 1 \\qquad b \\\\ c &= 2 \\end{aligned}']));
check('a piece that says nothing alone keeps the state whole', same(pieces('a \\qquad \\Rightarrow \\qquad b'), ['a \\qquad \\Rightarrow \\qquad b']));
check('a narrower space is not a break, and nothing is no piece', same(pieces('a \\quad b'), ['a \\quad b']) && same(pieces('  '), []));

// ---- the rows of a formula that was replaced three times: the worked numbers stay above the general letters
const worked = rowsOf([st(1, 'm = 6 \\times \\tfrac12 = 3'), st(2, 'm = 3 \\qquad s = \\sqrt{6 \\times \\tfrac14} = 1.2'),
  st(5, 'm = 3 \\qquad s = 1.2 \\qquad z = \\frac{5 - 3}{1.2} = 1.7'), st(8, 'm = n\\,p \\qquad s = \\sqrt{n\\,p\\,(1-p)} \\qquad z = \\frac{k - m}{s}')]);
check('each line it held is a row, in the order written; a line with its working left out is still that row',
  same(worked.map((r) => r.tex), ['m = 6 \\times \\tfrac12 = 3', 's = \\sqrt{6 \\times \\tfrac14} = 1.2', 'z = \\frac{5 - 3}{1.2} = 1.7', 'm = n\\,p', 's = \\sqrt{n\\,p\\,(1-p)}', 'z = \\frac{k - m}{s}']), worked.map((r) => r.tex));
check('a row knows when it was on the stage: the numbers until the letters came, the letters still',
  same(worked.map((r) => r.spans), [[[2, 16]], [[4, 16]], [[10, 16]], [[16, null]], [[16, null]], [[16, null]]]), worked.map((r) => r.spans));
check('and the sentence that wrote it', same(worked.map((r) => r.say), [1, 2, 5, 8, 8, 8]));
const grown = rowsOf([st(0, '\\begin{aligned} x &= a + b \\end{aligned}'), st(1, '\\begin{aligned} x &= a + b \\\\ &= c \\end{aligned}'), st(2, 'S = 1 + 2'), st(3, 'S = 1 + 2 + 3')]);
check('a derivation that gets its next line, a sum its next term: the row grows, nothing was lost',
  same(grown.map((r) => r.tex), ['\\begin{aligned} x &= a + b \\\\ &= c \\end{aligned}', 'S = 1 + 2 + 3']) && same(grown[0].spans, [[0, 4]]), grown);
check('another number is another row, not more of the same', rowsOf([st(0, 'n = 1'), st(1, 'n = 12')]).length === 2);
const back = rowsOf([st(0, 'a = 1'), st(1, 'a = 2'), st(2, 'a = 1'), st(3, '')]);
check('a line that comes back is the row it was, there twice; hidden, nothing is on the stage',
  same(back.map((r) => [r.tex, r.spans]), [['a = 1', [[0, 2], [4, 6]]], ['a = 2', [[2, 4]]]]), back);
check('what comes on a word of a sentence is after what came as the sentence began', posOf(3, true) > posOf(3) && posOf(3, true) < posOf(4) &&
  same(rowsOf([st(2, 'a', true), st(3, 'b')])[0].spans, [[5, 6]]));

// ---- through the whole lesson, and back to a part and a sentence of it
const parts = lessonParts(['part "One"\nSay: "a."\nSay: "b."\n', 'scene "Two"\npart "Two"\nSay: "c."\nSay: "d."\nSay: "e."\n']);
check('a sentence is counted through the lesson', lessonSays(parts) === 5 && throughOf(parts, { turn: 2, say: 1 }) === 3 && same(placeOf(parts, 3), { turn: 2, say: 1 }) &&
  same(placeOf(parts, 1), { turn: 1, say: 1 }) && same(placeOf(parts, 9), { turn: 2, say: 2 }));
check('a lesson whose parts are finished has been heard to its last word; one with nothing said, nowhere (its first answer is not shown ahead of the voice)',
  heardAll(parts) === posOf(4, true) && heardAll([]) === -1 && heardAll(lessonParts([''])) === -1, [heardAll(parts), heardAll([])]);
const report = { says: 5, cards: [{ scene: 0, id: 'f', ink: '', colours: {}, states: [st(1, 'a = 1'), st(2, '')] },
  { scene: 1, id: 'f', ink: '#112233', colours: { u: '#445566' }, states: [st(3, 'b = \\textcolor{u}{2}', true)] }, { scene: 1, id: 'gone', ink: '', colours: {}, states: [] }] };
const cards = boardOf(report, parts);
check('a formula is a card, named by its scene (ids start fresh with one), in the part that first wrote it; each row plays its sentence',
  same(cards.map((c) => [c.key, c.turn, c.rows.map((r) => [r.turn, r.say, r.spans])]), [['0:f', 1, [[1, 1, [[2, 4]]]]], ['1:f', 2, [[2, 1, [[7, null]]]]]]), cards);
check('with its colours as the engine gave them, and no card for nothing', cards[1].ink === '#112233' && cards[1].colours.u === '#445566' && cards.length === 2);
check('no report yet, an empty board', same(boardOf(null, parts), []));

// ---- what the learner does with it
let kept = keep(KEPT, 'remove', '0:f');
check('a card is taken off, and put back', same(kept, { removed: ['0:f'], top: [] }) && same(keep(kept, 'back', '0:f'), { removed: [], top: [] }));
kept = keep(keep(KEPT, 'top', '0:f'), 'top', '1:f');
check('kept on top, the newest first; let go, it is where it was written', same(kept.top, ['1:f', '0:f']) && same(keep(kept, 'down', '1:f').top, ['0:f']));
check('taken off, it is no longer on top; a name that is no card changes nothing', same(keep(kept, 'remove', '1:f'), { removed: ['1:f'], top: ['0:f'] }) && same(keep(kept, 'top', '../x y'), kept));
const out = laidOut(cards, { removed: ['0:f'], top: ['1:f'] });
check('the board lists what is kept on top first, and what was taken off apart', same(out.cards.map((c) => [c.key, !!c.top]), [['1:f', true]]) && same(out.removed.map((c) => c.key), ['0:f']));
check('untouched, the cards as written', same(laidOut(cards, KEPT).cards.map((c) => c.key), ['0:f', '1:f']));

// ---- a row is typeset as the stage typesets it, in the colours the engine gave
const drawn = await svg('a + \\textcolor{u}{b} + \\textcolor{part}{c} + \\textcolor{teal}{d}', { u: '#445566', teal: '#00aa88' });
check('a formula is drawn as SVG, a named part in its thing\'s colour, a part named only to be pointed at in the formula\'s own ink',
  drawn.startsWith('<svg') && same([...drawn.matchAll(/fill="([^"]+)"/g)].map((m) => m[1]), ['currentColor', '#445566', 'currentColor', '#00aa88']), drawn.slice(0, 80));
check('a formula that cannot be typeset is no picture (the stage showed none either)', (await svg('\\frac{1}{')) === '');
check('a row carries no link and no style of the formula\'s own into the page', !/href|javascript|onclick/i.test(await svg('\\href{javascript:alert(1)}{x} + \\style{color:red}{y}')) && !(await svg('\\text{<img src=x onerror=1>}')).includes('<img'));

// ---- the engine says what the stage wrote (markup/board.cpp)
const tutor = path.join(HERE, process.platform === 'win32' ? 'tutor.exe' : 'tutor');
const board = (text) => { const f = path.join(root, 'b.dan'); fs.writeFileSync(f, text); return JSON.parse(execFileSync(tutor, [f, '--board'], { encoding: 'utf8', timeout: 60000 })); };
if (!fs.existsSync(tutor)) console.log('skip what the engine says (no engine built)');
else {
  const lesson = `schema free
mark n param value=3 range=[0,9]
mark f tex tex="a = \\val{n}"
mark u dot teal label="u"
Say: "One."
morph f.tex -> "a = \\val{n} \\qquad \\textcolor{u}{b} = 2"
Say: "Two |now|."
@now morph n.value -> 5
Say: "Three."
hide f
Say: "Four."
scene "Again"
mark f tex tex="c = 1"
Say: "Five."
`;
  const b = board(lesson), [one, two] = b.cards;
  check('every state a formula held, with its values as they were and the sentence each came in',
    b.says === 5 && same(one.states, [st(0, 'a = 3'), st(1, 'a = 3 \\qquad \\textcolor{u}{b} = 2'), st(1, 'a = 5 \\qquad \\textcolor{u}{b} = 2', true), st(3, '')]), one.states);
  check('a new scene is a new card for a formula of the same name', b.cards.length === 2 && one.scene === 0 && two.scene === 1 && one.id === 'f' && two.id === 'f' && same(two.states, [st(4, 'c = 1')]), b.cards);
  check('a part written in a thing\'s name has that thing\'s colour', /^#[0-9a-f]{6}$/.test(one.colours.u || '') && one.ink === '', one);
  const many = board('schema free\neach k in 1..3: mark g{k} tex tex="x_{k} = {k}"\nSay: "All."\n');
  check('lines an each made are formulas like any other', same(many.cards.map((c) => c.states[0].tex), ['x_{1} = {1}', 'x_{2} = {2}', 'x_{3} = {3}']), many.cards);
  check('a lesson with no formula has an empty board', same(board('schema free\nmark a dot label="a"\nSay: "Hello."\n'), { says: 1, cards: [] }));
  // the engine and the player count spoken lines alike, or a row would play the wrong sentence
  const scripts = ['scripts', 'chat/examples', 'chat/openings'].flatMap((d) => fs.readdirSync(path.join(HERE, d)).filter((f) => f.endsWith('.dan')).map((f) => path.join(HERE, d, f)));
  const off = scripts.filter((f) => JSON.parse(execFileSync(tutor, [f, '--board'], { encoding: 'utf8', timeout: 60000 })).says !== sayCount(fs.readFileSync(f, 'utf8')));
  check(`the engine counts the sentences of every script as the player does (${scripts.length})`, off.length === 0, off.map((f) => path.basename(f)));
  // keeping the board changes nothing of the lesson
  const text = fs.readFileSync(path.join(HERE, 'scripts', 'derivative.dan'), 'utf8'), f = path.join(root, 'd.dan');
  fs.writeFileSync(f, text);
  const rb = execFileSync(tutor, [f, '--readback'], { encoding: 'utf8', timeout: 60000, stdio: ['ignore', 'pipe', 'ignore'] });
  check('a script reads back as it did', rb.includes('mark') && !rb.includes('"cards"'));
}

// ---- nobody waits for the engine (boards): asked for a board that is not read, the answer is there at once (the
// board the lesson had), it is read behind it, and of scripts asked for meanwhile only the newest is read
{
  const dir = path.join(root, 'boards'), slow = path.join(root, 'slow-engine.mjs'), told = [], ran = path.join(root, 'ran.txt');
  fs.writeFileSync(slow, `import fs from 'node:fs';
const [script] = process.argv.slice(2), text = fs.readFileSync(script, 'utf8'), wait = (ms) => new Promise((r) => setTimeout(r, ms));
fs.appendFileSync(${JSON.stringify(ran)}, text + '\\n');
if (text.includes('never')) await wait(30000);
await wait(400);
if (!text.includes('broken')) process.stdout.write(JSON.stringify({ says: 1, cards: [{ scene: 0, id: text, ink: '', colours: {}, states: [] }] }));
`);
  const until = async (there, ms) => { for (const t0 = Date.now(); !there() && Date.now() - t0 < ms;) await new Promise((r) => setTimeout(r, 50)); };
  const { ask } = boards({ dir, tutor: [process.execPath, slow], cwd: root, made: (tag) => told.push(tag), limit: 1500 });
  const t0 = Date.now(), first = ask({ text: 'one', spec: 'folio:day', tag: 'a' });
  check('a board that is not read is answered at once, with none', first === null && Date.now() - t0 < 200, [first, Date.now() - t0]);
  await until(() => fs.existsSync(ran), 6000); // the engine has begun on the first
  ask({ text: 'two', spec: 'folio:day', tag: 'a' }); ask({ text: 'three', spec: 'folio:day', tag: 'a' }); // the lesson grows while the first is read
  await until(() => told.length >= 2, 8000);
  const read = fs.readFileSync(ran, 'utf8').trim().split('\n');
  check('it is read behind the answer, and of what was asked meanwhile only the newest', same(read, ['one', 'three']) && same(told, ['a', 'a']), [read, told]);
  check('asked again, it is there', ask({ text: 'three', spec: 'folio:day', tag: 'a' })?.cards[0].id === 'three');
  const meanwhile = ask({ text: 'four', spec: 'folio:day', tag: 'a' });
  check('a lesson that has grown shows the board it had until the new one is read', meanwhile?.cards[0].id === 'three', meanwhile);
  check('another look is another reading', ask({ text: 'three', spec: 'folio:night', tag: 'b' }) === null);
  ask({ text: 'never', spec: 'folio:day', tag: 'stuck' }); ask({ text: 'broken', spec: 'folio:day', tag: 'bad' }); ask({ text: 'after', spec: 'folio:day', tag: 'c' });
  await until(() => told.includes('c'), 12000);
  check('an engine that does not end, or says nothing, is given up, and the next board is still read', told.includes('c') && !told.includes('stuck') && !told.includes('bad'), told);
  await until(() => fs.readdirSync(dir).every((f) => f.endsWith('.json')), 6000);
  check('and the scripts written for the engine are gone', fs.readdirSync(dir).every((f) => f.endsWith('.json')), fs.readdirSync(dir));
}

// ---- the page and the server have it
const web = fs.readFileSync(path.join(HERE, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(HERE, 'chat', 'server.mjs'), 'utf8');
check('the server reads a lesson\'s board as its text grows, serves it, and keeps what the learner did with it',
  /req\.method === 'GET' && url\.pathname === '\/api\/board'/.test(server) && /url\.pathname === '\/api\/board'\) return json\(res, boardKeep\(b\)\)/.test(server) &&
  /appendFileSync\(file\('turn\.dan'\), chunk\);[^\n]*\n\s*boardReport\(\);/.test(server) && server.includes("file('board.json')"));
check('nobody waits for the engine, and the page is told when a board is read', server.includes("broadcast({ t: 'board' })") && !/await boardReport\(/.test(server) && web.includes("if (e.t === 'board') return void loadBoard();"));
check('the board shows nothing the lesson has not said yet: how far it was heard is counted before an answer adds to it',
  /writtenTo\(\);[^\n]*\n\s*fs\.writeFileSync\(file\('turn\.dan'\), ''\)/.test(server) && server.includes('S.wrote = heardAll(lessonParts(turnFiles()))') && web.includes('r.spans[0][0] <= board.upTo'));
check('the stage says where the pointer goes and the page lights what the board keeps of it', fs.readFileSync(path.join(HERE, 'markup', 'finger.cpp'), 'utf8').includes('emit("point " + jsonStr(ref))') &&
  server.includes("broadcast({ t: 'point'") && web.includes("if (e.t === 'point') return boardLit(e.ref);") && web.includes("r.classList.add('lit')"));
check('the pane has the Board between the parts and the transcript, and the header a button that opens it',
  /id="tabParts" class="on">Parts<\/button><button type="button" id="tabBoard">Board<b id="boardN"><\/b><\/button><button type="button" id="tabTalk">Transcript/.test(web) &&
  web.includes('<div id="boardList" hidden></div>') && web.includes('id="boardBtn"') && web.includes("if (location.hash === '#board') $('#tabBoard').click();"));
check('a row plays the sentence that wrote it; a card is taken off, put back, kept on top',
  web.includes("press('to', { turn: Number(row.dataset.turn), say: Number(row.dataset.say) })") && ['remove', 'back', 'top', 'down'].every((d) => web.includes(d)) &&
  web.includes("post('/api/board', { do: what.dataset.do, card: card.dataset.card })"));
check('the page counts sentences as board.mjs does', web.includes('return 2 * through + (saidOut || p.state ===') && posOf(4, true) === 2 * 4 + 1);
const toClaude = server.slice(server.indexOf('const carried = '), server.indexOf('function contextFor') + 4000);
check('the tutor is never shown the board: nothing of it is in what a message carries or in the prompt',
  toClaude.length > 4000 && !/board/i.test(toClaude) && !/board\.mjs|board\.json|the Board/.test(fs.readFileSync(path.join(HERE, 'chat', 'system-prompt.mjs'), 'utf8') + fs.readFileSync(path.join(HERE, 'chat', 'prompt.md'), 'utf8')));
check('the header\'s button has its icon', fs.existsSync(path.join(HERE, 'chat', 'icons', 'sigma.svg')) && web.includes('data-ic="sigma"'));

fs.rmSync(root, { recursive: true, force: true });
console.log(failed ? `\n${failed} failed` : '\nall ok');
process.exit(failed ? 1 : 0);
