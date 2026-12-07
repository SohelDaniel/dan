// Which Claude session ids the tutor keeps, and what it does when a session it meant to carry on is not there.
//   node tests/claude-session.mjs        (make test runs it)
// The second half talks to tests/fake-claude.mjs, a stand-in that behaves as a Claude Code with a SessionStart hook.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { claudeStandIn } from './stand-in.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'claude-session-'));
// the stand-in goes first on the path, under Claude Code's name; it is told where its "saved sessions" live
Object.assign(process.env, claudeStandIn(scratch));
process.env.FAKE_SESSIONS = path.join(scratch, 'sessions.json');
process.env.TUTOR_USAGE = path.join(scratch, 'usage'); // these calls are not the learner's: their lines stay out of the real log
process.env.TUTOR_CLAUDE_HOME = path.join(scratch, 'home'); // nor is a folder made in the learner's Library
const { ask, claudeArgs, promptFile, claudeHome, chatHome, flagsIn, savedSession, lostSession, failure, modelHelp, CLEAN_ENV } = await import('../chat/claude.mjs'); // (it reads the environment as it loads)

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- the events, as Claude Code sends them
const hook = { type: 'system', subtype: 'hook_started', hook_event: 'SessionStart', session_id: 'at-start' };
const lost = { type: 'result', subtype: 'error_during_execution', is_error: true, errors: ['No conversation found with session ID: 1111'], session_id: 'never-saved' };
check('an id sent as Claude starts, before any message, is not one to keep', savedSession(hook) === '');
check('nor is the id on a result that failed', savedSession(lost) === '');
check("an assistant's message is saved under its id", savedSession({ type: 'assistant', session_id: 'abc' }) === 'abc');
check('and so is a result that did not fail', savedSession({ type: 'result', is_error: false, session_id: 'abc' }) === 'abc');
check('a resume that finds no conversation is known for what it is', lostSession(lost) && !lostSession({ type: 'result', is_error: true, errors: ['rate limited'] }) && !lostSession(hook));
check('what went wrong is said in Claude Code\'s words, not as "error_during_execution"', failure(lost) === 'No conversation found with session ID: 1111', failure(lost));
// what Claude Code answers for a model it will not run (read off the real one, 2026-12-05)
const noModel = "There's an issue with the selected model (opus). It may not exist or you may not have access to it. Run --model to pick a different model.";
check('a model Claude Code will not run is said in words a learner can act on, with no flag to type',
  /would not run the tutor's model \(opus\)/.test(modelHelp(noModel, 'opus')) && !/--model/.test(modelHelp(noModel, 'opus')), modelHelp(noModel, 'opus'));
const signedOut = ['Failed to authenticate: OAuth session expired and could not be refreshed', 'Invalid API key · Please run /login', 'Not logged in · Please run /login'];
check('a sign-in that was never made, or has run out, is answered with what to do, Claude Code\'s own words kept',
  signedOut.every((t) => /is not signed in on this/.test(modelHelp(t, 'opus')) && /claude auth login/.test(modelHelp(t, 'opus')) && modelHelp(t, 'opus').includes(t)), signedOut.map((t) => modelHelp(t, 'opus')));
check('and any other failure is left as it is', modelHelp(failure(lost), 'opus') === failure(lost) && modelHelp("You've hit your usage limit", 'opus') === "You've hit your usage limit");

// ---- how a Claude of the tutor's is started, and where
const args = claudeArgs({ model: 'opus', effort: 'high', system: 'the prompt', resume: 'abc' });
const after = (flag) => args[args.indexOf(flag) + 1];
check('with no tools and no MCP servers', after('--tools') === '' && args.includes('--strict-mcp-config'));
check('and none of what the user\'s Claude Code is customised with: its CLAUDE.md, hooks and skills', args.includes('--safe-mode') && args.includes('--exclude-dynamic-system-prompt-sections'), args);
check('a Claude Code that lacks those flags is started without them', flagsIn('  --model <model>\n  --tools <tools...>').length === 0 && flagsIn('  --safe-mode   Start with all customizations disabled').join() === '--safe-mode');
check('a conversation is carried on, and only a fork leaves it untouched', after('--resume') === 'abc' && !args.includes('--fork-session') &&
  claudeArgs({ model: 'opus', effort: 'low', resume: 'abc', fork: true }).includes('--fork-session') && !claudeArgs({ model: 'opus', effort: 'low', fork: true }).includes('--fork-session'));
check('the answer is streamed only when asked', !args.includes('--include-partial-messages') && claudeArgs({ model: 'opus', effort: 'high', stream: true }).includes('--include-partial-messages'));
// Windows gives a program 32,767 characters of arguments at most; the tutor's prompt is about 104,000
const long = 'A prompt as long as the tutor\'s. '.repeat(3200), prompts = path.join(scratch, 'prompts');
const filed = claudeArgs({ model: 'opus', effort: 'high', system: long, byFile: true }), file = filed[filed.indexOf('--append-system-prompt-file') + 1];
check('a prompt too long for Windows to pass is handed over as a file, whole', long.length > 100000 && !filed.includes('--append-system-prompt') && filed.join(' ').length < 2000 &&
  fs.readFileSync(file, 'utf8') === long, filed.join(' ').length);
fs.rmSync(file); // (it lay among the tutor's caches: this test's own)
check('one prompt is one file, written once, and another prompt another', promptFile(long, prompts) === promptFile(long, prompts) && fs.readdirSync(prompts).length === 1 &&
  promptFile(long + '.', prompts) !== promptFile(long, prompts) && fs.readFileSync(promptFile(long + '.', prompts), 'utf8') === long + '.');
check('where the arguments have room, the prompt is one of them as it always was', claudeArgs({ model: 'opus', effort: 'high', system: long, byFile: false }).includes(long));
check('it runs in one folder that is made for it, empty and outside this repository', claudeHome() === path.join(scratch, 'home') && fs.readdirSync(claudeHome()).length === 0 &&
  path.relative(path.resolve(HERE, '..'), claudeHome()).startsWith('..'), claudeHome());
check('a chat\'s conversation is in the shared folder, or for an older chat in its own', chatHome({ home: 'shared', dir: '/x/chat' }) === claudeHome() && chatHome({ dir: '/x/chat' }) === '/x/chat');

// ---- a call, with the stand-in: a start-up hook, and sessions that may be gone
const say = (text) => [{ type: 'text', text }];
const first = await ask({ content: say('one'), cwd: scratch });
const saved = Object.keys(JSON.parse(fs.readFileSync(process.env.FAKE_SESSIONS, 'utf8')));
check('a first call answers', !first.error && /turn 1/.test(first.text), first);
check('and keeps the id its answer was saved under, not the one sent at start-up', saved.length === 1 && first.sid === saved[0], [first.sid, saved]);
const second = await ask({ content: say('two'), cwd: scratch, resume: first.sid });
check('a call that carries the conversation on finds it', !second.error && /turn 2/.test(second.text) && second.sid === first.sid, second);
const gone = await ask({ content: say('three'), cwd: scratch, resume: '11111111-2222-4333-8444-555555555555' });
check('a call on a conversation that is not there is made again as a new one', !gone.error && /turn 1/.test(gone.text) && gone.sid !== '11111111-2222-4333-8444-555555555555', gone);

// ---- a call made ahead of its use: read as it is written, not made afresh, and given up
const sessions = () => JSON.parse(fs.readFileSync(process.env.FAKE_SESSIONS, 'utf8'));
const before = Object.keys(sessions()).length;
const none = await ask({ content: say('four'), cwd: scratch, resume: '11111111-2222-4333-8444-555555555555', afresh: false });
check('told not to start afresh, a call on a conversation that is not there fails and starts none', /No conversation found/.test(none.error) && !none.text && Object.keys(sessions()).length === before, none);
CLEAN_ENV.FAKE_SLOW = '300'; // (the stand-in now writes half its answer at once and the rest after that long)
const pieces = [];
const fork = await ask({ content: say('five'), cwd: scratch, resume: first.sid, fork: true, onText: (v) => pieces.push(v) });
check('a fork answers in a conversation of its own, from where the one it read stands', !fork.error && /turn 3/.test(fork.text) && fork.sid && fork.sid !== first.sid && sessions()[first.sid] === 2, [fork, sessions()]);
check('an answer is given piece by piece as it is written', pieces.length === 2 && pieces.join('') === fork.text, pieces);
CLEAN_ENV.FAKE_SLOW = '5000';
const stop = new AbortController(), t0 = Date.now();
setTimeout(() => stop.abort(), 200);
const up = await ask({ content: say('six'), cwd: scratch, signal: stop.signal });
check('a call given up ends at once, with that as its error', up.error === 'given up' && !up.text && Date.now() - t0 < 2000, [up, Date.now() - t0]);
delete CLEAN_ENV.FAKE_SLOW;

fs.rmSync(scratch, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
