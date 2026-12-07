// Claude Code as the tutor reaches it: one call outside a chat's own conversation (a course planned from its
// files; `ask`: content blocks in, the reply's text out), and what the chat needs to read Claude Code's answers
// (which session ids to keep, a session that is gone, what went wrong in words). Run with no tools on the
// subscription. A failed call says why, and a session or usage limit is marked.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { listener, promptId } from './usage.mjs';
import crypto from 'node:crypto';
import { INSTALLED, kept, work } from './paths.mjs';
import { WINDOWS, COMPUTER, TERMINAL, appSupport, whereIs, spawn, execFile, execFileSync } from './system.mjs';

export const CLEAN_ENV = Object.fromEntries(Object.entries(process.env)
  .filter(([k]) => !/^CLAUDECODE$|^CLAUDE_CODE_|^CLAUDE_PID$|^CLAUDE_EFFORT$/.test(k)));

// The program that is Claude Code: `claude`, wherever the PATH has it. A test may name a stand-in instead
// (TUTOR_CLAUDE: a program and the arguments it begins with, one a line): on a Mac the tests' stand-in is a
// script first on the PATH under the name `claude`, and Windows runs no script by a bare name.
const [PROGRAM, ...FIRST] = (process.env.TUTOR_CLAUDE || 'claude').split('\n');
export const claude = (args) => [PROGRAM, [...FIRST, ...args]]; // spawn(...claude(args), options)
export const claudeAt = () => (PROGRAM === 'claude' ? whereIs('claude') : PROGRAM); // where it is: '' when not installed

// Where the tutor's Claudes run: one fixed, empty folder outside any repository. Claude Code gives a model what it
// finds around the folder it is started in. Started inside this repository (each chat in its own folder, as it
// was until 2026-12-05), the tutor was handed the repository's CLAUDE.md and the index of a developer's notes with
// every question, and since the folder's path stands in the system prompt ahead of the tutor's own, no two chats
// shared a cached prompt: each new chat wrote the whole of it afresh.
const HOME = process.env.TUTOR_CLAUDE_HOME || (INSTALLED ? kept('claude') : path.join(appSupport(), 'Tutor', 'claude'));
export function claudeHome() { fs.mkdirSync(HOME, { recursive: true }); return HOME; }
// Claude Code keeps a conversation under the folder it was started in. A chat begun before the shared folder
// (no `home` in its session.json) goes on in its own, where its conversation is.
export const chatHome = (chat) => (chat.home === 'shared' ? claudeHome() : chat.dir);

// How every Claude of the tutor's is started: no tools, no MCP servers, and none of the customisations of the
// Claude Code it runs on (--safe-mode: no CLAUDE.md, hooks, skills or plugins of the user's; a SessionStart hook
// once made every question of a friend's fail). --exclude-dynamic-system-prompt-sections keeps the folder and the
// date out of the system prompt, so it is the same text for every chat. An older Claude Code that lacks one of
// the two is started without it.
const WANTED = ['--safe-mode', '--exclude-dynamic-system-prompt-sections'];
export const flagsIn = (help) => WANTED.filter((f) => String(help).includes(f)); // those of the two a Claude Code's --help names
let has = null;
function wanted() {
  if (has) return has;
  let help = '';
  try { help = execFileSync(...claude(['--help']), { env: CLEAN_ENV, encoding: 'utf8', timeout: 5000, stdio: ['ignore', 'pipe', 'ignore'] }); } catch {}
  return (has = flagsIn(help));
}
// Windows gives a program at most 32,767 characters of arguments, and the tutor's prompt is three times that
// (the first start there: "spawn ENAMETOOLONG"). So there the prompt is handed over as a file, which Claude Code
// reads (--append-system-prompt-file). The file is named by what it says: a prompt is written once.
export function promptFile(system, dir = work('.tutor_cache', 'prompts')) {
  const file = path.join(dir, crypto.createHash('sha1').update(system).digest('hex').slice(0, 16) + '.md');
  if (!fs.existsSync(file)) { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(file, system); }
  return file;
}
// resume: a conversation to go on in; fork: go on in a copy of it, which the conversation itself never sees;
// stream: the answer as it is written, not only when it is whole. byFile: the prompt as a file, not an argument
export function claudeArgs({ model, effort, system, resume, fork = false, stream = false, byFile = WINDOWS }) {
  const args = ['-p', '--input-format', 'stream-json', '--output-format', 'stream-json', '--verbose', ...(stream ? ['--include-partial-messages'] : []),
    '--tools', '', '--strict-mcp-config', ...wanted(), '--model', model, '--effort', effort];
  if (system) args.push(...(byFile ? ['--append-system-prompt-file', promptFile(system)] : ['--append-system-prompt', system]));
  if (resume) args.push('--resume', resume, ...(fork ? ['--fork-session'] : []));
  return args;
}

const LIMIT = /hit your (session|usage) limit|usage limit reached/i;

// Claude Code is not installed, or the developer's app was installed before it was: said in words a new user can
// act on. A spawn that fails raises 'error'; unhandled, it ended the server, which the app then started again,
// for ever.
export const CLAUDE_INSTALL = WINDOWS ? 'irm https://claude.ai/install.ps1 | iex' : 'curl -fsSL https://claude.ai/install.sh | bash'; // Anthropic's own installer: no Node needed, ~/.local/bin/claude
export const NO_CLAUDE = INSTALLED
  ? `Claude Code was not found on this ${COMPUTER}. Open Settings: the set-up there has the two lines to paste in ${TERMINAL}.`
  : `Claude Code was not found on this ${COMPUTER}. Install it (https://claude.com/claude-code), run \`claude\` once in a terminal and sign in${WINDOWS ? '.' : ', then run `tutor app install` again so the app knows where it is.'}`;
// The line that signs Claude Code in, as a learner pastes it. Claude Code is named by where it is, or where its
// installer puts it: a terminal opened before the install does not have it on its PATH yet. PowerShell runs a
// program named in quotes only after "&" (and a folder with a space in its name needs the quotes).
export function signInLine(at = claudeAt(), windows = WINDOWS, home = os.homedir()) {
  if (windows) return `& ${at ? `'${at.replaceAll("'", "''")}'` : '"$HOME\\.local\\bin\\claude.exe"'} auth login`;
  return `${(at || '~/.local/bin/claude').replace(home, '~')} auth login`;
}
// Is Claude Code signed in? It says so itself (`claude auth status --json`, Claude Code 2.1, a fifth of a second).
// Only its yes or no is read, never who is signed in. null: it cannot be told (no Claude Code, or one too old
// to say), and nobody is nagged about what cannot be told. A Claude Code whose --help names no `auth` is not
// asked: it would take the two words for a question.
export const saysAuth = (help) => /^\s+auth\b/m.test(String(help));
let auth = null;
export function signedIn({ timeout = 4000 } = {}) {
  return new Promise((done) => {
    if (auth === null) {
      try { auth = saysAuth(execFileSync(...claude(['--help']), { env: CLEAN_ENV, encoding: 'utf8', timeout: 5000, stdio: ['ignore', 'pipe', 'ignore'] })); }
      catch (e) { if (e.code !== 'ENOENT') auth = false; } // not there yet: asked again once it is
    }
    if (!auth) return done(null);
    const child = execFile(...claude(['auth', 'status', '--json']), { env: CLEAN_ENV, cwd: claudeHome(), timeout, encoding: 'utf8' }, (err, stdout) => {
      let said = null;
      try { said = JSON.parse(String(stdout).slice(String(stdout).indexOf('{'))); } catch {}
      done(said && typeof said.loggedIn === 'boolean' ? said.loggedIn : null);
    });
    child.on('error', () => {}); // no Claude Code: the callback has said so
    child.stdin?.end();
  });
}
// A session id is one to keep only once a conversation has been written down under it: an assistant's message, or
// a result that did not fail. A Claude Code with a SessionStart hook sends events carrying an id the moment it
// starts, before any message is saved, and a failed result carries the id of a session that never was. Kept,
// either made the next start --resume a conversation that does not exist, and every question of the chat then
// failed at once (a friend's first run, 2026-12-04).
export const savedSession = (e) =>
  ((e?.type === 'assistant' || (e?.type === 'result' && !e.is_error)) && typeof e.session_id === 'string' ? e.session_id : '');
// The result of a --resume whose session is not there: never saved, or cleaned away since.
export const lostSession = (e) =>
  e?.type === 'result' && !!e.is_error && [...(e.errors || []), e.result].some((t) => /No conversation found/i.test(String(t ?? '')));
// What went wrong, in Claude Code's own words: the text of a failed result is in `errors`, and `result` is empty.
export const failure = (e) => String(e.result || (e.errors || []).join('; ') || e.subtype || 'failed');
// Claude Code would not run the tutor's model: the plan signed in to has none of it, or the name is not one it
// knows. Its own words end "Run --model to pick a different model", which nobody in the app can do, and the
// tutor has one model on purpose: said for a learner instead.
const NO_MODEL = /issue with the selected model|not have access to (it|this model|that model)/i;
// What Claude Code answers when nobody is signed in (it names its own /login) or the sign-in has run out: "Failed
// to authenticate: OAuth session expired and could not be refreshed" (2.1.211, met on Windows).
const NO_SIGN_IN = /\/login\b|not logged in|authentication_error|failed to authenticate|OAuth (session|token)[^.;]*(expired|revoked)/i;
export const modelHelp = (err, model) => (NO_MODEL.test(err)
  ? `Claude Code would not run the tutor's model (${model}) on this account. The tutor teaches with that one model: check that the Claude plan you are signed in to includes it (in a terminal, \`claude\` and then /model shows what it offers).`
  : NO_SIGN_IN.test(err) ? `Claude Code is not signed in on this ${COMPUTER}. In ${TERMINAL}, run \`claude auth login\` and sign in with your Claude account, then ask again. (Claude Code said: ${err})`
  : err);

export const startError = (e) => (e.code === 'ENOENT' ? NO_CLAUDE : `Claude Code could not be started: ${e.message}`);

// -> { text, error, limit, secs, sid }. resume: a session id from an earlier call, to go on in that conversation;
// when that conversation is no longer there, the call is made once more as a new one (afresh: false answers with
// the error instead). fork: the conversation is read, not added to (the answer is in a conversation of its own,
// whose id comes back as sid); a fork runs in the folder its conversation began in. why: what the call is for,
// and chat, turn: whose it is, in the usage log (usage.mjs). onText: given the answer piece by piece as it is
// written. signal: an AbortSignal that gives the call up (it then answers with the error 'given up').
export function ask({ system, content, model = 'opus', effort = 'high', cwd = claudeHome(), resume, fork = false, afresh = true, why = 'other', chat = '', turn, onText, signal }) {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const p = spawn(...claude(claudeArgs({ model, effort, system, resume, fork, stream: !!onText })), { cwd, env: CLEAN_ENV });
    let buf = '', text = '', error = '', err = '', sid = fork ? null : resume, lost = false;
    const heard = listener(() => ({ why, ...(chat ? { chat } : {}), ...(turn ? { turn } : {}), model, effort, prompt: system ? promptId(system) : '' }));
    signal?.addEventListener('abort', () => { error = 'given up'; p.kill(); }, { once: true });
    p.stdout.on('data', (d) => {
      buf += d;
      let i;
      while ((i = buf.indexOf('\n')) >= 0) {
        const line = buf.slice(0, i); buf = buf.slice(i + 1);
        let e; try { e = JSON.parse(line); } catch { continue; }
        sid = savedSession(e) || sid;
        heard.event(e);
        if (lostSession(e)) lost = true;
        if (e.type === 'stream_event' && e.event?.type === 'content_block_delta' && e.event.delta?.type === 'text_delta') onText?.(e.event.delta.text);
        if (e.type === 'result') e.is_error ? (error = failure(e)) : (text = e.result || '');
      }
    });
    p.stderr.on('data', (d) => { err = (err + d).slice(-2000); });
    p.stdin.on('error', () => {});
    p.on('error', (e) => { error = startError(e); });
    p.on('close', (code) => {
      heard.flush();
      if (lost && resume && afresh && !signal?.aborted) return resolve(ask({ system, content, model, effort, cwd, why, chat, turn, onText, signal })); // afresh, once
      if (!text && !error) error = err.trim().split('\n').pop() || `claude exited with ${code}`;
      const limit = LIMIT.test(error) || LIMIT.test(text.slice(0, 300));
      if (limit && !error) { error = text.slice(0, 200); text = ''; }
      resolve({ text, error, limit, secs: (Date.now() - t0) / 1000, sid });
    });
    p.stdin.end(JSON.stringify({ type: 'user', message: { role: 'user', content } }) + '\n');
  });
}

// The body of the first ```name fence in a reply ('' if none).
export function fence(reply, name) {
  const m = reply.match(new RegExp('```\\s*' + name + '\\b[^\\n]*\\n([\\s\\S]*?)\\n```'));
  return m ? m[1] : '';
}
