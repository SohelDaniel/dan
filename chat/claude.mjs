// Claude Code as the tutor reaches it: one call outside a chat's own conversation (a course planned from its
// files; `ask`: content blocks in, the reply's text out), and what the chat needs to read Claude Code's answers
// (which session ids to keep, a session that is gone, what went wrong in words). Run with no tools on the
// subscription. A failed call says why, and a session or usage limit is marked.
import { spawn } from 'node:child_process';
import { listener, promptId } from './usage.mjs';

export const CLEAN_ENV = Object.fromEntries(Object.entries(process.env)
  .filter(([k]) => !/^CLAUDECODE$|^CLAUDE_CODE_|^CLAUDE_PID$|^CLAUDE_EFFORT$/.test(k)));

const LIMIT = /hit your (session|usage) limit|usage limit reached/i;

// Claude Code is not installed, or the app was installed before it was: said in words a new user can act on. A
// spawn that fails raises 'error'; unhandled, it ended the server, which the app then started again, for ever.
export const NO_CLAUDE = 'Claude Code was not found on this Mac. Install it (https://claude.com/claude-code), run `claude` once in a terminal and sign in, then run `tutor app install` again so the app knows where it is.';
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
export const modelHelp = (err, model) => (NO_MODEL.test(err)
  ? `Claude Code would not run the tutor's model (${model}) on this account. The tutor teaches with that one model: check that the Claude plan you are signed in to includes it (in a terminal, \`claude\` and then /model shows what it offers).`
  : err);

export const startError = (e) => (e.code === 'ENOENT' ? NO_CLAUDE : `Claude Code could not be started: ${e.message}`);

// -> { text, error, limit, secs, sid }. resume: a session id from an earlier call, to go on in that conversation;
// when that conversation is no longer there, the call is made once more as a new one. why: what the call is for,
// in the usage log (usage.mjs).
export function ask({ system, content, model = 'opus', effort = 'high', cwd = process.cwd(), resume, why = 'other' }) {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const args = ['-p', '--input-format', 'stream-json', '--output-format', 'stream-json', '--verbose',
      '--tools', '', '--strict-mcp-config', '--model', model, '--effort', effort];
    if (system) args.push('--append-system-prompt', system);
    if (resume) args.push('--resume', resume);
    const p = spawn('claude', args, { cwd, env: CLEAN_ENV });
    let buf = '', text = '', error = '', err = '', sid = resume, lost = false;
    const heard = listener(() => ({ why, model, effort, prompt: system ? promptId(system) : '' }));
    p.stdout.on('data', (d) => {
      buf += d;
      let i;
      while ((i = buf.indexOf('\n')) >= 0) {
        const line = buf.slice(0, i); buf = buf.slice(i + 1);
        let e; try { e = JSON.parse(line); } catch { continue; }
        sid = savedSession(e) || sid;
        heard.event(e);
        if (lostSession(e)) lost = true;
        if (e.type === 'result') e.is_error ? (error = failure(e)) : (text = e.result || '');
      }
    });
    p.stderr.on('data', (d) => { err = (err + d).slice(-2000); });
    p.stdin.on('error', () => {});
    p.on('error', (e) => { error = startError(e); });
    p.on('close', (code) => {
      heard.flush();
      if (lost && resume) return resolve(ask({ system, content, model, effort, cwd, why })); // afresh, once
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
