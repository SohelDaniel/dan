// The chats as the sidebar's menu changes them (chat/chats.mjs): a new name, into a course and out, to the trash
// and back. And that the page has the menu and the server its route.
//   node tests/chats.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import * as chats from '../chat/chats.mjs';

const root = fs.mkdtempSync(path.join(os.tmpdir(), 'chats-test-'));
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

const make = (id, meta) => {
  fs.mkdirSync(path.join(root, id, 'turns'), { recursive: true });
  fs.writeFileSync(path.join(root, id, 'session.json'), JSON.stringify(meta));
  fs.writeFileSync(path.join(root, id, 'turns', '001.dan'), 'title "kept"\n');
};
make('20260101-100000', { sid: 'abc', turn: 3, title: 'explain bayes theorem to me like I am', updated: 100, sent: ['notes.pdf'], course: 'probability' });
make('20260102-100000', { sid: null, turn: 1, title: 'why is the sky blue', updated: 200 });
fs.mkdirSync(path.join(root, 'not-a-chat')); // a folder with no session.json

const ids = () => chats.list(root).map((s) => s.id).join();
check('chats are listed newest first, and only folders that are chats', ids() === '20260102-100000,20260101-100000', ids());
check('a chat says its title, its answers and its course', chats.list(root)[1].title.startsWith('explain bayes') && chats.list(root)[1].turns === 3 && chats.list(root)[1].course === 'probability', chats.list(root)[1]);

// a new name
const named = chats.rename(root, '20260101-100000', '  Bayes,\n in a   square  ');
check('a new name is kept on one line', named?.title === 'Bayes, in a square', named);
check('and nothing else of the chat changes: its place in the list, its conversation', named.updated === 100 && named.sid === 'abc' && named.turn === 3 && ids() === '20260102-100000,20260101-100000', named);
check('an empty name changes nothing', chats.rename(root, '20260101-100000', '   ') === null && chats.readMeta(root, '20260101-100000').title === 'Bayes, in a square');
check('a long name is cut', chats.rename(root, '20260102-100000', 'x'.repeat(500)).title.length === 120);
check('a chat that is not there has no name to change', chats.rename(root, 'nope', 'x') === null && chats.rename(root, '../' + path.basename(root), 'x') === null);

check('a name the learner gave is theirs from then on', named.named === true, named);

// what a chat is filed under: the subject the tutor's plan names
check('the plan names the subject, kept in lower case',
  chats.subjectOf('ask: why ; level: some\nsubject: Linear Algebra\nshape: one picture') === 'linear algebra', chats.subjectOf('subject: Linear Algebra'));
check('a few plain words: no punctuation, no line of prose', chats.cleanSubject('  C++ / systems!!  ') === 'c++ systems' && chats.cleanSubject('x'.repeat(90)).length === 40, chats.cleanSubject('  C++ / systems!!  '));
check('no subject line, or none, is no subject', chats.subjectOf('ask: fact') === '' && chats.subjectOf('subject: none') === '' && chats.subjectOf('subject:') === '' && chats.subjectOf(undefined) === '');
make('20260103-100000', { title: 'a', updated: 300, subject: 'probability' });
make('20260104-100000', { title: 'b', updated: 400, subject: 'linear algebra' });
make('20260105-100000', { title: 'c', updated: 500, subject: 'probability' });
check('a chat says its subject', chats.list(root)[0].subject === 'probability' && chats.list(root).at(-1).subject === '', chats.list(root));
check('the subjects in use, the one with the most chats first', chats.subjects(root).join() === 'probability,linear algebra', chats.subjects(root));
for (const id of ['20260103-100000', '20260104-100000', '20260105-100000']) fs.rmSync(path.join(root, id), { recursive: true });

// into a course, and out
const moved = chats.move(root, '20260101-100000', 'linear-algebra');
check('a chat moves to another course, and forgets which of the old course\'s files it was given', moved.course === 'linear-algebra' && moved.sent.length === 0, moved);
check('and out of every course', chats.move(root, '20260101-100000', null).course === undefined && chats.list(root)[1].course === null, chats.list(root)[1]);

// to the trash and back
check('deleting a chat moves its folder to the trash, whole', chats.trash(root, '20260101-100000') && !fs.existsSync(path.join(root, '20260101-100000')) &&
  fs.readFileSync(path.join(root, '.trash', '20260101-100000', 'turns', '001.dan'), 'utf8') === 'title "kept"\n');
check('it leaves the list and is in the trash\'s', ids() === '20260102-100000' && chats.listTrash(root).map((s) => s.id).join() === '20260101-100000', [ids(), chats.listTrash(root)]);
check('the trash is no chat', chats.readMeta(root, '.trash') === null && !chats.trash(root, '.trash') && !chats.rename(root, '.trash', 'x'));
check('a chat cannot be deleted twice', !chats.trash(root, '20260101-100000'));
check('it comes back as it was', chats.restore(root, '20260101-100000') && ids() === '20260102-100000,20260101-100000' && chats.readMeta(root, '20260101-100000').title === 'Bayes, in a square' && chats.listTrash(root).length === 0);
check('what is not in the trash cannot be brought back', !chats.restore(root, '20260101-100000') && !chats.restore(root, 'nope') && !chats.restore(root, ''));
make('.trash/20260102-100000', { title: 'an older one of the same id', updated: 1 });
check('nor over a chat that is there', !chats.restore(root, '20260102-100000') && chats.readMeta(root, '20260102-100000').title.startsWith('xxx'));

// the page and the server have it
const here = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const page = fs.readFileSync(path.join(here, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(here, 'chat', 'server.mjs'), 'utf8');
check('the server has the route the menu posts to', /url\.pathname === '\/api\/chat'/.test(server) && page.includes("post('/api/chat'"));
for (const what of ['rename', 'move', 'delete', 'restore'])
  check(`the menu can ${what}, and the server knows the word`, page.includes(`do: '${what}'`) && server.slice(server.indexOf('function chatMenu')).includes(`b.do === '${what}'`));
check('the menu\'s icon is a file of the icon set', fs.existsSync(path.join(here, 'chat', 'icons', 'ellipsis.svg')) && fs.existsSync(path.join(here, 'chat', 'icons', 'trash-2.svg')));

fs.rmSync(root, { recursive: true, force: true });
console.log(failed ? `${failed} FAILED` : 'chats: all ok');
process.exit(failed ? 1 : 0);
