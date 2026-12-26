// A whole lesson through the real server, on the system it runs on: the server started as a learner's is, the stage
// its child (hidden), one question asked, the answer written by the stand-in for Claude, played by the stage to its
// last sentence, a cover drawn, the lesson listed; then a lesson that came with the app is opened, played and asked about.
//   node tests/lesson.mjs     needs a window to draw in (a display that is awake; on Windows someone signed in at
//                             the desktop) and port 4792 free; takes half a minute
// Nothing of the learner's is read or written: the run's chats, settings, usage log and Claude's folder are in a
// scratch folder, and no sound is made.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawn, spawnSync, execFileSync } from 'node:child_process';
import { claudeStandIn } from './stand-in.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const WINDOWS = process.platform === 'win32';
const PORT = 4792, AT = `http://127.0.0.1:${PORT}`;
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
const get = async (route) => { try { return await fetch(AT + route, { signal: AbortSignal.timeout(4000) }); } catch { return null; } };
const info = async () => { const r = await get('/api/info'); return r && r.ok ? r.json() : null; };
const until = async (there, ms) => { for (const t0 = Date.now(); Date.now() - t0 < ms; await wait(250)) { const v = await there(); if (v) return v; } return null; };

const box = fs.mkdtempSync(path.join(os.tmpdir(), 'lesson-test-'));
const tutor = path.join(ROOT, WINDOWS ? 'tutor.exe' : 'tutor');
if (!fs.existsSync(tutor)) { console.log('FAIL there is no engine here: make'); process.exit(1); }
if (await info()) { console.log(`FAIL port ${PORT} is held: another test run?`); process.exit(1); }
// no window, no lesson: said, not failed (a machine nobody is signed in to, a display asleep)
const drawn = spawnSync(tutor, [path.join(ROOT, 'scripts', 'zoom.dan'), '--snapshot', path.join(box, 'c'), '--cover', '--mute'], { cwd: ROOT, stdio: 'ignore', timeout: 60000 });
if (drawn.status !== 0) { console.log(`skip a lesson through the server (no window to draw in: ${drawn.status})`); fs.rmSync(box, { recursive: true, force: true }); process.exit(0); }

fs.writeFileSync(path.join(box, 'reply.txt'), `\`\`\`plan
ask: a topic ; level: some
idea: a dot product is a weighted sum
subject: linear algebra
end: offer
\`\`\`
\`\`\`scene
title "How do two lists become one number?"
part "Pair by pair"
mark a array items=[1,2,3] label="a"
mark b array items=[4,5,6] label="b"
Say: "Here are two lists."
Say: "We multiply them pair by pair, and add up what we got."
mark s tex tex="1\\cdot 4 + 2\\cdot 5 + 3\\cdot 6 = 32"
Say: "Here it comes to 32."
mark w param value=6
Say: "Make the |last|last one twice as heavy, and the sum is {1*4 + 2*5 + 3*w}."
@last morph w.value -> 12 1s
\`\`\`
`);
const env = { ...process.env, ...claudeStandIn(path.join(box, 'bin')), TUTOR_DATA: path.join(box, 'data'), TUTOR_USAGE: path.join(box, 'usage'),
  TUTOR_CLAUDE_HOME: path.join(box, 'claude'), FAKE_SESSIONS: path.join(box, 'sessions.json'), FAKE_REPLY: path.join(box, 'reply.txt'), FAKE_HEARD: path.join(box, 'heard.txt'),
  TUTOR_TOUCH: '5,5,99999' }; // a test's hand resting in a corner: the stage's window is then hidden
delete env.INWORLD_API_KEY; // no voice is asked for
fs.mkdirSync(env.TUTOR_DATA, { recursive: true });
// the settings of somebody who is trying a change to the engine, and who once tried one that has since gone
fs.writeFileSync(path.join(env.TUTOR_DATA, 'settings.json'), JSON.stringify({ developer: { features: ['names', 'ahead', 'gone'] } }));
const log = fs.openSync(path.join(box, 'server.log'), 'w');
const server = spawn(process.execPath, [path.join(ROOT, 'chat', 'server.mjs'), '--port', String(PORT), '--mute', '--no-open', '--new'], { cwd: ROOT, env, stdio: ['ignore', log, log] });
// The server stops its stage when it is told to end. Windows has no such telling for a process without a console:
// there the two are ended together, as the app's window will end them.
const stop = () => { try { WINDOWS ? execFileSync('taskkill', ['/pid', String(server.pid), '/T', '/F'], { stdio: 'ignore' }) : server.kill('SIGTERM'); } catch {} };
const said = () => fs.readFileSync(path.join(box, 'server.log'), 'utf8').trim().split('\n').slice(-4).join(' | ');

try {
  const up = await until(info, 30000);
  check('the server starts and answers', !!up, said());
  if (!up) throw new Error('no server');
  check('a new chat opens on a question and its picture', !!up.opening?.ask, up.opening);

  // what the stage says, as a page hears it: the sentences with their numbers in, not as they were written
  const heard = [], listening = new AbortController();
  fetch(AT + '/api/events', { signal: listening.signal }).then(async (r) => {
    let kept = '';
    for await (const chunk of r.body.pipeThrough(new TextDecoderStream())) {
      const lines = (kept + chunk).split('\n');
      kept = lines.pop();
      for (const l of lines) if (l.startsWith('data: ')) { try { const e = JSON.parse(l.slice(6)); if (e.t === 'say') heard.push(e.text); } catch {} }
    }
  }).catch(() => {});
  const sent = await fetch(AT + '/api/send', { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ text: 'how do two lists become one number' }) });
  check('a question is taken', sent.ok, sent.status);
  // written, then played: the stage says where it is among the spoken lines, and "ended" after the last
  const done = await until(async () => { const i = await info(); return i && !i.busy && !i.speaking && i.player?.parts?.length === 1 && i.player.state === 'ended' && i.player.here ? i : null; }, 120000);
  const last = done || await info();
  check('the answer is written and the stage plays it to its last sentence', !!done, last && { busy: last.busy, speaking: last.speaking, player: last.player, log: said() });
  const part = last?.player?.parts?.[0];
  check('the lesson has its part, named, with its sentences', part && JSON.stringify(part).includes('Pair by pair') && JSON.stringify(part).includes('Here it comes to 32'), part);
  check('the chat is named after the question on its stage', last?.title === 'How do two lists become one number?', last?.title);
  check('what was said is in the transcript', JSON.stringify(last?.messages || []).includes('We multiply them pair by pair'), last?.messages?.length);
  // The question was asked the moment the server answered, while its stage was still starting: the stage is given the
  // lesson's lines once, however late it gets round to loading. And it has shown another script first (the opening):
  // a sentence still says the number its own lines make, here after the change its cue brings.
  listening.abort();
  const lesson = ['Here are two lists.', 'We multiply them pair by pair, and add up what we got.', 'Here it comes to 32.'];
  check('the stage says each sentence once, though it was still starting when the answer came', JSON.stringify(heard.slice(0, -1)) === JSON.stringify(lesson), heard);
  check('and a sentence says the number its own lines make, on a stage that showed an opening first', heard.at(-1) === 'Make the last one twice as heavy, and the sum is 50.', heard.at(-1));
  check('the stage holds the lesson: both lists and the formula', ['mark a array', 'mark b array', 'mark s tex'].every((l) => (last?.state || '').includes(l)), last?.state);
  const chat = path.join(env.TUTOR_DATA, 'sessions', last?.session || '');
  const stageLog = fs.existsSync(path.join(chat, 'stage.log')) ? fs.readFileSync(path.join(chat, 'stage.log'), 'utf8') : '';
  check('the stage refused no line and the formula was typeset', !/parse:|TeX renderer unavailable|tex:/.test(stageLog), stageLog.slice(-400));
  check('and nothing spoken is said to have no value', !/has no value/.test(stageLog + JSON.stringify(last?.issues || '')), (stageLog.match(/.*has no value.*/) || [])[0]);
  check('the stage plays with the features the settings ask for, and one it does not have is left out', /^features: names,ahead$/m.test(stageLog) && /no feature is called "gone" here/.test(stageLog), stageLog.slice(0, 300));
  check('the answer is kept as the lesson\'s first part', fs.existsSync(path.join(chat, 'turns', '001.dan')), fs.existsSync(chat) ? fs.readdirSync(chat) : chat);

  // a cover: answered at once, drawn behind the answer by a second engine, then there
  const first = await get(`/api/cover?chat=${last?.session}&turn=0`);
  check('a cover is answered at once, drawn or not', first && (first.status === 202 || first.status === 200), first?.status);
  const cover = await until(async () => { const r = await get(`/api/cover?chat=${last?.session}&turn=0`); return r && r.status === 200 ? Buffer.from(await r.arrayBuffer()) : null; }, 60000);
  check('and is then a picture the engine drew', !!cover && cover.subarray(1, 4).toString() === 'PNG' && cover.length > 5000, cover && cover.length);
  const page = await (await get('/api/lessons'))?.json();
  check('the Lessons page lists the lesson under its subject', JSON.stringify(page || {}).includes('How do two lists become one number?') && JSON.stringify(page || {}).includes('linear algebra'), page);
  const html = await (await get('/'))?.text();
  check('the page itself is served, with its icons in place', !!html && html.includes('id="canvas"') && !html.includes('"__ICONS__"'), html && html.length);
  check("and in this system's words", !!html && html.includes(WINDOWS ? 'Two lines in PowerShell, once.' : 'Two lines in Terminal, once.') && html.includes(WINDOWS ? 'this PC' : 'this Mac'));

  const calls = fs.existsSync(path.join(env.TUTOR_USAGE, 'calls.jsonl')) ? fs.readFileSync(path.join(env.TUTOR_USAGE, 'calls.jsonl'), 'utf8').trim().split('\n').map((l) => JSON.parse(l)) : [];
  check('the call is in the usage log, once, as an answer', calls.filter((c) => c.why === 'answer').length === 1, calls.map((c) => c.why));

  // ---- a lesson that came with the app (chat/starters.mjs): on the shelf with a cover, a chat once it is opened
  const post = async (route, body) => (await fetch(AT + route, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(body) })).json();
  const came = page?.starters || [];
  check('the Lessons page also lists the lessons that came with the app, none of them opened', came.length >= 10 && came[0].name === 'tour' && came.every((s) => s.title && s.parts >= 1), came.map((s) => s.name));
  const drawnCover = await until(async () => { const r = await get('/api/cover?chat=starter:standard-deviation&turn=0'); return r && r.status === 200 ? Buffer.from(await r.arrayBuffer()) : null; }, 90000);
  check('one has its cover before anybody opened it', !!drawnCover && drawnCover.subarray(1, 4).toString() === 'PNG' && drawnCover.length > 5000, drawnCover && drawnCover.length);
  const opened = await post('/api/starter', { name: 'standard-deviation' });
  check('a click makes it a chat of the learner\'s', opened.ok && !!opened.session && opened.session !== last?.session, opened);
  const playing = await until(async () => { const i = await info(); return i && i.session === opened.session && i.player?.parts?.length === 3 && i.player.here?.turn === 1 && i.player.state === 'playing' ? i : null; }, 30000);
  const now = playing || await info();
  check('which has its three parts and plays from the first', !!playing, now && { session: now.session, player: now.player && { parts: now.player.parts?.length, here: now.player.here, state: now.player.state }, log: said() });
  check('its transcript has what was asked and what the parts said', ['Explain what the standard deviation is.', 'how far from the average do your numbers usually land', 'Continue.'].every((t) => JSON.stringify(now?.messages || []).includes(t)), now?.messages?.length);
  const mine = path.join(env.TUTOR_DATA, 'sessions', opened.session || 'none'), has = (f) => fs.existsSync(path.join(mine, f));
  check('the chat holds the parts, the map and the stage as the lesson leaves it', ['turns/001.dan', 'turns/003.dan', 'map.md', 'session.json'].every(has) && has('state.dan') && /^mark \w+/m.test(fs.readFileSync(path.join(mine, 'state.dan'), 'utf8')), fs.existsSync(mine) ? fs.readdirSync(mine) : mine);
  const after = await (await get('/api/lessons'))?.json();
  check('it has left the shelf and is among the learner\'s own lessons, with a part to come', !!after && after.starters.length === came.length - 1 && !after.starters.some((s) => s.name === 'standard-deviation') &&
    JSON.stringify(after.top.go).includes('How far from the average do things usually land?'), after && { starters: after.starters.length, go: after.top.go.map((l) => l.title) });
  check('opened again it is the same chat, and a name that is no lesson\'s opens nothing', (await post('/api/starter', { name: 'standard-deviation' })).session === opened.session && (await post('/api/starter', { name: '../tour' })).error === 'unknown');
  // the tutor did not give this lesson: with the first thing asked in it, it is told what the lesson said
  await post('/api/player', { do: 'pause' });
  await post('/api/send', { text: 'Continue.' });
  const answered = await until(async () => { const i = await info(); return i && i.session === opened.session && !i.busy && i.player?.parts?.length === 4 ? i : null; }, 120000);
  const toldClaude = fs.existsSync(env.FAKE_HEARD) ? fs.readFileSync(env.FAKE_HEARD, 'utf8').split('\u0000').map((t) => t.trim()).filter(Boolean) : [];
  check('a question asked in it is answered as its next part', !!answered, (await info())?.player?.parts?.length);
  check('and with it the tutor is told what the lesson said', toldClaude.length === 2 && !toldClaude[0].includes('<lesson_so_far>') && toldClaude[1].includes('<lesson_so_far>') &&
    toldClaude[1].includes('Asked: Explain what the standard deviation is.') && toldClaude[1].includes('Part 3:') && toldClaude[1].endsWith('Learner: Continue.'), toldClaude.map((t) => t.slice(0, 300)));
  const kept = has('session.json') ? JSON.parse(fs.readFileSync(path.join(mine, 'session.json'), 'utf8')) : {};
  check('the chat, now with a conversation of its own, is still that lesson\'s', kept.starter === 'standard-deviation' && !!kept.sid && kept.turn === 4 && has('turns/004.dan'), kept);
} catch (e) { if (e.message !== 'no server') { failed++; console.log('FAIL the run itself:', e.message); } }

stop();
const gone = await until(async () => !(await info()), 10000);
check('the server stops, and frees its port', !!gone);
await wait(500);
try { fs.rmSync(box, { recursive: true, force: true }); } catch {} // (Windows keeps a file a moment after its process has gone)
console.log(failed ? `${failed} FAILED` : 'a lesson through the server: all ok');
process.exit(failed ? 1 : 0);
