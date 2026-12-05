// A card (chat/cards.mjs): which tool of which part it is and the sentence the lesson comes back to, the one side
// lesson a card has, what that lesson is asked and told. And that the page has the cards and the server the route.
//   node tests/cards.mjs        (make test runs it)
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { cardOf, cardLesson, cardAsk, cardNote, backNote } from '../chat/cards.mjs';
import { lessonParts } from '../chat/player.mjs';

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const J = (o) => JSON.stringify(o);

const parts = lessonParts(['tool "Vectors"\nSay: "Take two arrows."\nSay: "Their dot product is a weighted sum."\ntool "The dot product"\nSay: "So it is 32."\n', 'tool "Nothing said here"\nmark a box\n']);
check('a card is its tool and the sentence it came up at', J(cardOf(parts, 1, 'The dot product')) === J({ name: 'The dot product', turn: 1, say: 1, line: 'Their dot product is a weighted sum.' }), cardOf(parts, 1, 'The dot product'));
check('found whatever the case, by the name as the tutor wrote it', cardOf(parts, '1', '  the DOT product ')?.name === 'The dot product');
check('a card written before the first sentence comes back to the first', cardOf(parts, 1, 'Vectors').say === 0 && cardOf(parts, 1, 'Vectors').line === 'Take two arrows.');
check('no such tool, no such part, or a part with nothing said: no card', cardOf(parts, 1, 'Matrices') === null && cardOf(parts, 9, 'Vectors') === null && cardOf(parts, 2, 'Nothing said here') === null && cardOf(parts, 1, '') === null);

const list = [{ id: 'a', from: null }, { id: 'b', from: { chat: 'lesson-1', turn: 1, say: 1, tool: 'The dot product' } }, { id: 'c', from: { chat: 'lesson-2', turn: 1, say: 0, tool: 'The dot product' } }];
check('a card has one side lesson: clicked again, it is that one', cardLesson(list, { chat: 'lesson-1', name: 'the dot product' })?.id === 'b');
check('the same tool in another lesson is another card', cardLesson(list, { chat: 'lesson-2', name: 'The dot product' })?.id === 'c' && cardLesson(list, { chat: 'lesson-3', name: 'The dot product' }) === null);
check('a tool with no side lesson yet has none', cardLesson(list, { chat: 'lesson-1', name: 'Vectors' }) === null);

check('the side lesson is asked for the tool by name', cardAsk('The dot product').includes('The dot product'));
const note = cardNote({ title: 'Why is ad − bc an area?', line: 'Their dot product is a weighted sum.', name: 'The dot product' });
check('its tutor is told where it was opened, and that the tool gets a lesson of its own', note.includes('"Why is ad − bc an area?"') && note.includes('"Their dot product is a weighted sum."') && note.includes('"The dot product"') && note.includes('a lesson of its own'), note);
check('and the lesson\'s tutor is told the learner has been away and is back', backNote({ tool: 'The dot product' }).includes('"The dot product"') && backNote({ tool: 'x' }).includes('come back'));

// the page and the server have it
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8');
check('the bar shows cards, and a click posts to a route the server has', page.includes('id="cards"') && page.includes("post('/api/card', { tool:") && /url\.pathname === '\/api\/card'/.test(server));
check('a side lesson has its way back, and the server knows it', page.includes('data-back') && page.includes("post('/api/card', { back: true })") && server.includes('leaveCard()'));
check('the answers a part ends on can be tapped', page.includes('id="answers"') && page.includes("send(a.textContent)"));
check('the card\'s icon is a file of the icon set', fs.existsSync(path.join(root, 'chat', 'icons', 'graduation-cap.svg')));

console.log(failed ? `${failed} FAILED` : 'cards: all ok');
process.exit(failed ? 1 : 0);
