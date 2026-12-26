// tutor chat: the stage is the conversation. You type (on the stage window, or in the browser
// console); Claude answers by speaking and drawing on the stage. The browser shows a live transcript.
// Separate from the engine: it drives `tutor --stdin` and listens to its "@ev" events.
//
//   node chat/server.mjs [--prompt F] [--examples DIR|none] [--toolbox F|none] [--port 4747] [--mute] [--voice Harry] [--rate 0.95] [--speed 1.5] [--model sonnet] [--effort low] [--new] [--no-open]
//
// A turn:
//   Claude (one persistent `claude -p` process per chat, no tools) answers with a hidden ```plan,
//   a ```scene, and optionally a ```memory block. Scene lines go to the stage while Claude is still
//   writing, one beat (a Say and the lines after it) at a time; the opening picture goes with the first. The engine
//   reports what it says word by word; the server relays that to the browser (SSE) as the transcript.
//   Typing while it speaks interrupts: the stage fast-forwards, and Claude is told what was heard.
//
// Memory, three layers:
//   sessions/<id>/messages.jsonl   the transcript (the page reloads it; survives restarts)
//   sessions/<id>/session.json     Claude's session id, so the conversation resumes with context
//   memory/learner.md              how Claude has learned to teach this learner, kept across chats
//
// What the learner chose (the voice, the look, how fast a lesson plays) is kept in chat/settings.json; flags win. The model is
// not chosen there (chat/settings.mjs).
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { systemFromArgs } from './system-prompt.mjs';
import { runPython, substitute, blockHeader } from './compute.mjs';
import { beats } from './beats.mjs';
import * as courses from './courses.mjs';
import { pageTheme, stageSpec, lookOf, modeOf, schemeOf } from './theme.mjs';
import { cutAt, askText, aboutOf, writeAside, asidePress, asideNote } from './aside.mjs';
import { cardOf, cardLesson, cardAsk, cardNote, backNote } from './cards.mjs';
import { GO_ON, METER_HIGH, nextWanted, aheadNote, fits, playedNote, guard } from './ahead.mjs';
import { turnsOf, lessonOf, page as lessonsPage } from './lessons.mjs';
import { starters, untaken, tile as starterTile, chatFiles as starterFiles, note as starterNote } from './starters.mjs';
import { covers } from './covers.mjs';
import { boards, boardOf, laidOut, keep, KEPT, posOf, throughOf, heardAll } from './board.mjs';
import { svg as texSvg } from './tex.mjs';
import { openings, pick, named } from './opening.mjs';
import { kindOf, looksLikeText, blocksFor, label } from './ingest.mjs';
import { CLEAN_ENV, claudeArgs, chatHome, ask as askOnce, startError, savedSession, lostSession, failure, modelHelp, signedIn, CLAUDE_INSTALL, claude as claudeRun, claudeAt, signInLine } from './claude.mjs';
import { readVoiceKey, saveVoiceKey, VOICES_URL } from './voice-key.mjs';
import { hear, termsOf, MAX_BYTES } from './hear.mjs';
import { readSettings, writeSettings, choices, modelOf, speedOf } from './settings.mjs';
import { lessonParts, lessonTitle, placeOf, lineOn, press, spokenText, bornPlace } from './player.mjs';
import * as usage from './usage.mjs';
import * as chats from './chats.mjs';
import { WORK, ENGINE, INSTALLED, VERSION, kept, work } from './paths.mjs';
import { featuresOf, inEnvironment, stageLines, VARIABLE as FEATURE_VARIABLE } from './features.mjs';
import { count as countUse } from './count.mjs';
import { WINDOWS, whereIs, open as openInSystem, reveal, portHolders, videosHome, pageFor, spawn, spawnSeen } from './system.mjs';
import * as update from './update.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url)); // the server's own files: the page, the icons, the openings
const TUTOR = ENGINE;
const LIBRARY = kept('library');
const SESSIONS = kept('sessions');
const STARTERS = starters(path.join(HERE, 'starters')); // the lessons that come with the app (chat/starters.mjs)
const aboutStarter = (name) => { const s = STARTERS.find((x) => x.name === name); return s ? starterNote(s) : ''; };
const MEMORY_DIR = kept('memory');
const MEMORY = path.join(MEMORY_DIR, 'learner.md');
const SETTINGS = kept('settings.json');

const argv = process.argv.slice(2);
const flag = (name, def) => { const i = argv.indexOf(name); return i >= 0 ? argv[i + 1] : def; };
const saved = readSettings(SETTINGS);
// changes to the engine that are still being proven, asked for by whoever is trying them ("developer": { "features" })
const FEATURES = featuresOf(saved);
if (FEATURES.length) process.env[FEATURE_VARIABLE] = inEnvironment(process.env, FEATURES); // for every engine started from here
const PORT = Number(flag('--port', 4747));
let voiceOff = saved.mute === true; // the voice turned off in Settings; --mute silences one run and is not kept
let mute = voiceOff || argv.includes('--mute');
const APP = argv.includes('--app'); // started by the app (tutor --app): its window holds the stage, reached over descriptors 3, 4, 5
let voice = flag('--voice', saved.voice || process.env.TUTOR_VOICE || ''); // an Inworld voice id; empty: the engine's default
const rate = Number(flag('--rate', 0.95)); // how fast the voice is asked to speak (0.5 .. 1.5): the author's pace, and not a choice
let speed = speedOf(flag('--speed', saved.speed)); // how fast a lesson is played: the button under the stage
const { model: defaultModel, effort: defaultEffort } = modelOf(saved, flag); // one tutor, not a choice in Settings
// The look (chat/theme.mjs): which one, and which of its two versions: the one chosen in Settings, or the Mac's
// (mac: its appearance as the page last reported it, kept as `scheme` in the file).
let look = lookOf(saved.look), mode = modeOf(saved.mode), mac = saved.scheme === 'day' ? 'day' : 'night';
const scheme = () => schemeOf(mode, mac);
// A day of use is counted (chat/count.mjs) unless the learner said no in Settings, and not before the page has
// told them that it is (`told`: a note shown once, kept).
let counting = saved.count !== false, told = saved.countTold === true;
const used = () => countUse({ installed: INSTALLED, version: VERSION, system: WINDOWS ? 'windows' : 'mac', on: counting && told, stamp: work('.tutor_cache', 'used') });
// A choice made in Settings takes effect and is kept at once (chat/settings.mjs).
function choose(b) {
  const c = choices(b);
  if ('mute' in c) mute = voiceOff = c.mute;
  if ('voice' in c) voice = c.voice;
  if (c.speed) speed = c.speed;
  if (c.look) look = lookOf(c.look);
  if (c.mode) mode = c.mode;
  if (c.scheme) mac = c.scheme;
  if ('count' in c) counting = c.count;
  if (c.told) told = true;
  writeSettings(SETTINGS, { voice, speed, mute: voiceOff, look, mode, scheme: mac, ...(counting ? {} : { count: false }), ...(told ? { countTold: true } : {}), ...(saved.developer ? { developer: saved.developer } : {}) });
}
// what a stage (the lesson's, a video's) is told about the voice and the look
const voiceArgs = () => [...(mute ? ['--mute'] : []), ...(voice ? ['--voice-id', voice] : []), ...(rate !== 1 ? ['--rate', String(rate)] : [])];
const stageArgs = () => [...voiceArgs(), '--theme', stageSpec(look, scheme())];

if (!fs.existsSync(TUTOR)) { console.error(`no ${TUTOR}: run make first`); process.exit(1); }
if (process.env.ANTHROPIC_API_KEY)
  console.warn('warning: ANTHROPIC_API_KEY is set, so claude will bill the API instead of your subscription');
for (const d of [LIBRARY, SESSIONS, MEMORY_DIR]) fs.mkdirSync(d, { recursive: true });
if (!fs.existsSync(MEMORY)) fs.writeFileSync(MEMORY, '# Learner\n\n(Nothing yet.)\n');

// A fixed system prompt (so it caches): the protocol, worked examples, the toolbox and the language reference
// (chat/system-prompt.mjs; --prompt, --examples, --toolbox for experiments)
const SYSTEM = systemFromArgs(argv);
const PROMPT_ID = usage.keepPrompt(SYSTEM); // each answer's line in the usage log names the prompt that made it
const libraryNames = () => fs.readdirSync(LIBRARY).filter((f) => /\.(dan|txt)$/.test(f)).map((f) => f.slice(0, -4));
const libraryFile = (n) => ['.dan', '.txt'].map((e) => path.join(LIBRARY, n + e)).find((f) => fs.existsSync(f)) || path.join(LIBRARY, n + '.dan');

// ------------------------------------------------------------ live events to every open page (SSE)
const clients = new Set();
function broadcast(e) {
  const line = `data: ${JSON.stringify(e)}\n\n`;
  for (const res of clients) res.write(line);
}

// ------------------------------------------------------------ sessions
let S; // { id, dir, sid, turn, title, lints, busy, memSent, pending, cut, note }
// the markup's files end in .dan; chats from before the name keep their .txt files, so a name is mapped per chat
const extOf = (dir) => (fs.existsSync(path.join(dir, 'state.txt')) ? '.txt' : '.dan');
const file = (n) => path.join(S.dir, n.endsWith('.dan') ? n.slice(0, -4) + extOf(S.dir) : n);
const read = (n) => { try { return fs.readFileSync(file(n), 'utf8'); } catch { return ''; } };
const saveMeta = () => fs.writeFileSync(file('session.json'),
  JSON.stringify({ sid: S.sid, home: S.home || undefined, turn: S.turn, title: S.title, named: S.named || undefined, subject: S.subject || undefined,
    from: S.from || undefined, starter: S.starter || undefined, lints: S.lints, course: S.course || undefined, sent: S.sent, updated: Date.now() }, null, 1));
const logMsg = (m) => fs.appendFileSync(file('messages.jsonl'), JSON.stringify({ ...m, ts: Date.now() }) + '\n');
const sessionOf = (dir, meta) => ({ id: path.basename(dir), dir, sid: meta.sid || null, turn: meta.turn || 0,
  // where Claude Code keeps this chat's conversation (claude.mjs): the shared folder, or for a chat whose
  // conversation began before there was one, the chat's own
  home: meta.home || (meta.sid ? '' : 'shared'),
  title: meta.title || '', named: !!meta.named, // named: the learner gave the title; else it is the lesson's own, once it has one
  subject: meta.subject || '', // the field the lesson belongs to, as the tutor's plan said (the library files by it)
  from: meta.from || null, // a card's side lesson: the lesson and the sentence it was opened at ({ chat, turn, say, tool })
  starter: meta.starter || '', // a lesson that came with the app, opened (chat/starters.mjs)
  lints: meta.lints || [], busy: false, memSent: null, pending: null, cut: false, note: '', learnerSet: {},
  wrote: null, // how far the stage has written this lesson as the learner heard it, for the board (`writtenTo`): null until asked
  course: courses.course(meta.course) ? meta.course : null, // the course this chat belongs to, if any
  sent: meta.sent || [] }); // course files this chat's Claude has already been given

// `name`: a chat made for one thing (a card's side lesson) opens on that thing's name, not on an opening
// a new chat's folder name: the moment it was made
function freshId() {
  let id = new Date().toISOString().replace(/[-:]/g, '').replace('T', '-').slice(0, 15);
  for (let n = 2; fs.existsSync(path.join(SESSIONS, id)); n++) id = id.slice(0, 15) + '-' + n; // two in one second
  return id;
}
function newSession(course = null, name = '') {
  const dir = path.join(SESSIONS, freshId());
  fs.mkdirSync(path.join(dir, 'turns'), { recursive: true });
  for (const f of ['state.dan', 'turn.dan', 'messages.jsonl']) fs.writeFileSync(path.join(dir, f), '');
  switchTo(sessionOf(dir, { course }));
  saveMeta();
  if (name) loadStage(named(name)); else showOpening();
}

// sessions from the first version of this server had no session.json (and no transcript): adopt them
function adopt(dir) {
  if (fs.existsSync(path.join(dir, 'session.json')) || !fs.existsSync(path.join(dir, 'state' + extOf(dir)))) return;
  const turns = fs.existsSync(path.join(dir, 'turns')) ? fs.readdirSync(path.join(dir, 'turns')).length : 0;
  const title = (fs.readFileSync(path.join(dir, 'state' + extOf(dir)), 'utf8').match(/^title "([^"]*)"/m) || [])[1] || 'Earlier chat';
  fs.writeFileSync(path.join(dir, 'session.json'),
    JSON.stringify({ sid: null, turn: turns, title, updated: fs.statSync(path.join(dir, 'state' + extOf(dir))).mtimeMs }, null, 1));
  if (!fs.existsSync(path.join(dir, 'messages.jsonl'))) fs.writeFileSync(path.join(dir, 'messages.jsonl'), '');
}

function openSession(id) {
  const dir = path.join(SESSIONS, path.basename(id));
  adopt(dir);
  if (!fs.existsSync(path.join(dir, 'session.json'))) return false;
  switchTo(sessionOf(dir, JSON.parse(fs.readFileSync(path.join(dir, 'session.json'), 'utf8'))));
  const state = read('state.dan');
  if (state.trim()) loadStage(state); else showOpening();
  return true;
}

function switchTo(next) {
  stopClaude();
  aside = null; // a side explanation is the open chat's: it is not waited for from another
  S = next;
  speech.lastText = ''; // what was last said was said in another chat: a question it ended on is not this chat's to answer
  broadcast({ t: 'opened', session: S.id }); // every page shows the chat that is open, whoever opened it (another page, the MCP tools)
  // warm: the first message doesn't wait for start-up. With the thinking level: started without it, the warm one
  // never matched the first turn's and was thrown away every time
  claude = startClaude(defaultModel, defaultEffort);
}

function listSessions() {
  for (const d of fs.readdirSync(SESSIONS)) if (!d.startsWith('.')) adopt(path.join(SESSIONS, d));
  return chats.list(SESSIONS);
}
// The sidebar's menu on a chat: a new name, into a course or out of one, to the trash and back (chat/chats.mjs).
// The open chat is this server's: what changes on disk changes in S too, and a chat is not deleted from under
// its own answer. Deleting the open chat opens the newest of the others, or a new one.
function chatMenu(b) {
  const id = path.basename(String(b.id || '')), open = id === S.id;
  if (b.do === 'rename') {
    const m = chats.rename(SESSIONS, id, b.title);
    if (m && open) { S.title = m.title; S.named = true; }
    return { ok: !!m };
  }
  if (b.do === 'move') {
    const m = chats.move(SESSIONS, id, courses.course(b.course) ? b.course : null);
    if (m && open) { S.course = m.course || null; S.sent = []; broadcast({ t: 'map', ...mapInfo() }); }
    return { ok: !!m };
  }
  if (b.do === 'delete') {
    if (open && (S.busy || speech.speaking)) return { error: 'busy' };
    dropAhead(id);
    if (open) { const next = chats.list(SESSIONS).find((s) => s.id !== id); if (next) openSession(next.id); else newSession(); }
    return { ok: chats.trash(SESSIONS, id) };
  }
  if (b.do === 'restore') return { ok: chats.restore(SESSIONS, id) };
  return { error: 'unknown' };
}

// ------------------------------------------------------------ the stage (tutor --stdin) and what it says
let stage = null;
const speech = { lines: [], current: null, speaking: false, lastText: '' }; // what the learner has heard this turn
// Which spoken lines are heard for the first time: those of an answer as it is given. A line the stage was loaded
// with, or goes back to, is said again, and the transcript does not write it down twice.
const firstTime = { left: 0, seen: new Set() }; // left: lines given to the stage and not yet said; seen: the stage's own numbers for those said
// the player's bar: the parts (answers, by number) whose spoken lines the stage holds, in order, and what the stage
// last said of where it is among them
let onStage = [];
let stagePlace = { at: -1, state: 'ended' };
let stageLints = []; // what the stage itself reported while playing (a scale that moved under the learner): the check, which sees the whole text, cannot
const stageAlive = () => stage && stage.exitCode === null && !stage.killed;
function stageSend(line) {
  if (process.env.TUTOR_DEBUG) console.log('stage<', stageAlive(), line);
  if (stageAlive()) stage.stdin.write(line + '\n');
}
// what the stage is told about the voice when it is not started for it (the app's stage is there for good)
const voiceLine = () => `#!voice-set ${mute ? 'off' : 'on'} ${rate}${voice ? ' ' + voice : ''}`;
// the app's stage: this process's parent. Its lines go out on 3, its events come in on 4, its diagnostics on 5
function attachStage() {
  const gone = () => quit(); // the app closed: nothing is left to talk to
  stage = { exitCode: null, killed: false, kill() {}, stdin: fs.createWriteStream(null, { fd: 3 }),
    stdout: fs.createReadStream(null, { fd: 4 }), stderr: fs.createReadStream(null, { fd: 5 }) };
  stage.stdout.on('end', gone);
  stage.stdout.on('error', gone);
  stage.stderr.on('error', () => {});
  wireStage();
  stageSend(voiceLine());
  stageSend('#!speed ' + speed);
  stageSend('#!theme ' + stageSpec(look, scheme()));
  for (const line of stageLines(FEATURES)) stageSend(line); // this stage was running before the server was
}
// The speed button under the stage: kept, and the lesson plays at it from this moment (a video is still made at 1).
function setSpeed(b) {
  const c = choices({ speed: b.speed });
  if (!c.speed) return { error: 'no such speed' };
  choose(c);
  stageSend('#!speed ' + speed);
  broadcast({ t: 'speed', speed });
  return { ok: true, speed };
}
// A look or its version changed: it is kept, and the stage wears it from its next frame (nothing is restarted).
// The desktop's look is written afresh each time it is asked for, so a change of the desktop's theme arrives too.
let worn = '';
function wear(b) {
  const c = choices(b);
  if ((c.look && lookOf(c.look) !== look) || (c.mode && c.mode !== mode) || (c.scheme && c.scheme !== mac)) choose(c);
  const spec = stageSpec(look, scheme()), now = path.isAbsolute(spec) ? fs.readFileSync(spec, 'utf8') : spec; // a file: the desktop's look, by what it says
  if (now !== worn && stageAlive()) { worn = now; stageSend('#!theme ' + spec); }
}
// What the stage is given to load is a copy that nothing is added to afterwards. live.dan grows while an answer is
// written, and each line added to it is sent to the stage as well: a stage that got round to its load late (it was
// still starting, or held up) found those lines in the file, was then sent them too, and said the part twice.
const SHOWN = work('.tutor_cache', 'shown.dan');
function shown() {
  fs.mkdirSync(path.dirname(SHOWN), { recursive: true });
  fs.writeFileSync(SHOWN, read('live.dan')); // a chat nothing has been shown in has no such file: an empty stage
  return SHOWN;
}
function spawnStage() {
  if (APP) { // one stage, already running: show the chat's text on it
    if (!stage) attachStage();
    stageSend(`#!load ${shown()}`);
    return;
  }
  const args = [shown(), '--stdin', ...stageArgs(), ...(speed !== 1 ? ['--speed', String(speed)] : [])];
  stage = spawnSeen(TUTOR, args, { cwd: WORK, stdio: ['pipe', 'pipe', 'pipe'] }); // where the voice key and the caches are
  wireStage();
}
function wireStage() {
  stage.stdin.on('error', () => {});
  let errBuf = '';
  stage.stderr.on('data', (d) => {
    fs.appendFileSync(file('stage.log'), d); // parse errors, voice failures
    errBuf += d;
    let i;
    while ((i = errBuf.indexOf('\n')) >= 0) {
      const line = errBuf.slice(0, i); errBuf = errBuf.slice(i + 1);
      if (line.startsWith('lint: structure:') && !stageLints.includes(line.slice(6))) stageLints.push(line.slice(6));
    }
  });
  let buf = '';
  stage.stdout.on('data', (d) => {
    buf += d;
    let i;
    while ((i = buf.indexOf('\n')) >= 0) {
      const line = buf.slice(0, i); buf = buf.slice(i + 1);
      if (process.env.TUTOR_DEBUG) console.log('stage>', line);
      if (line.startsWith('@ev ')) onStageEvent(line.slice(4));
    }
  });
}
function onStageEvent(ev) {
  const sp = ev.indexOf(' ');
  const kind = sp < 0 ? ev : ev.slice(0, sp), rest = sp < 0 ? '' : ev.slice(sp + 1);
  if (kind === 'say') {
    const sp2 = rest.indexOf(' ');
    const uid = +rest.slice(0, sp2), text = JSON.parse(rest.slice(sp2 + 1));
    speech.current = { uid, text, word: -1 };
    speech.speaking = true;
    speech.lastText = text;
    if (S.turnTimes && S.turnTimes.voice === null) S.turnTimes.voice = S.turnAt();
    stageSend('#!state idle'); // it's talking now
    const again = firstTime.seen.has(uid) || firstTime.left <= 0;
    if (!again) { firstTime.seen.add(uid); firstTime.left--; }
    broadcast({ t: 'say', uid, text, again });
  } else if (kind === 'word') {
    const [uid, w] = rest.split(' ').map(Number);
    if (speech.current && speech.current.uid === uid) speech.current.word = w;
    broadcast({ t: 'word', uid, i: w });
  } else if (kind === 'end') {
    const uid = +rest;
    if (speech.current && speech.current.uid === uid) { speech.lines.push(speech.current.text); speech.current = null; }
    writtenUpTo(true);
    broadcast({ t: 'end', uid });
  } else if (kind === 'idle') {
    speech.speaking = false;
    // it asked something: the learner's turn
    if (!S.busy && /\?\s*$/.test(speech.lastText)) { stageSend('#!state listening'); broadcast({ t: 'state', v: 'listening' }); }
    broadcast({ t: 'idle' });
  } else if (kind === 'place') { // "<spoken lines> <at> <playing|paused|waiting|ended>": the bar under the stage follows it
    const [, at, state] = rest.split(' ');
    stagePlace = { at: Number(at), state };
    if (aside?.state === 'playing') { // the stage holds a side explanation: at its end the lesson goes on
      if (state === 'playing') aside.began = true;
      else if (state === 'ended' && aside.began) return void endAside('back');
    }
    writtenUpTo(false);
    broadcast({ t: 'place', ...playerInfo() });
  } else if (kind === 'point') { // where the pointer goes: the board lights what it keeps of that thing
    try { broadcast({ t: 'point', ref: String(JSON.parse(rest)) }); } catch {}
  } else if (kind === 'input') {
    submit(JSON.parse(rest), 'stage');
  } else if (kind === 'explain') { // "?…" typed on the paused stage: this moment explained again, with what was asked
    explainAgain(JSON.parse(rest));
  } else if (kind === 'touch') { // the learner clicked a thing on the stage, or let go of it: the next question is about it
    let thing = null;
    try { thing = JSON.parse(rest); } catch {}
    touched = thing?.ref ? { ref: String(thing.ref), name: String(thing.name || ''), what: String(thing.what || ''), about: aboutOf(thing), born: sideOnStage ? null : bornPlace(partTexts(), thing.ref) } : null;
    broadcast({ t: 'touch', thing: touched });
  } else if (kind === 'captured') {
    captureWaiters.get(rest)?.();
  } else if (kind === 'set') { // the learner dragged a slider: the stage's model has the new value now
    const [id, v] = rest.split(' ');
    if (!/^[\w.-]+$/.test(id) || !Number.isFinite(+v)) return;
    for (const f of ['state.dan', 'live.dan']) fs.appendFileSync(file(f), `mark ${id} value=${+v}\n`);
    S.learnerSet[id] = +v;
    broadcast({ t: 'set', id, v: +v });
  }
}
// show this text from scratch (session open, a part played again); `turns`: the parts whose spoken lines are in it
function loadStage(text, turns = []) {
  onStage = turns;
  sideOnStage = false;
  opening = null;
  firstTime.left = 0; firstTime.seen.clear();
  stagePlace = { at: -1, state: 'ended' };
  fs.writeFileSync(file('live.dan'), text);
  if (stageAlive()) stageSend(`#!load ${shown()}`);
  else spawnStage();
  stageSend('#!touch on'); // a click on a thing asks about it (an opening is no lesson: showOpening turns it off)
}
// continue the running stage
function appendStage(text) {
  fs.appendFileSync(file('live.dan'), text);
  if (process.env.TUTOR_DEBUG) console.log('stage<<', stageAlive(), JSON.stringify(text).slice(0, 80));
  if (stageAlive()) stage.stdin.write(text);
  else spawnStage(); // the window was closed: reopen it with everything so far
}
function restartStage() {
  if (APP) { stageSend(voiceLine()); stageSend(`#!load ${shown()}`); return; }
  if (stageAlive()) stage.kill();
  stage = null;
  spawnStage();
}

// the tutor binary on a script, in the background (the server keeps answering meanwhile)
function runTutor(text, name, flag) {
  fs.writeFileSync(file(name), text);
  return new Promise((done) => {
    const p = spawn(TUTOR, [file(name), flag], { cwd: WORK });
    let out = '', err = '';
    p.stdout.on('data', (d) => (out += d));
    p.stderr.on('data', (d) => (err += d)); // lints and parse errors: never part of the scene text
    p.on('close', (code) => done({ code, out, err }));
    p.on('error', () => done({ code: -1, out, err }));
  });
}

async function readback(text) {
  const { out } = await runTutor(text, '.fold.dan', '--readback');
  return out.split('\n').filter((l) => l.trim() && !l.startsWith('#')).join('\n') + '\n'; // the model, no derived comments
}
// the stage as the learner saw it at the end of the turn, rendered offscreen in the background; it goes
// to Claude with the next message, so it sees its own picture (crowding, cut-off text, a bad composition)
function snapshotFrame(text) {
  fs.writeFileSync(file('.frame.dan'), text);
  S.frame = null;
  const p = spawn(TUTOR, [file('.frame.dan'), '--snapshot', file('frame'), '--at', 'end', '--mute'], { cwd: WORK, stdio: 'ignore' });
  p.on('close', (code) => { if (code === 0 && fs.existsSync(file('frame_end.png'))) S.frame = file('frame_end.png'); });
}

async function check(text) {
  const { code, out: o, err } = await runTutor(text, '.check.dan', '--check');
  const out = o + err;
  const lints = [...new Set(out.split('\n').filter((l) => l.startsWith('  ') || l.startsWith('parse:')).map((l) => l.trim()))];
  return { ok: code === 0, lints };
}

// ------------------------------------------------------------ Claude: one persistent process per chat
let claude = null; // { p, model, onEvent, err }

function startClaude(model, effort) {
  const chat = S; // the chat this process belongs to: a late event must not write into a chat opened since
  const p = spawn(...claudeRun(claudeArgs({ model, effort, system: SYSTEM, resume: chat.sid, stream: true })), { cwd: chatHome(chat), env: CLEAN_ENV });
  const c = { p, model, effort, resumed: chat.sid || '', onEvent: null, err: '', call: null };
  // every answer is written down with what it took (usage.mjs); the turn says what the call was for
  const heard = usage.listener(() => ({ why: 'answer', chat: chat.id, model, effort, prompt: PROMPT_ID, ...c.call?.() }));
  let buf = '';
  p.stdout.on('data', (d) => {
    buf += d;
    let i;
    while ((i = buf.indexOf('\n')) >= 0) {
      const line = buf.slice(0, i); buf = buf.slice(i + 1);
      let e; try { e = JSON.parse(line); } catch { continue; }
      chat.sid = savedSession(e) || chat.sid; // only an id a conversation has been saved under (claude.mjs)
      heard.event(e);
      c.onEvent?.(e);
    }
  });
  p.stderr.on('data', (d) => { c.err = (c.err + d).slice(-2000); });
  p.stdin.on('error', () => {});
  p.on('error', (e) => { // it could not be started at all: the turn is told why, once ('close' may or may not follow)
    c.err = startError(e);
    console.error(c.err);
    if (claude === c) claude = null;
    const tell = c.onEvent;
    c.onEvent = null;
    tell?.({ type: 'closed', err: c.err, start: true });
  });
  p.on('close', () => {
    heard.flush();
    if (claude === c) claude = null;
    c.onEvent?.({ type: 'closed', err: c.err });
  });
  chat.memSent = null; // a new process has not seen the memory yet
  return c;
}
function stopClaude() { if (claude) { claude.onEvent = null; claude.p.kill(); claude = null; } }

// ------------------------------------------------------------ explain again (chat/aside.mjs)
// One at a time, in the open chat: the lesson is cut at a sentence, a side explanation is asked for and played on
// this stage from the picture as it stands, and the lesson goes back to that sentence.
let aside = null; // { dir, from: { turn, say, ended }, q, line, state: 'asking' | 'playing', name, spoken, began, thing }
// The thing the learner clicked on the stage (markup/touch.cpp): { ref, name, what, born: { turn, say } | null }.
// The stage holds it and says when it changes; a question sent while it is held is about that thing.
let touched = null;
let sideOnStage = false; // the stage holds a side explanation's script, not the lesson's
// ------------------------------------------------------------ a new chat's opening (chat/opening.mjs)
// A chat nobody has asked anything in shows one of the scenes in chat/openings/: a question and its picture. It is
// the stage's alone (state.dan stays empty), it stays while the tutor thinks about the first question, and the
// answer's first words take its place (`runTurn`).
const OPENINGS = openings(path.join(HERE, 'openings'));
let opening = null; // the one on the stage: { name, ask, text }
let lastOpening = ''; // so that the next chat opens on another
function showOpening() {
  const o = pick(OPENINGS, S.id, lastOpening);
  loadStage(o ? o.text : '');
  opening = o;
  if (o) { lastOpening = o.name; stageSend('#!touch off'); } // its things can be named, not asked about
}
// what the stage holds when nothing is being played: the lesson as it stands, or the chat's opening
const atRest = () => read('state.dan') || opening?.text || '';
const captureWaiters = new Map(); // dir -> resolve: the stage wrote that frame and its state
const captured = (dir) => new Promise((resolve) => {
  const done = () => { captureWaiters.delete(dir); resolve(); };
  captureWaiters.set(dir, done);
  setTimeout(done, 5000); // a stage that doesn't answer doesn't hold the question up
});
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const tellAside = (state, more = {}) => { broadcast({ t: 'aside', state, q: aside?.q || '', about: aside?.thing?.about || '', ...more }); broadcast({ t: 'place', ...playerInfo() }); };
async function explainAgain(question = '', thing = null) {
  if (aside && aside.state !== 'playing') return { ok: true }; // already on its way, or just over
  if (thing) stageSend('#!touch drop'); // asked about: the stage lets go of it, and what plays next is this explanation
  const tried = aside?.spoken ? [...(aside.tried || []), ...aside.spoken] : []; // asked again during one: another way than that, too
  const from = aside ? aside.from : cutAt(playerInfo());
  if (!from) return { error: 'nothing has been said yet' };
  const chat = S, parts = lessonParts(partTexts()), part = parts.find((p) => p.turn === from.turn);
  const dir = path.join(S.dir, 'asides', String(fs.existsSync(path.join(S.dir, 'asides')) ? fs.readdirSync(path.join(S.dir, 'asides')).length + 1 : 1).padStart(2, '0'));
  fs.mkdirSync(dir, { recursive: true });
  const mine = aside = { dir, from, q: String(question).trim(), line: part.lines[from.say] || '', state: 'asking', tried, thing };
  stageSend('#!pause');
  tellAside('asking');
  while (S.busy && aside === mine) await sleep(250); // an answer still being written is not yet in the conversation a fork reads
  if (aside !== mine) return { ok: true };
  const shot = captured(dir);
  stageSend(`#!capture ${dir}`);
  await shot;
  const made = await writeAside({ chat, dir, system: SYSTEM, model: defaultModel, text: (stage) =>
    askText({ line: mine.line, before: part.lines[from.say - 1], ended: from.ended, question: mine.q, tried, thing, stage }) })
    .catch((e) => ({ error: String(e.message || e) }));
  if (aside !== mine) return { ok: true }; // the learner went on meanwhile
  if (made.error) { aside = null; tellAside('failed', { error: made.error }); return { error: made.error }; }
  Object.assign(mine, { state: 'playing', name: made.name, spoken: made.spoken, began: false });
  onStage = [];
  sideOnStage = true;
  firstTime.left = 0; firstTime.seen.clear();
  stagePlace = { at: -1, state: 'playing' };
  stageSend(`#!load ${made.file} ${made.line}`);
  tellAside('playing', { name: made.name, spoken: made.spoken });
  return { ok: true };
}
// A side explanation is over: heard to its end, left with the bar, or cut by a question. 'back': the lesson goes
// on from the sentence it was cut at, said again from its start.
async function endAside(how) {
  const a = aside;
  if (!a || a.state === 'leaving') return;
  if (a.spoken) { // it was played: the transcript keeps it, and the lesson's tutor hears of it with the next message
    logMsg({ role: 'aside', q: a.q, line: a.line, name: a.name, spoken: a.spoken, turn: a.from.turn, say: a.from.say, ...(a.thing ? { about: a.thing.about } : {}) });
    S.note = (S.note ? S.note + '\n' : '') + asideNote({ line: a.line, question: a.q, spoken: a.spoken });
  }
  if (how === 'back') { // the bar stays where the lesson was cut until that sentence is on the stage again
    a.state = 'leaving';
    await showPart(a.from.turn, a.from.say);
    if (aside !== a) return;
  }
  aside = null;
  tellAside('done');
}

// ------------------------------------------------------------ input: from the stage or the browser
function heardSoFar() {
  const parts = [...speech.lines];
  if (speech.current) parts.push(speech.current.text.split(' ').slice(0, speech.current.word + 1).join(' ') + ' …');
  return parts.join(' ');
}

// Files the learner attached (pasted, dropped or picked in the browser): images, PDFs, and anything that reads as text
// (markdown, JSON, CSV, code). Each is kept in the chat's attachments/ folder and goes to Claude with the message, as
// the stage frame does: an image block, a document, or the file's text.
const ATTACH_TYPES = { 'image/png': '.png', 'image/jpeg': '.jpg', 'image/gif': '.gif', 'image/webp': '.webp', 'application/pdf': '.pdf' };
function saveAttachments(files) {
  const out = [];
  for (const f of Array.isArray(files) ? files : []) {
    if (typeof f?.data !== 'string') continue;
    const bytes = Buffer.from(f.data, 'base64');
    const ext = ATTACH_TYPES[f.type] || '';
    if (!ext && !looksLikeText(bytes)) continue;
    const dir = path.join(S.dir, 'attachments');
    fs.mkdirSync(dir, { recursive: true });
    const name = `${Date.now()}-${out.length}-${path.basename(String(f.name || 'file')).replace(/[^\w.-]+/g, '_').slice(0, 60)}`;
    const where = path.join(dir, name.endsWith(ext) ? name : name + ext);
    fs.writeFileSync(where, bytes);
    out.push({ name: String(f.name || path.basename(where)), type: ext ? f.type : 'text/plain', path: where });
  }
  return out;
}

// Course files that go with this message: the ones picked for it, and any it names that this chat has not had yet.
function courseAttachments(text, picked) {
  if (!S.course) return [];
  const all = courses.courseFiles(S.course);
  const want = new Set([...(Array.isArray(picked) ? picked : []).map(String), ...courses.filesNamed(S.course, text).map((f) => f.name).filter((n) => !S.sent.includes(n))]);
  const out = all.filter((f) => want.has(f.name)).map((f) => ({ name: f.name, type: f.kind === 'pdf' ? 'application/pdf' : '', path: f.path }));
  for (const f of out) if (!S.sent.includes(f.name)) S.sent.push(f.name);
  return out;
}
function submit(text, source, files, handoff = false, picked = []) {
  text = String(text || '').trim();
  // from another Claude chat (the MCP tools): the brief came from a conversation elsewhere; the learner watches the stage
  if (text && handoff) S.note = (S.note ? S.note + '\n' : '') + '(This question was handed over from a conversation the learner had with another Claude. The brief below is that conversation\'s summary in the learner\'s words; the learner is watching the stage now, so just teach it there.)';
  const attached = [...saveAttachments(files), ...courseAttachments(text, picked)];
  if (!text && attached.length) text = attached.some((a) => kindOf(a.name, a.type) !== 'image') ? 'Explain this.' : 'Explain what this shows.';
  if (!text) return;
  const overSide = aside?.state === 'playing'; // a question: the side explanation, if one is on, gives way to it
  endAside();
  broadcast({ t: 'user', text, source, files: attached.map((a) => ({ name: a.name, type: a.type })) });
  stageSend(`#!state thinking ${text.replace(/\n/g, ' ')}`);
  broadcast({ t: 'state', v: 'thinking' });
  if (S.busy) { // still writing: cut it here, answer this next
    S.cut = true;
    S.pending = { text, source, attached };
    S.note = `(The learner interrupted you. They had heard: "${heardSoFar()}". The rest of your last answer was not shown.)`;
    stageSend('#!interrupt');
    return;
  }
  if (speech.speaking) { // finished writing, still talking: cut the talk
    if (!overSide) S.note = `(The learner interrupted you. They had heard: "${heardSoFar()}". The rest of that answer was skipped.)`;
    stageSend('#!interrupt');
  }
  runTurn(text, source, undefined, attached);
}

// What a message carries of the chat that is to be said once: the learner's note as it now is, a note for the
// tutor, what the stage reported while playing, the sliders the learner moved, the stage's picture.
const carried = () => ({ mem: fs.readFileSync(MEMORY, 'utf8'), note: S.note, lints: [...stageLints], sets: { ...S.learnerSet }, frame: S.frame });
// It has been sent: that much is said. What has come since stays for the next message.
function spend(c) {
  S.memSent = c.mem;
  if (S.note.startsWith(c.note)) S.note = S.note.slice(c.note.length).trim();
  stageLints = stageLints.filter((l) => !c.lints.includes(l));
  for (const [id, v] of Object.entries(c.sets)) if (S.learnerSet[id] === v) delete S.learnerSet[id];
  if (S.frame === c.frame) S.frame = null;
}
// What goes to Claude with a message: the chat as it stands, what the message carries (c), and anything more
// this one message is told.
function contextFor(text, attached, c, more = '') {
  const parts = [];
  if (c.mem !== S.memSent) parts.push(`<memory>\n${c.mem.trim()}\n</memory>`);
  // the map goes with every question, whole: a frame that lives only in the conversation is lost in a long one
  if (S.course) parts.push(courses.courseContext(S.course));
  parts.push(`<map>\n${read('map.md').trim() || '(none yet)'}\n</map>`);
  const fields = S.subject ? [] : chats.subjects(SESSIONS); // a chat not yet filed: the names its subject can take
  if (fields.length) parts.push(`<subjects>${fields.join(', ')}</subjects>`);
  const lib = libraryNames();
  if (lib.length) parts.push(`<library>${lib.join(', ')}</library>`);
  const said = text.toLowerCase();
  for (const n of lib)
    if (said.includes(n) || said.includes(n.replace(/-/g, ' ')))
      parts.push(`<library_scene name="${n}">\n${fs.readFileSync(libraryFile(n), 'utf8').trim()}\n</library_scene>`);
  const issues = [...S.lints, ...c.lints.filter((l) => !S.lints.includes(l))];
  if (issues.length) parts.push(`<last_scene_issues>\n${issues.join('\n')}\n</last_scene_issues>`);
  if (c.note) parts.push(c.note);
  // a lesson that came with the app has no conversation behind it until something is asked in it: the tutor is
  // told what the lesson said
  if (S.starter && !S.sid) parts.push(aboutStarter(S.starter));
  if (more) parts.push(more);
  const sets = Object.entries(c.sets);
  if (sets.length) parts.push(`<learner_set>\n${sets.map(([id, v]) => `${id} = ${v}`).join('\n')}\n(the learner dragged these sliders before writing; react to what that showed)\n</learner_set>`);
  if (/\b(show me (what|everything)|what (you|u) can do|display|tour|demo|showcase|longer|bigger|more (aesthetic|beautiful|visual|detail)|full (display|show))\b/i.test(text))
    parts.push('<request_note>The learner explicitly asked for more: a showcase, longer, bigger or more beautiful. Give exactly that, at showcase scale (several full scenes), not the default length.</request_note>');
  if (c.frame) parts.push('<last_frame> (attached image): the stage as the learner saw it at the end of your last turn. If it is crowded, cut off or hard to read, keep that in mind as you build on it.');
  if (attached.length) parts.push(`<attachments> (attached before the stage frame): ${attached.map((a) => `${a.name} (${label(a)})`).join(', ')}. The learner sent these with the question: read them, teach from them, and show on the stage what they are about (draw it; never paste their text on stage).</attachments>`);
  parts.push(`<stage>\n${read('state.dan').trim() || '(empty)'}\n</stage>`);
  return parts.join('\n') + `\n\nLearner: ${text}`;
}

// the message as Claude gets it: the context and the words, the files sent with it, the stage as the learner last saw it
function turnContent(text, attached, c, more) {
  const content = [{ type: 'text', text: contextFor(text, attached, c, more) }];
  for (const a of attached) try { content.push(...blocksFor(a)); } catch {}
  if (c.frame) try { content.push({ type: 'image', source: { type: 'base64', media_type: 'image/png', data: fs.readFileSync(c.frame).toString('base64') } }); } catch {}
  return content;
}

// ------------------------------------------------------------ the next part, made ahead (chat/ahead.mjs)
// While a part plays, a fork of the chat's conversation is asked for the next. One for a chat (a lesson left for
// a card's side lesson keeps its own):
//   took: what its message carried    text: what it has written so far    hear: who is given what it writes next
//   done: resolves with the call's result (the id of the conversation it wrote in is its `sid`)
const aheads = new Map(); // chat id -> the part made for its next turn
const AHEAD = saved.developer?.ahead !== false; // (whoever works on the tutor turns it off with "developer": { "ahead": false } in chat/settings.json)
const aheadMark = (a, mark) => usage.write({ why: 'ahead', chat: a.chat, turn: a.turn, mark }); // what became of it, for the guard and `tutor usage`
function dropAhead(id) {
  const made = aheads.get(id);
  if (!made) return;
  aheads.delete(id);
  made.stop.abort();
  aheadMark(made, 'dropped');
}
async function makeAhead() {
  const chat = S;
  if (!AHEAD || !chat.sid || !nextWanted(mapInfo().map.parts) || guard(usage.read())) return;
  for (let i = 0; i < 12 && !S.frame && S === chat; i++) await sleep(250); // the picture the next message would carry is being drawn
  if (S !== chat || S.busy || aheads.has(chat.id)) return;
  const parts = lessonParts(turnFiles()), answers = parts[parts.length - 1]?.answers || [];
  const mine = { chat: chat.id, turn: chat.turn + 1, sid: chat.sid, answers, took: carried(), text: '', hear: null, stop: new AbortController() };
  aheads.set(chat.id, mine);
  mine.done = askOnce({ system: SYSTEM, content: turnContent(GO_ON, [], mine.took, aheadNote(answers)), model: defaultModel, effort: defaultEffort,
    cwd: chatHome(chat), resume: chat.sid, fork: true, afresh: false, why: 'ahead', chat: chat.id, turn: mine.turn, signal: mine.stop.signal,
    onText: (v) => { mine.text += v; mine.hear?.(v); } });
}
// The part made ahead for this chat's next turn, when what the learner said is what it answers. Anything else
// they say throws it away, and so does a conversation that has moved on since.
function takeAhead(text, attached) {
  const made = aheads.get(S.id);
  if (made && made.turn === S.turn + 1 && made.sid === S.sid && !attached.length && fits(text, made)) { aheads.delete(S.id); return made; }
  dropAhead(S.id);
  return null;
}

function runTurn(text, source, model = defaultModel, attached = []) {
  const made = takeAhead(text, attached);
  S.busy = true;
  S.cut = false;
  speech.lines = []; speech.current = null;
  if (!S.title) S.title = text.replace(/\s+/g, ' ').trim().slice(0, 60);
  logMsg({ role: 'user', text, source, frame: !!S.frame, files: attached.map((a) => ({ name: a.name, type: a.type })) }); // frame: the last picture went with it
  const t0 = Date.now();
  S.turnAt = () => +((Date.now() - t0) / 1000).toFixed(1);
  const times = S.turnTimes = { first: null, stage: null, voice: null, done: null }; // seconds after send
  const msg = { role: 'assistant', spoken: [], plan: '', memory: false, stage: null, meta: null, error: null, cut: false };

  // ---- the reply stream: a fence parser (plan / python / scene / memory), then beats to the stage
  const stateBefore = read('state.dan');
  writtenTo(); // the board shows what has been heard: counted before this answer adds anything
  fs.writeFileSync(file('turn.dan'), '');
  // an earlier part was being played again, or a side explanation: the answer goes on the stage as the lesson left it
  if (sideOnStage || (onStage.length && onStage[onStage.length - 1] !== S.turn)) loadStage(read('state.dan'));
  const begin = () => {
    if (!onStage.includes(S.turn + 1)) onStage.push(S.turn + 1);
    fs.appendFileSync(file('live.dan'), `# --- turn ${S.turn + 1} ---\n`);
  };
  begin();
  // a new chat's opening has stayed while the tutor thought, as a lesson's picture would: the answer's first words
  // (the first sentence announced, or the first line shown) get an empty stage
  const clearOpening = () => { if (opening) { loadStage(read('state.dan')); begin(); } };
  let mode = 'none', partial = '', memText = '', mapText = '', courseText = '';
  // python blocks run as they close; scene lines wait in order behind them, then get their data written in
  let block = null, ready = Promise.resolve();
  const computeIssues = [];
  S.data = S.data || {}; // a chat's computed data, by block id: later turns may use it too
  const runBlock = ({ id, seed, code }) => {
    if (!id) { computeIssues.push('python: a block needs an id= (```python id=walk)'); return; }
    ready = ready.then(async () => {
      const r = await runPython(code, { seed, cacheDir: work('.tutor_cache', 'compute') });
      if (r.error) computeIssues.push(`python ${id}: ${r.error}`);
      else S.data[id] = r.data;
    });
  };
  const queueScene = (line) => {
    ready = ready.then(() => {
      const r = substitute(line, S.data);
      computeIssues.push(...r.problems.map((p) => 'python: ' + p));
      for (const l of r.lines) scene.line(l);
    }).catch((e) => computeIssues.push(`scene line "${line.trim().slice(0, 60)}": ${e.message || e}`)); // one bad line never ends the turn
  };
  const toStage = (lines) => {
    if (!lines.length || S.cut) return; // after an interrupt, nothing more is shown
    clearOpening();
    if (times.stage === null) { times.stage = S.turnAt(); broadcast({ t: 'drawing' }); }
    const chunk = lines.join('\n') + '\n';
    fs.appendFileSync(file('turn.dan'), chunk); // the record is what was actually shown
    boardReport(); // what this beat writes is read ahead of the voice; the page shows it when its sentence is heard
    for (const l of lines) if (l.trim().startsWith('Say:')) { msg.spoken.push(spokenText(l)); firstTime.left++; } // the transcript keeps the words
    appendStage(chunk);
  };
  // a sentence's audio starts as soon as it is written; its beat follows when complete (beats.mjs)
  const scene = beats({ announce: (say) => { if (!S.cut) { clearOpening(); stageSend('#!voice ' + say); } }, send: toStage });
  const fullLine = (line) => {
    const t = line.trim();
    if (mode === 'none') {
      const m = t.match(/^```\s*(scene|memory|plan|python|map|course)\b/);
      if (m) mode = m[1];
      if (mode === 'python') block = { ...blockHeader(t), code: '' };
      return; // anything outside the blocks isn't shown: the stage is the only voice
    }
    if (t.startsWith('```')) {
      if (mode === 'scene') ready = ready.then(scene.end);
      if (mode === 'python') runBlock(block);
      mode = 'none';
      return;
    }
    if (mode === 'scene') queueScene(line);
    else if (mode === 'python') block.code += line + '\n';
    else if (mode === 'memory') memText += line + '\n';
    else if (mode === 'map') mapText += line + '\n';
    else if (mode === 'course') courseText += line + '\n';
    else if (mode === 'plan') msg.plan += line + '\n';
  };
  const onText = (v) => {
    if (times.first === null) times.first = S.turnAt();
    for (const ch of v.split(/(\n)/)) {
      if (ch === '\n') { fullLine(partial); partial = ''; continue; }
      partial += ch;
    }
  };

  let finished = false;
  const finish = async (error) => {
    if (finished) return;
    finished = true;
    if (partial) { fullLine(partial); partial = ''; }
    if (mode === 'scene') ready = ready.then(scene.end);
    await ready; // every line, after the python it waits for
    if (error) { msg.error = error; broadcast({ t: 'error', v: error }); }
    times.done = S.turnAt();
    msg.cut = S.cut;
    const turn = read('turn.dan');
    if (turn.trim()) {
      S.turn++;
      fs.writeFileSync(path.join(S.dir, 'turns', String(S.turn).padStart(3, '0') + extOf(S.dir)), turn);
      const live = stateBefore + (stateBefore.endsWith('\n') || !stateBefore ? '' : '\n') + turn;
      const [c, state] = await Promise.all([check(live), readback(live)]);
      S.lints = [...c.lints, ...computeIssues];
      fs.writeFileSync(file('state.dan'), state);
      snapshotFrame(live);
      cover(S.id); // the Lessons page's picture of this lesson, drawn now so that it is there when the page is opened
      used(); // a day on which the tutor answered is a day of use: counted once, and nobody waits for it
      msg.stage = { ok: c.ok, lints: c.lints, turn, state: read('state.dan') };
      broadcast({ t: 'stage', ...msg.stage });
    } else S.lints = computeIssues;
    if (memText.trim()) {
      fs.writeFileSync(MEMORY, memText.trim() + '\n');
      msg.memory = true;
      broadcast({ t: 'memory' });
    }
    // the tutor keeps the maps: this chat's (the lesson it is in), and its course's
    if (mapText.trim()) fs.writeFileSync(file('map.md'), mapText.trim() + '\n');
    if (courseText.trim() && S.course) courses.writeMap(S.course, courseText);
    if (mapText.trim() || courseText.trim()) { msg.map = true; broadcast({ t: 'map', ...mapInfo() }); }
    // what the lesson says about itself: the question on its stage names the chat (until the learner names it), and
    // the plan's subject files it
    const asked = S.named || S.from ? '' : chats.cleanTitle(lessonTitle(turnFiles())); // (a card's lesson keeps its tool's name)
    if (asked) S.title = asked;
    if (!S.subject) S.subject = chats.subjectOf(msg.plan);
    msg.meta = { ...times };
    broadcast({ t: 'meta', ...times, plan: msg.plan.trim() });
    logMsg(msg);
    saveMeta();
    S.busy = false;
    S.turnTimes = null;
    if (S.pending) { const p = S.pending; S.pending = null; runTurn(p.text, p.source, undefined, p.attached); }
    else if (turn.trim() && !msg.error && !msg.cut) makeAhead(); // while this part plays, the next is written
  };

  // What is asked is put together once: a new Claude process starts first, so that the message carries the memory
  let content, took;
  const prepare = () => {
    if (!claude || claude.model !== model || claude.effort !== defaultEffort) { stopClaude(); claude = startClaude(model, defaultEffort); }
    took = carried();
    content = turnContent(text, attached, took);
    spend(took);
  };
  const ask = (again) => {
    // the model and the thinking level are fixed per process: a change starts a new one (the session carries on)
    if (!claude || claude.model !== model || claude.effort !== defaultEffort) { stopClaude(); claude = startClaude(model, defaultEffort); }
    const mine = claude;
    const turn = S.turn + 1;
    mine.call = () => ({ turn, source, first: times.first, cut: msg.cut || S.cut }); // cut: made, and not heard to its end
    S.memSent = took.mem; // (a process started just now forgot the memory was sent; this message carries it)
    mine.onEvent = (e) => {
      if (e.type === 'stream_event') {
        const ev = e.event;
        if (ev?.type === 'content_block_delta' && ev.delta?.type === 'text_delta') onText(ev.delta.text);
      } else if (e.type === 'result') {
        mine.onEvent = null;
        // The conversation this chat was to carry on is not there (its id was never saved, or Claude Code has
        // cleaned it away): the chat lets go of the id and asks the same thing once more, as a new conversation
        if (!again && mine.resumed && lostSession(e)) { S.sid = null; S.home = 'shared'; saveMeta(); stopClaude(); return ask(true); }
        finish(e.is_error ? modelHelp(failure(e), model) : null);
      } else if (e.type === 'closed') {
        finish(e.start ? e.err : 'Claude stopped: ' + (e.err.trim().split('\n').pop() || 'process exited'));
      }
    };
    mine.p.stdin.write(JSON.stringify({ type: 'user', message: { role: 'user', content } }) + '\n');
  };
  if (!made) { prepare(); return ask(false); }
  // This part was made ahead: what is written of it plays at once, the rest as it is written, and the chat goes
  // on in the conversation it was written in. If nothing of it came, the question is asked now, as before.
  stopClaude();
  if (made.text) onText(made.text);
  made.hear = onText;
  made.done.then((r) => {
    if (!made.text && !r.text) { aheadMark(made, 'dropped'); prepare(); return ask(false); }
    aheadMark(made, 'played');
    if (!made.text) onText(r.text); // (a Claude Code that does not send an answer as it is written)
    if (r.sid) S.sid = r.sid;
    spend(made.took);
    S.note = playedNote(S.note, text);
    return finish(r.error ? modelHelp(r.error, model) : null).then(() => { if (!claude) claude = startClaude(model, defaultEffort); }); // warm, where the part was written
  });
}

// ------------------------------------------------------------ videos: a lesson recorded for later
// The engine plays the whole lesson in a hidden window and pipes the frames to ffmpeg (--record), then lays the
// narration under it (the voice clips come from the disk cache when the lesson was spoken before). Saved in
// ~/Movies/Tutor, named after the chat. It renders faster than real time; the learner can keep using the stage.
const VIDEOS = path.join(videosHome(), INSTALLED ? 'Dan' : 'Tutor');
let recording = null;
function saveVideo(text) {
  if (recording) return { error: 'already recording one' };
  fs.mkdirSync(VIDEOS, { recursive: true });
  const d = new Date(), two = (n) => String(n).padStart(2, '0'); // local time, as the learner reads it
  const stamp = `${d.getFullYear()}-${two(d.getMonth() + 1)}-${two(d.getDate())} ${two(d.getHours())}.${two(d.getMinutes())}`;
  const name = `${(S.title || 'Lesson').replace(/[\/:*?"<>|]+/g, ' ').trim().slice(0, 60)} ${stamp}.mp4`;
  const out = path.join(VIDEOS, name);
  fs.writeFileSync(file('video.dan'), text);
  broadcast({ t: 'video', state: 'recording', name });
  recording = spawn(TUTOR, [file('video.dan'), '--record', out, ...stageArgs()], { cwd: WORK, stdio: ['ignore', 'ignore', 'pipe'] });
  let err = '';
  recording.stderr.on('data', (d) => (err += d));
  recording.on('close', (code) => {
    recording = null;
    const ok = code === 0 && fs.existsSync(out);
    broadcast(ok ? { t: 'video', state: 'done', name, path: out } : { t: 'video', state: 'failed', name, error: err.trim().split('\n').pop() || `exit ${code}` });
  });
  return { ok: true, name };
}

// ------------------------------------------------------------ what this Mac still lacks (the voice key: voice-key.mjs)
const KEY_FILE = work('.inworld_key');
const voiceKey = () => readVoiceKey(KEY_FILE);
const onPath = (name) => !!whereIs(name);
// What a new user has to see to: the page opens the set-up by itself while Claude Code is missing or signed out,
// and Settings shows a line for each thing that is missing. Whether Claude Code is signed in is its own to say
// (a fifth of a second), so it is asked apart from /api/info and remembered: a minute once it says yes, a moment
// while it says no (the set-up asks again every few seconds until the learner has signed in).
const signed = { is: null, at: 0, asking: null };
function signedNow() {
  if (!claudeAt()) { signed.is = null; return Promise.resolve(null); }
  if (Date.now() - signed.at < (signed.is ? 60000 : 1500)) return Promise.resolve(signed.is);
  return (signed.asking ||= signedIn().then((is) => { Object.assign(signed, { is, at: Date.now(), asking: null }); return is; }));
}
signedNow(); // asked as the server starts, so the first page already knows
const setup = () => ({ claude: !!claudeAt(), signedIn: claudeAt() ? signed.is : null, voiceKey: !!voiceKey(), ffmpeg: onPath('ffmpeg') });
const setupSteps = () => ({ install: CLAUDE_INSTALL, signIn: signInLine() }); // the set-up's own lines to paste
// which Dan this is: a release's version in an installed app, "dev" in a checkout of the repository
const about = () => ({ version: update.numbers(VERSION) ? VERSION : 'dev', installed: INSTALLED, page: update.PAGE, count: counting, countTold: told });

// ------------------------------------------------------------ the voices Inworld offers (asked once per run)
let voices = null;
async function voiceList() {
  if (voices) return voices;
  try {
    const key = voiceKey();
    if (!key) return [];
    const r = await fetch(VOICES_URL, { headers: { Authorization: 'Basic ' + key } });
    const list = (await r.json()).voices || [];
    voices = list.map((v) => ({ id: v.voiceId, name: v.displayName || v.voiceId, about: v.description || '' }))
      .sort((a, b) => a.name.localeCompare(b.name));
  } catch { return []; } // offline or no key: the browser keeps just the current voice
  return voices;
}

// ------------------------------------------------------------ http
// The interface's icons (chat/icons/*.svg, from the Lucide set): each one's shapes, written into the page so it
// draws them in its own colours and needs nothing from the network.
const icons = () => Object.fromEntries(fs.readdirSync(path.join(HERE, 'icons')).filter((f) => f.endsWith('.svg')).map((f) =>
  [f.slice(0, -4), fs.readFileSync(path.join(HERE, 'icons', f), 'utf8').replace(/^[\s\S]*?<svg[^>]*>/, '').replace(/<\/svg>\s*$/, '').replace(/\s+/g, ' ').trim()]));
const json = (res, obj, code = 200) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(obj)); };
const bytes = (req, most) => new Promise((r) => { // a request's body as it is; null when it is over `most` bytes
  const got = []; let n = 0;
  req.on('data', (d) => { if ((n += d.length) <= most) got.push(d); });
  req.on('end', () => r(n <= most ? Buffer.concat(got) : null));
});
const ownPage = (req) => !req.headers.origin || /^https?:\/\/(localhost|127\.0\.0\.1)(:\d+)?$/.test(req.headers.origin); // a key, or a recording, only from this page
const body = (req) => new Promise((r) => { let s = ''; req.on('data', (d) => (s += d)); req.on('end', () => { try { r(JSON.parse(s || '{}')); } catch { r({}); } }); });
const slug = (s) => String(s || '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '').slice(0, 40);
const messages = () => read('messages.jsonl').split('\n').filter(Boolean).map((l) => { try { return JSON.parse(l); } catch { return null; } }).filter(Boolean);
const turnFiles = () => turnsOf(S.dir);

// ------------------------------------------------------------ the player: the bar under the stage
// The lesson's parts are its answers, each kept as the scene that was shown (and the one being written, as far as
// it has been shown).
const partTexts = () => [...turnFiles(), ...(S.busy && onStage.includes(S.turn + 1) && read('turn.dan').trim() ? [read('turn.dan')] : [])];
function playerInfo() {
  const parts = lessonParts(partTexts());
  // during a side explanation the lesson is held at the sentence it was cut at, and the bar plays the explanation
  if (aside) return { parts, here: { turn: aside.from.turn, say: aside.from.say }, state: aside.state === 'playing' ? stagePlace.state : 'paused',
    aside: { state: aside.state, q: aside.q, name: aside.name || '', says: aside.spoken?.length || 0, at: stagePlace.at } };
  return { parts, here: placeOf(parts, onStage, stagePlace.at), state: stagePlace.state };
}
// A spoken line of a part, on the stage. A part that is not there is put there the way it was first seen: the stage
// as it stood before that answer, then the answer. Only that part's voice is asked for, from the cache.
async function showPart(turn, say) {
  const n = lineOn(lessonParts(partTexts()), onStage, turn, say);
  if (n >= 0) return stageSend(`#!say ${n}`);
  if (S.busy) return; // the answer being written is on the stage, and stays
  const turns = turnFiles();
  loadStage((await readback(turns.slice(0, turn - 1).join('\n'))) + turns[turn - 1], [turn]);
  if (say > 0) stageSend(`#!say ${say}`);
}
async function player(b) {
  if (aside) { // the bar is the side explanation's, until it is left
    const side = asidePress(String(b.do || ''), aside, stagePlace.at);
    if (side.line) stageSend(side.line);
    if (side.leave) await endAside(side.leave);
    if (side.leave !== 'to') return { ok: true };
  }
  const what = press(String(b.do || ''), playerInfo(), b);
  if (what.line) stageSend(what.line);
  else if (what.show) {
    if (S.busy && lineOn(lessonParts(partTexts()), onStage, what.show, what.say) < 0) return { error: 'busy' };
    await showPart(what.show, what.say);
  }
  return { ok: true };
}
// ------------------------------------------------------------ cards (chat/cards.mjs)
// A card opens the side lesson on its tool: the one it already has, or a new chat that is asked for it.
function openCard(b) {
  const card = cardOf(lessonParts(turnFiles()), b.turn, b.tool);
  if (!card) return { error: 'no such card' };
  const origin = { chat: S.id, title: S.title, course: S.course, ...card };
  const made = cardLesson(chats.list(SESSIONS), origin);
  if (made) openSession(made.id);
  else {
    newSession(origin.course, card.name);
    Object.assign(S, { title: card.name, from: { chat: origin.chat, turn: card.turn, say: card.say, tool: card.name }, note: cardNote(origin) });
    saveMeta();
    runTurn(cardAsk(card.name), 'card');
  }
  return { ok: true, session: S.id };
}
// The way back from a side lesson: the lesson it was opened from, at the sentence the card came up at.
async function leaveCard() {
  const from = S.from;
  if (!from || !openSession(from.chat)) return { error: 'the lesson this came from is not there any more' };
  S.note = (S.note ? S.note + '\n' : '') + backNote(from);
  await showPart(from.turn, from.say);
  return { ok: true, session: S.id };
}
// What the learner is shown of what the tutor takes: the meter as Claude Code last reported it, and what became of
// the parts made ahead (`held`: why none is being made now, or '').
function usageInfo() {
  const lines = usage.read(), windows = usage.shown(lines.findLast((l) => l.meter)?.meter);
  return { windows: windows.map((w) => ({ ...w, high: w.used >= METER_HIGH })), ahead: { ...usage.outcomes(lines), held: AHEAD ? guard(lines) : 'it is turned off' } };
}
// where a side lesson came from, for its way back (null: an ordinary chat, or the lesson is gone)
const cameFrom = () => {
  const m = S.from && chats.readMeta(SESSIONS, S.from.chat);
  return m ? { ...S.from, title: m.title || '' } : null;
};

// ------------------------------------------------------------ the Lessons page (chat/lessons.mjs)
// With them, the lessons that came with the app and were not opened yet (chat/starters.mjs).
function lessons() {
  const all = listSessions();
  return { ...lessonsPage(all.flatMap((c) => lessonOf(SESSIONS, c) || []), courses.listCourses()), starters: untaken(STARTERS, all).map(starterTile) };
}
// A lesson's cover: the stage at the end of one of its parts (the last, when none is named), in the look the
// learner wears: its file, or null while it is not drawn (chat/covers.mjs draws it and the page is told), or when
// there is no such part.
const pictures = covers({ dir: work('.tutor_cache', 'covers'), tutor: TUTOR, cwd: WORK, drawn: (tag) => broadcast({ t: 'cover', ...tag }) });
function cover(id, turn = 0) {
  const starter = id.startsWith('starter:') && STARTERS.find((s) => s.name === id.slice(8)); // one not opened yet: drawn from the app's own copy
  const turns = starter ? starter.turns : chats.readMeta(SESSIONS, id) ? turnsOf(path.join(SESSIONS, id)) : [];
  if (!turns.length) return null;
  const spec = stageSpec(look, scheme());
  return pictures.ask({ text: turns.slice(0, Math.min(turn || turns.length, turns.length)).join('\n'), spec,
    theme: path.isAbsolute(spec) ? fs.readFileSync(spec, 'utf8') : '', tag: { chat: id, turn } });
}

// ------------------------------------------------------------ the lessons that came with the app (chat/starters.mjs)
// One is opened from the Lessons page: the chat it became when it was first opened, or a new chat made of it now
// (its parts, its map, a transcript, the stage as the lesson leaves it), and it plays from its first sentence.
async function openStarter(name) {
  const s = STARTERS.find((x) => x.name === name);
  if (!s) return { error: 'unknown' };
  let id = listSessions().find((c) => c.starter === s.name)?.id;
  if (!id) {
    const state = await readback(s.turns.join('\n'));
    id = freshId();
    for (const [f, text] of Object.entries({ ...starterFiles(s), 'state.dan': state })) {
      fs.mkdirSync(path.dirname(path.join(SESSIONS, id, f)), { recursive: true });
      fs.writeFileSync(path.join(SESSIONS, id, f), text);
    }
  }
  const dir = path.join(SESSIONS, id);
  switchTo(sessionOf(dir, JSON.parse(fs.readFileSync(path.join(dir, 'session.json'), 'utf8'))));
  loadStage(turnFiles()[0], [1]);
  return { ok: true, session: id };
}

// ------------------------------------------------------------ the board beside the stage (chat/board.mjs)
// What the stage has written in this lesson, kept: every line every formula has held. The engine is asked
// whenever the lesson's text has grown and nobody waits for it: the page is told when the board is read.
const written = boards({ dir: work('.tutor_cache', 'boards'), tutor: TUTOR, cwd: WORK, made: (chat) => { if (chat === S.id) broadcast({ t: 'board' }); } });
function boardReport() {
  const spec = stageSpec(look, scheme());
  return written.ask({ text: partTexts().join('\n'), spec, theme: path.isAbsolute(spec) ? fs.readFileSync(spec, 'utf8') : '', tag: S.id });
}
// How far the lesson has been heard, as board.mjs counts (`posOf` through the whole lesson): the board shows
// nothing the stage has not written yet, and the live part is read ahead of the voice. A chat as it is opened
// has been heard to the end of its finished parts.
function writtenTo() {
  if (S.wrote === null) S.wrote = heardAll(lessonParts(turnFiles()));
  return S.wrote;
}
function writtenUpTo(ended) { // the stage is at a sentence, or has finished it
  const { parts, here } = aside ? {} : playerInfo();
  if (here) S.wrote = Math.max(writtenTo(), posOf(throughOf(parts, here), ended));
}
// What the learner did with their board, kept with the chat.
const boardKept = () => { try { return { ...KEPT, ...JSON.parse(read('board.json')) }; } catch { return KEPT; } };
async function boardNow() {
  const { cards, removed } = laidOut(boardOf(boardReport(), lessonParts(partTexts())), boardKept());
  const drawn = (list) => Promise.all(list.map(async (c) => ({ key: c.key, id: c.id, ink: c.ink, turn: c.turn, top: !!c.top,
    rows: await Promise.all(c.rows.map(async (r) => ({ ...r, svg: await texSvg(r.tex, c.colours) }))) })));
  return { cards: await drawn(cards), removed: await drawn(removed), upTo: writtenTo() };
}
function boardKeep(b) { // take a card off, put it back, keep it on top, let it go down
  if (!boardOf(boardReport(), lessonParts(partTexts())).some((c) => c.key === b.card)) return { error: 'no such card' };
  fs.writeFileSync(file('board.json'), JSON.stringify(keep(boardKept(), String(b.do || ''), b.card)));
  broadcast({ t: 'board' });
  return { ok: true };
}

// the maps as the page shows them: this chat's lesson, and its course
const mapInfo = () => {
  const c = S.course ? courses.course(S.course) : null;
  return { map: { text: read('map.md'), ...courses.parseMap(read('map.md')) },
    course: c ? { id: c.id, name: c.name, status: c.status, ...courses.parseMap(courses.readMap(c.id)) } : null };
};
const courseView = (id) => {
  const c = courses.course(id);
  if (!c) return null;
  const text = courses.readMap(id);
  return { ...c, map: text, ...courses.parseMap(text), files: courses.courseFiles(id).map(({ name, kind, size, pages, about }) => ({ name, kind, size, pages, about })),
    chats: listSessions().filter((s) => s.course === id) };
};
const planning = new Set(); // courses whose map is being written now

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x');
  if (req.method === 'GET' && url.pathname === '/') {
    res.writeHead(200, { 'content-type': 'text/html; charset=utf-8' });
    return res.end(pageFor(fs.readFileSync(path.join(HERE, 'index.html'), 'utf8')).replace('"__ICONS__"', () => JSON.stringify(icons())));
  }
  if (url.pathname === '/api/events') {
    res.writeHead(200, { 'content-type': 'text/event-stream', 'cache-control': 'no-cache', connection: 'keep-alive' });
    res.write(': hello\n\n');
    clients.add(res);
    req.on('close', () => clients.delete(res));
    return;
  }
  if (url.pathname === '/api/info') {
    return json(res, { setup: setup(), about: about(), session: S.id, title: S.title, state: read('state.dan'), turn: S.turn, mute, voice, speed, model: defaultModel, effort: defaultEffort,
      busy: S.busy, speaking: speech.speaking, opening: opening && { ask: opening.ask }, touch: touched, player: playerInfo(), from: cameFrom(), usage: usageInfo(), messages: messages(), sessions: listSessions(), trash: chats.listTrash(SESSIONS), library: libraryNames(), app: APP, ...mapInfo(),
      courses: courses.listCourses().map(({ id, name, question, files, status, updated }) => ({ id, name, question, files, status, updated })) });
  }
  if (req.method === 'GET' && url.pathname === '/api/setup') { await signedNow(); return json(res, { ...setup(), steps: setupSteps() }); } // asked by the set-up while it is open
  if (req.method === 'GET' && url.pathname === '/api/update') return json(res, await update.check({ version: VERSION, installed: INSTALLED })); // only when the learner asks
  if (req.method === 'GET' && url.pathname === '/api/theme') { // the page asks what to wear, and says whether the Mac is in its dark appearance
    wear({ scheme: url.searchParams.get('scheme') });
    return json(res, pageTheme({ look, scheme: scheme(), mode, tutor: TUTOR }));
  }
  const cm = /^\/api\/courses\/([a-z0-9-]+)(?:\/(\w+))?$/.exec(url.pathname);
  if (req.method === 'GET' && cm && !cm[2]) { const v = courseView(cm[1]); return v ? json(res, v) : json(res, { error: 'no such course' }, 404); }
  if (req.method === 'GET' && url.pathname === '/api/lessons') return json(res, lessons());
  if (req.method === 'GET' && url.pathname === '/api/cover') {
    const png = cover(url.searchParams.get('chat') || '', Math.max(0, Number(url.searchParams.get('turn')) || 0));
    if (!png) return json(res, { error: 'not drawn yet' }, 202); // answered at once: the page hears `t: 'cover'` when it is there
    res.writeHead(200, { 'content-type': 'image/png', 'cache-control': 'no-cache' });
    return res.end(fs.readFileSync(png));
  }
  if (req.method === 'GET' && url.pathname === '/api/board') return json(res, await boardNow());
  if (req.method === 'GET' && url.pathname === '/api/voices') return json(res, { voices: await voiceList() });
  if (req.method === 'GET' && url.pathname === '/api/memory') return json(res, { text: fs.readFileSync(MEMORY, 'utf8'), path: MEMORY });
  if (req.method !== 'POST') return json(res, { error: 'not found' }, 404);
  if (url.pathname === '/api/hear') { // a spoken question: the recording is the request's body, the words heard the answer
    if (!ownPage(req)) return json(res, { error: 'not from this page' }, 403);
    const audio = await bytes(req, MAX_BYTES);
    const heard = audio ? await hear(audio, { key: voiceKey(), terms: termsOf(partTexts(), [S.title]) }) : { error: 'That was too long to hear in one go. Say it in under a couple of minutes.' };
    return json(res, heard, heard.error ? 400 : 200);
  }
  const b = await body(req);

  if (url.pathname === '/api/page-error') { console.error('page:', String(b.error || '').slice(0, 500)); return json(res, { ok: true }); } // (tutor log shows it)
  if (url.pathname === '/api/send') {
    submit(b.text, b.handoff ? 'handoff' : 'browser', b.files, !!b.handoff, b.courseFiles);
    return json(res, { ok: true });
  }
  if (url.pathname === '/api/again') { // "Explain again": the sentence the lesson is on, another way, then back to it
    const going = explainAgain(String(b.text || ''), b.thing ? touched : null); // (answered at once: the explanation is heard of on the stream)
    return json(res, aside ? { ok: true } : await going);
  }
  if (url.pathname === '/api/touch') { // the thing clicked on the stage: let go of it, or hear the sentence that brought it
    if (b.do === 'origin' && touched?.born) {
      const { turn, say } = touched.born;
      const went = await player({ do: 'to', turn, say }); // (the player's press lets go of the thing)
      stageSend('#!play'); // heard, not only gone to: the click had stopped the lesson
      return json(res, went);
    }
    stageSend('#!touch clear');
    return json(res, { ok: true });
  }
  // ---- courses: none of this touches the running chat, so it is answered while the tutor talks too
  if (url.pathname === '/api/courses') return json(res, courses.createCourse(b.name));
  if (cm && cm[2]) {
    const id = cm[1];
    if (!courses.course(id)) return json(res, { error: 'no such course' }, 404);
    if (cm[2] === 'files') return json(res, { ...courses.addFiles(id, b.files), course: courseView(id) });
    if (cm[2] === 'remove') return json(res, { ok: courses.removeFile(id, b.name), course: courseView(id) });
    if (cm[2] === 'map') { courses.writeMap(id, String(b.text ?? '')); broadcast({ t: 'map', ...mapInfo() }); return json(res, courseView(id)); }
    if (cm[2] === 'rename') { courses.saveCourse(Object.assign(courses.course(id), { name: String(b.name || '').replace(/\s+/g, ' ').trim().slice(0, 80) || courses.course(id).name })); return json(res, courseView(id)); }
    if (cm[2] === 'reveal') { openInSystem(path.join(courses.courseDir(id), 'files')); return json(res, { ok: true }); }
    if (cm[2] === 'plan') { // one call reads the files and writes the map; the page hears when it is done
      if (planning.has(id)) return json(res, { error: 'already planning' }, 409);
      planning.add(id);
      broadcast({ t: 'course', id, status: 'planning' });
      courses.planCourse(id, { model: defaultModel, effort: defaultEffort, profile: fs.readFileSync(MEMORY, 'utf8'), log: console.log })
        .then(() => broadcast({ t: 'course', id, status: 'planned' }), (e) => broadcast({ t: 'course', id, status: 'failed', error: String(e.message || e) }))
        .finally(() => { planning.delete(id); broadcast({ t: 'map', ...mapInfo() }); });
      return json(res, { ok: true });
    }
    return json(res, { error: 'not found' }, 404);
  }
  if (url.pathname === '/api/board') return json(res, boardKeep(b));
  if (url.pathname === '/api/player') return json(res, await player(b)); // the bar under the stage: play, pause, back, forward, a line gone to
  if (url.pathname === '/api/map') { fs.writeFileSync(file('map.md'), String(b.text ?? '').trim() + '\n'); broadcast({ t: 'map', ...mapInfo() }); return json(res, mapInfo()); }
  if (S.busy) return json(res, { error: 'busy' }, 409);
  if (url.pathname === '/api/replay-turn') { // "again" on an answer in the transcript: that part from its start
    const n = Math.min(Math.max(1, Number(b.turn) || S.turn), S.turn);
    if (S.turn) await showPart(n, 0);
    return json(res, { ok: true, turn: n });
  }
  if (url.pathname === '/api/video') { // the whole lesson as an mp4, rendered off screen, for later
    const all = turnFiles().map((t, i) => `# --- turn ${i + 1} ---\n` + t).join('\n');
    if (!all.trim()) return json(res, { error: 'nothing to record yet' }, 400);
    return json(res, saveVideo(all));
  }
  if (url.pathname === '/api/reveal') { // show a saved video in Finder
    const p = String(b.path || '');
    if (p.startsWith(VIDEOS) && fs.existsSync(p)) reveal(p);
    return json(res, { ok: true });
  }
  if (url.pathname === '/api/card') return json(res, b.back ? await leaveCard() : openCard(b)); // a card under the stage, and the way back from its lesson
  if (url.pathname === '/api/new') { newSession(courses.course(b.course) ? b.course : null); return json(res, { ok: true, session: S.id }); }
  if (url.pathname === '/api/open') return json(res, { ok: openSession(String(b.id || '')) });
  if (url.pathname === '/api/starter') return json(res, await openStarter(String(b.name || '')));
  if (url.pathname === '/api/chat') { const r = chatMenu(b); return json(res, { ...r, session: S.id }, r.error ? 409 : 200); }
  if (url.pathname === '/api/look') { wear({ look: b.look, mode: b.mode }); return json(res, pageTheme({ look, scheme: scheme(), mode, tutor: TUTOR })); } // a look, or its light or dark version, picked in Settings
  if (url.pathname === '/api/speed') { const r = setSpeed(b); return json(res, r, r.error ? 400 : 200); }
  if (url.pathname === '/api/count') { choose({ count: b.on, told: b.told }); return json(res, { count: counting }); } // Settings: whether a day of use is counted; the page: that it has said so
  if (url.pathname === '/api/voice') { // on/off, which voice: the stage restarts on the current scene
    choose({ on: b.on, voice: b.voice });
    fs.writeFileSync(file('live.dan'), atRest());
    onStage = [];
    restartStage();
    return json(res, { mute, voice });
  }
  if (url.pathname === '/api/key') { // the voice key pasted in Settings; only this page may send one
    if (!ownPage(req)) return json(res, { error: 'not from this page' }, 403);
    const saved = await saveVoiceKey(KEY_FILE, b.inworld);
    if (saved.error) return json(res, saved, 400);
    voices = null; // the list is asked for again, with the new key
    fs.writeFileSync(file('live.dan'), atRest());
    restartStage(); // the stage reads the key as its voice is set
    return json(res, saved);
  }
  if (url.pathname === '/api/memory') { fs.writeFileSync(MEMORY, String(b.text ?? '')); return json(res, { ok: true }); }
  if (url.pathname === '/api/save') {
    const name = slug(b.name);
    if (!name || !read('state.dan').trim()) return json(res, { error: 'nothing to save' }, 400);
    fs.writeFileSync(libraryFile(name), read('state.dan'));
    return json(res, { ok: true, name });
  }
  json(res, { error: 'not found' }, 404);
});

// The app takes the port over from a tutor started in the terminal: two servers would be two stages. Anything else
// on the port is not ours to stop: then this server says what it is and gives up, and the app's window shows it.
let portTries = 0;
server.on('error', (e) => {
  if (e.code !== 'EADDRINUSE' || !APP) throw e;
  let holders = [];
  try {
    holders = portHolders(PORT);
  } catch {}
  const ours = holders.filter((h) => h.command.includes('chat/server.mjs'));
  console.error(`port ${PORT} is in use by: ${holders.map((h) => `${h.command.slice(0, 120)} (pid ${h.pid})`).join('; ') || 'something that has just gone'}`);
  if (++portTries > 5 || (holders.length && !ours.length)) {
    console.error(`the tutor cannot use port ${PORT}: quit whatever holds it, then open the app again`);
    process.exit(1);
  }
  for (const h of ours) try { process.kill(h.pid); } catch {}
  setTimeout(() => server.listen(PORT, '127.0.0.1'), 700);
});

// pick up where we left off, unless asked for a fresh start
const recent = listSessions()[0];
if (argv.includes('--new') || !recent || !openSession(recent.id)) newSession();
server.listen(PORT, '127.0.0.1', () => {
  console.log(`tutor: http://localhost:${PORT}   (session ${S.id}${S.title ? ': ' + S.title : ''})`);
  console.log('type on the stage window, or in the browser console');
  if (!argv.includes('--no-open')) openInSystem(`http://localhost:${PORT}`);
  if (APP) stageSend('#!ready'); // the app shows the page now
});
function quit() { stopClaude(); for (const id of [...aheads.keys()]) dropAhead(id); if (stageAlive()) stage.kill(); process.exit(0); }
// a slip in one turn or one request is logged, and the chat goes on: Node would otherwise exit, stage and all
process.on('unhandledRejection', (e) => console.error('tutor: unhandled error (the server keeps running):', e));
process.on('SIGINT', quit);
process.on('SIGTERM', quit);
