// "Explain again" (chat/aside.mjs): where a lesson is cut, what the side explanation is asked, the script the stage
// plays, what a press of the bar means meanwhile, and the call itself over tests/fake-claude.mjs. And that the
// page has the button and the server its route.
//   node tests/aside.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'aside-test-'));
fs.copyFileSync(path.join(HERE, 'fake-claude.mjs'), path.join(scratch, 'claude'));
fs.chmodSync(path.join(scratch, 'claude'), 0o755);
process.env.PATH = scratch + path.delimiter + process.env.PATH;
process.env.FAKE_SESSIONS = path.join(scratch, 'sessions.json');
process.env.TUTOR_USAGE = path.join(scratch, 'usage'); // not the learner's calls
process.env.TUTOR_CLAUDE_HOME = path.join(scratch, 'home');
process.env.FAKE_REPLY_AGAIN = path.join(scratch, 'again.txt'); // what the stand-in answers an "Explain again" with (the environment is read as claude.mjs loads)
const { cutAt, askText, thingText, aboutOf, asideFile, asidePress, asideNote, writeAside, EFFORT } = await import('../chat/aside.mjs');
const { lessonParts } = await import('../chat/player.mjs');
const usage = await import('../chat/usage.mjs');

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- where the lesson is cut
const parts = lessonParts(['title "Why?"\nSay: "One."\nSay: "Two."\nSay: "Three."\n', 'mark a box\n', 'Say: "Four."\nSay: "Five."\n']);
check('while a sentence is said, the lesson is cut at it', JSON.stringify(cutAt({ parts, here: { turn: 1, say: 1 }, state: 'playing' })) === '{"turn":1,"say":1,"ended":false}', cutAt({ parts, here: { turn: 1, say: 1 }, state: 'playing' }));
check('paused, the same', cutAt({ parts, here: { turn: 3, say: 0 }, state: 'paused' }).say === 0 && !cutAt({ parts, here: { turn: 3, say: 0 }, state: 'paused' }).ended);
check('before a part\'s first sentence, at its first', cutAt({ parts, here: { turn: 1, say: -1 }, state: 'playing' }).say === 0);
check('a part heard to its end is cut at its last sentence, and said to have ended', JSON.stringify(cutAt({ parts, here: { turn: 1, say: 2 }, state: 'ended' })) === '{"turn":1,"say":2,"ended":true}');
check('with nothing on the stage (a chat just opened), the last sentence of the lesson', JSON.stringify(cutAt({ parts, here: null, state: 'ended' })) === '{"turn":3,"say":1,"ended":true}', cutAt({ parts, here: null, state: 'ended' }));
check('a part with nothing said in it is no place to cut', cutAt({ parts, here: { turn: 2, say: -1 }, state: 'ended' }).turn === 3);
check('and a lesson with nothing said has none', cutAt({ parts: lessonParts(['mark a box\n']), here: null, state: 'ended' }) === null && cutAt({ parts: [], here: null, state: 'ended' }) === null);

// ---- what is asked
const stage = 'mark a box label="six"\nmark b box\n';
let t = askText({ line: 'So the two cancel.', before: 'Look at the left side.', stage });
check('the fork is told the sentence, the one before it, and the stage', t.includes('"So the two cancel."') && t.includes('"Look at the left side."') && t.includes('mark a box label="six"') && t.startsWith('<again>'), t);
check('with nothing asked, it is told to take the step as what did not land', t.includes('the step this sentence makes did not land') && !t.includes('They ask'), t);
t = askText({ line: 'So the two cancel.', before: 'Look.', question: 'why do they cancel?', tried: ['Take two apples.', 'Give two away.'], stage });
check('what the learner asked goes with it, and what was already tried', t.includes('They ask: "why do they cancel?"') && t.includes('"Take two apples. Give two away."') && t.includes('not enough'), t);
t = askText({ line: 'And that is the rule.', before: 'x', ended: true, stage });
check('after a whole part it is the part\'s hard step, and no "sentence before"', t.includes('heard this part to its end') && t.includes('the one hard step of this part') && !t.includes('The sentence before'), t);
check('it is asked for another way, from this stage, with a name, and no question at the end',
  ['Another way', 'continues from this stage', 'part "…"', 'At most five Say lines', 'no question'].every((w) => t.includes(w)), t);
// a thing the learner clicked on the stage (2026-12-06): the question is about that thing, named as the markup names it
const u = { ref: 'u', name: 'u', what: 'a vector' };
check('a thing is told by its id, and by what the stage calls it', thingText(u) === '`u` (shown as "u", a vector)' && thingText({ ref: 'eq', name: '', what: 'a formula' }) === '`eq` (a formula)' && thingText({ ref: 'x' }) === '`x`');
check('the learner is told of it by its name on the stage, with which cell; a thing with no name by what it is',
  aboutOf(u) === 'u' && aboutOf({ name: 'b', what: 'cell 2' }) === 'b, cell 2' && aboutOf({ name: '', what: 'a formula' }) === 'this formula' && aboutOf({ name: '', what: 'an arrow from A to B' }) === 'this arrow from A to B');
t = askText({ line: 'So the two cancel.', before: 'Look.', thing: u, question: 'why is it this long?', stage });
check('asked about a thing: the fork is told which, what was asked of it, and to point at it',
  t.includes('clicked a thing on the stage') && t.includes('The thing is `u` (shown as "u", a vector).') && t.includes('They ask about it: "why is it this long?"') && t.includes('`[u]`') && !t.includes('pressed "Explain again"'), t);
t = askText({ line: 'So the two cancel.', thing: u, stage });
check('a thing clicked with nothing asked: what it is and what it is doing here', t.includes('say what it is and what it is doing in this step') && !t.includes('They ask'), t);
check('and without a thing nothing of that is said', !askText({ line: 'x', stage }).includes('thing on the stage'));

// ---- the script the stage plays
const f = asideFile(stage, '\npart "Two apples"\nSay: "Take two apples."\n');
check('the stage\'s script is the picture as it stood, then the explanation', f.text.startsWith(stage) && f.text.endsWith('Say: "Take two apples."\n'), f.text);
check('and the line the explanation starts at is told, counted from 1', f.text.split('\n')[f.line - 1] === 'part "Two apples"', [f.line, f.text.split('\n')]);

// ---- the bar meanwhile
const J = (o) => JSON.stringify(o);
check('while it is written, Play gives up on it and the lesson goes on', J(asidePress('play', { state: 'asking' })) === '{"leave":"back"}' && J(asidePress('pause', { state: 'asking' })) === '{}' && J(asidePress('back', { state: 'asking' })) === '{}');
check('while it plays, pause, play and forward are the explanation\'s', ['pause', 'play', 'forward'].every((w) => J(asidePress(w, { state: 'playing' }, 1)) === `{"line":"#!${w}"}`));
check('back goes a sentence back in it, and from its first sentence to that sentence\'s start', J(asidePress('back', { state: 'playing' }, 2)) === '{"line":"#!back"}' && J(asidePress('back', { state: 'playing' }, 0)) === '{"line":"#!say 0"}' && J(asidePress('back', { state: 'playing' }, -1)) === '{"line":"#!say 0"}');
check('"Back to the lesson" leaves it for the sentence it was cut at', J(asidePress('leave', { state: 'playing' }, 1)) === '{"leave":"back"}' && J(asidePress('leave', { state: 'asking' })) === '{"leave":"back"}');
check('a line chosen on the timeline leaves it, and is the lesson\'s press', J(asidePress('to', { state: 'playing' }, 1)) === '{"leave":"to"}' && J(asidePress('to', { state: 'asking' })) === '{"leave":"to"}');
const note = asideNote({ line: 'So the two cancel.', question: 'why?', spoken: ['Take two apples.', 'Give two away.'] });
check('the lesson\'s tutor is told what was explained again, and how', note.includes('"So the two cancel."') && note.includes('asked "why?"') && note.includes('Take two apples. Give two away.'), note);

// ---- the call, over the stand-in
const chatDir = path.join(scratch, 'chat'), dir = path.join(chatDir, 'asides', '01');
fs.mkdirSync(dir, { recursive: true });
fs.writeFileSync(path.join(dir, 'stage.txt'), stage);
fs.writeFileSync(process.env.FAKE_SESSIONS, JSON.stringify({ lesson: 4 }));
fs.writeFileSync(process.env.FAKE_REPLY_AGAIN, '```plan\nask: again\n```\n```scene\npart "Again: two apples"\nmark a label="two"\nSay: "Take [a]two apples."\nSay: "Give two away, and none are left."\n```\n');
const chat = { id: 'chat-1', dir: chatDir, sid: 'lesson', home: 'shared' };
let asked = '';
const made = await writeAside({ chat, dir, system: 'SYSTEM', model: 'opus', text: (s) => (asked = askText({ line: 'So the two cancel.', stage: s })) });
check('the explanation comes back as a script for the stage, with its name and its words',
  made.file === path.join(dir, 'aside.dan') && made.name === 'two apples' && J(made.spoken) === '["Take two apples.","Give two away, and none are left."]', made);
const script = fs.readFileSync(path.join(dir, 'aside.dan'), 'utf8');
check('the script starts from the stage as it was captured', script.startsWith(stage) && script.split('\n')[made.line - 1] === 'part "Again: two apples"' && asked.includes('mark b box'), script);
const sessions = JSON.parse(fs.readFileSync(process.env.FAKE_SESSIONS, 'utf8'));
check('it was a fork: the lesson\'s conversation is as it was, and the answer is in one of its own', sessions.lesson === 4 && Object.keys(sessions).length === 2 && Object.values(sessions).includes(5), sessions);
await new Promise((r) => setTimeout(r, 50));
const line = usage.read().pop();
check('the call is in the usage log as what it was for, with quick thinking', line?.why === 'again' && line.chat === 'chat-1' && line.effort === EFFORT && EFFORT === 'low', line);
check('what came back is kept beside it', fs.readFileSync(path.join(dir, 'reply.txt'), 'utf8').includes('two apples'));
fs.writeFileSync(process.env.FAKE_REPLY_AGAIN, '```plan\nask: again\n```\nI would rather talk about it.\n');
const none = await writeAside({ chat, dir, system: 'SYSTEM', model: 'opus', text: () => '<again>x' });
check('an answer with nothing said in it is no explanation', !!none.error && !none.file, none);
const fresh = await writeAside({ chat: { id: 'chat-2', dir: chatDir, sid: null, home: 'shared' }, dir, system: 'SYSTEM', model: 'opus', text: () => '<other>x' });
check('a chat with no conversation yet is answered from the frame and the question alone', fresh.spoken?.length === 1, fresh);

// ---- the page and the server have it
const root = path.resolve(HERE, '..');
const page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8');
check('the bar has the button, and it posts to a route the server has', page.includes('id="pAgain"') && page.includes("post('/api/again')") && /url\.pathname === '\/api\/again'/.test(server));
check('its icon is a file of the icon set', fs.existsSync(path.join(root, 'chat', 'icons', 'circle-help.svg')));
check('the way back is a press the server knows', page.includes("press('leave')") && server.includes('asidePress('));
check('a thing clicked on the stage is asked about through the same call, and the stage is told to let go of it',
  /explainAgain\(String\(b\.text \|\| ''\), b\.thing \? touched : null\)/.test(server) && server.includes("stageSend('#!touch drop')") && /askText\(\{[^}]*thing,/.test(server) &&
  page.includes("post('/api/again', { text: t.replace(/^\\?\\s*/, ''), thing: true })"));
check('the old second window is gone', !fs.existsSync(path.join(root, 'chat', 'explain.mjs')) && !server.includes('explain.mjs') && !page.includes('/api/explain'));

fs.rmSync(scratch, { recursive: true, force: true });
console.log(failed ? `${failed} FAILED` : 'aside: all ok');
process.exit(failed ? 1 : 0);
