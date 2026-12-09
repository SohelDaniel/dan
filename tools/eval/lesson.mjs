// A lesson as a learner meets it, for the tools that ask a model about one (sentences.mjs, student.mjs): its
// spoken sentences in order, and a frame of the stage as each one ends. A lesson here is a folder that run.mjs
// made: played.txt (what the stage was given) and scene.txt (this answer's own lines).
import fs from 'node:fs';
import path from 'node:path';
import { spawn, spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { claudeResult } from './claude-result.mjs';

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
export const TUTOR = path.join(ROOT, 'tutor');
// a model asked from inside a Claude Code session must not take itself for part of that session
export const ENV = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^CLAUDECODE$|^CLAUDE_CODE_|^CLAUDE_PID$|^CLAUDE_EFFORT$/.test(k)));

// this turn's Says with the time each starts, from a muted verbose run; a follow-up starts from an earlier stage
export function says(dir, sub = 'sent') {
  const played = path.join(dir, 'played.txt');
  const v = spawnSync(TUTOR, [played, '--snapshot', path.join(dir, sub, 'x'), '--at', 'end', '--verbose'], { cwd: ROOT, encoding: 'utf8' });
  const first = fs.readFileSync(played, 'utf8').split('\n').length - fs.readFileSync(path.join(dir, 'scene.txt'), 'utf8').split('\n').length + 1;
  const all = [...(v.stderr || '').matchAll(/^\[\s*([\d.]+)s\] line (\d+): Say:\s*"?(.*?)"?\s*$/gm)]
    .map((m) => ({ t: +m[1], line: +m[2], text: m[3].replace(/\|[^|\s]*\|/g, '').replace(/\[[^\]\s]*\]/g, '') }));
  return all.map((s, i) => ({ ...s, at: all[i + 1] ? Math.max(s.t + 0.5, all[i + 1].t - 0.15).toFixed(2) : 'end' }))
    .filter((s) => s.line >= first);
}

// the sentences, each with the frame of the stage as it ends (in dir/sub); [] when nothing is said
export function frames(dir, sub = 'sent') {
  const out = path.join(dir, sub);
  fs.rmSync(out, { recursive: true, force: true });
  fs.mkdirSync(out);
  const ss = says(dir, sub);
  if (!ss.length) return [];
  // rendering opens a hidden window, which can fail when many start at once: retry
  for (let attempt = 0; attempt < 3 && !fs.readdirSync(out).some((f) => f.startsWith('f_')); attempt++)
    spawnSync(TUTOR, [path.join(dir, 'played.txt'), '--snapshot', path.join(out, 'f'), '--at', ss.map((s) => s.at).join(',')], { cwd: ROOT });
  return ss.map((s) => ({ ...s, frame: path.join(out, `f_${s.at}.png`) }));
}

// the JSON object in a reply that may wrap it in prose or a code fence: the first '{' to the last '}' that parses
export function jsonIn(text) {
  const start = text.indexOf('{');
  for (let end = text.lastIndexOf('}'); start >= 0 && end > start; end = text.lastIndexOf('}', end - 1)) {
    try { return JSON.parse(text.slice(start, end + 1)); } catch {}
  }
  return null;
}

// One question to a model that may read the pictures in `dir`, answered as JSON ({ error } when it is none). The
// model is started with none of this user's own Claude Code set-up, where Claude Code can do that: what it is
// told is the prompt and nothing else.
const SAFE = (() => { try { return /--safe-mode\b/.test(spawnSync('claude', ['--help'], { encoding: 'utf8', env: ENV }).stdout || '') ? ['--safe-mode'] : []; } catch { return []; } })();
export function ask(prompt, { model, dir, what, effort = 'low' }) {
  return new Promise((resolve) => {
    const c = spawn('claude', ['-p', prompt, '--output-format', 'json', '--model', model, '--effort', effort, ...SAFE,
      '--strict-mcp-config', '--tools', 'Read', '--allowedTools', 'Read', '--add-dir', dir], { cwd: dir, env: ENV });
    let out = '';
    c.stdout.on('data', (d) => (out += d));
    c.on('close', () => { const res = claudeResult(out, what); resolve(jsonIn(res) || { error: res.slice(0, 300) }); });
  });
}
