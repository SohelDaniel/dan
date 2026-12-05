// Which Claude session ids the tutor keeps, and what it does when a session it meant to carry on is not there.
//   node tests/claude-session.mjs        (make test runs it)
// The second half talks to tests/fake-claude.mjs, a stand-in that behaves as a Claude Code with a SessionStart hook.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'claude-session-'));
// the stand-in goes first on the path, under Claude Code's name; it is told where its "saved sessions" live
fs.copyFileSync(path.join(HERE, 'fake-claude.mjs'), path.join(scratch, 'claude'));
fs.chmodSync(path.join(scratch, 'claude'), 0o755);
process.env.PATH = scratch + path.delimiter + process.env.PATH;
process.env.FAKE_SESSIONS = path.join(scratch, 'sessions.json');
process.env.TUTOR_USAGE = path.join(scratch, 'usage'); // these calls are not the learner's: their lines stay out of the real log
const { ask, savedSession, lostSession, failure, modelHelp } = await import('../chat/claude.mjs'); // (it reads the environment as it loads)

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
check('and any other failure is left as it is', modelHelp(failure(lost), 'opus') === failure(lost) && modelHelp("You've hit your usage limit", 'opus') === "You've hit your usage limit");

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

fs.rmSync(scratch, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
