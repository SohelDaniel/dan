// The tutor as tools for any Claude chat (Claude Code, the Claude desktop app): an MCP server over stdio.
// Thin on purpose: it talks HTTP to the running tutor (chat/server.mjs, started here if it isn't), and the
// tutor's own Claude writes every scene with the full prompt, examples and toolbox. The chat's Claude only
// writes a brief. Registered by `tutor mcp install`.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { z } from 'zod';
import { McpServer } from '@modelcontextprotocol/sdk/server/mcp.js';
import { StdioServerTransport } from '@modelcontextprotocol/sdk/server/stdio.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const PORT = Number(process.env.TUTOR_PORT || 4747);
const BASE = `http://localhost:${PORT}`;

const text = (s) => ({ content: [{ type: 'text', text: String(s) }] });
const getJson = (p) => fetch(BASE + p).then((r) => r.json());
const postJson = (p, b) => fetch(BASE + p, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(b || {}) }).then((r) => r.json());
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// The tutor, running: started in the background when it isn't (the engine must be built: `tutor` once by hand).
async function ensureTutor() {
  try { return await getJson('/api/info'); } catch {}
  if (!fs.existsSync(path.join(ROOT, 'tutor'))) throw new Error('the engine is not built: run `tutor` once in a terminal');
  const log = path.join(ROOT, '.tutor_cache', 'server.log');
  fs.mkdirSync(path.dirname(log), { recursive: true });
  const out = fs.openSync(log, 'a');
  // the app, when it is installed: the stage then appears in its window, not as a window of its own
  const app = path.join(os.homedir(), 'Applications', 'Tutor.app');
  if (fs.existsSync(app)) spawn('open', ['-g', app], { stdio: 'ignore' }).unref();
  else spawn(process.execPath, [path.join(ROOT, 'chat', 'server.mjs'), '--no-open'], { cwd: ROOT, detached: true, stdio: ['ignore', out, out] }).unref();
  for (let i = 0; i < 100; i++) {
    await sleep(300);
    try { return await getJson('/api/info'); } catch {}
  }
  throw new Error(`the tutor did not start (see ${log})`);
}

// Follows the tutor's event stream and collects what it says: until the turn is spoken (idle), or, with
// firstOnly, until it has started (clients time a tool call out after a minute; the stage keeps going).
async function spokenUntilIdle({ timeoutMs = 6 * 60_000, firstOnly = false } = {}) {
  const ctrl = new AbortController();
  const timer = setTimeout(() => ctrl.abort(), timeoutMs);
  const said = []; let error = '';
  try {
    const res = await fetch(BASE + '/api/events', { signal: ctrl.signal });
    const reader = res.body.getReader();
    const dec = new TextDecoder();
    let buf = '', started = false;
    outer: for (;;) {
      const { value, done } = await reader.read();
      if (done) break;
      buf += dec.decode(value, { stream: true });
      let i;
      while ((i = buf.indexOf('\n\n')) >= 0) {
        const chunk = buf.slice(0, i); buf = buf.slice(i + 2);
        const line = chunk.split('\n').find((l) => l.startsWith('data:'));
        if (!line) continue;
        let e; try { e = JSON.parse(line.slice(5)); } catch { continue; }
        if (e.t === 'say') { started = true; said.push(e.text); if (firstOnly) break outer; }
        else if (e.t === 'error') { error = e.text || e.message || 'error'; break outer; }
        else if (e.t === 'idle' && started) break outer;
      }
    }
  } catch (e) { if (e.name !== 'AbortError') throw e; }
  finally { clearTimeout(timer); ctrl.abort(); }
  return { said, error };
}

// Files for the tutor, in the shape the browser sends: name, type, base64. Text files go as text/plain.
const MIME = { '.pdf': 'application/pdf', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.gif': 'image/gif', '.webp': 'image/webp' };
function fileBlocks(paths = []) {
  return paths.map((p) => {
    const f = path.resolve(p);
    if (!fs.existsSync(f)) throw new Error(`no such file: ${p}`);
    return { name: path.basename(f), type: MIME[path.extname(f).toLowerCase()] || 'text/plain', data: fs.readFileSync(f).toString('base64') };
  });
}

// The tools, on a fresh McpServer.
export function makeServer() {
const server = new McpServer({ name: 'tutor', version: '1.0.0' });

const BRIEF = `The brief is what the tutor is told, as if the learner asked it: write it in the learner's words, from their side.
Put in it: the question or thing to explain; what the conversation already established (facts, notation, examples
used, where the learner got stuck); the learner's level; what to show first if you have a view. Plain prose, 3-10
sentences. Never markup, drawing instructions, colours or positions: the tutor decides how to draw.`;

server.registerTool('show', {
  title: 'Explain on the stage',
  description: `Hand the current topic to the visual tutor: it explains it aloud while drawing on its stage window (a 3Blue1Brown-style animated explanation), using its own prompt and examples. Use when the learner asks to see something, to "use the engine/tutor/stage", or when a picture would teach better than text. Returns as soon as the tutor starts speaking (under a minute), with its first words; the explanation goes on by itself for a few minutes. Then tell the learner to look at the stage window; the stage tool later shows what was drawn. The learner can keep asking there, or here.\n\n${BRIEF}`,
  inputSchema: {
    brief: z.string().describe('what to explain, as the learner would ask it, with the context from this conversation'),
    files: z.array(z.string()).optional().describe('local paths of files to show the tutor with the brief (PDF, images, text, code)'),
    new_chat: z.boolean().optional().describe('start a fresh stage and tutor conversation first (default: continue the current one)'),
  },
}, async ({ brief, files, new_chat }) => {
  const blocks = fileBlocks(files); // first: a file that is not there sends nothing
  await ensureTutor();
  if (new_chat) await postJson('/api/new');
  const waiting = spokenUntilIdle({ firstOnly: true, timeoutMs: 50_000 });
  await sleep(100);
  const r = await postJson('/api/send', { text: brief, handoff: true, files: blocks });
  if (r.error) return text(`the tutor refused: ${r.error}`);
  const { said, error } = await waiting;
  const info = await getJson('/api/info');
  return text([error ? `The tutor stopped with an error: ${error}` : said.length ? 'The tutor is explaining it on the stage now.' : 'The tutor is still thinking; it will start on the stage shortly.',
    said.length ? `It began: "${said[0]}"` : '', `Chat: ${info.session}`].filter(Boolean).join('\n\n'));
});

server.registerTool('ask', {
  title: 'Ask about this moment of the lesson',
  description: 'A side question about what is on the stage right now ("why is that 6?"): the lesson stops at its sentence, the tutor answers on the stage from that exact picture, and the lesson then goes on from that sentence. Returns the answer\'s words.',
  inputSchema: { question: z.string() },
}, async ({ question }) => {
  await ensureTutor();
  const ctrl = new AbortController();
  const res = await fetch(BASE + '/api/events', { signal: ctrl.signal });
  await postJson('/api/again', { text: question });
  const reader = res.body.getReader(); const dec = new TextDecoder();
  let buf = '', spoken = null, state = '';
  const timer = setTimeout(() => ctrl.abort(), 4 * 60_000);
  try {
    for (;;) {
      const { value, done } = await reader.read();
      if (done) break;
      buf += dec.decode(value, { stream: true });
      let i;
      while ((i = buf.indexOf('\n\n')) >= 0) {
        const chunk = buf.slice(0, i); buf = buf.slice(i + 2);
        const line = chunk.split('\n').find((l) => l.startsWith('data:'));
        let e; try { e = JSON.parse(line?.slice(5) || ''); } catch { continue; }
        if (e.t === 'aside' && (e.state === 'playing' || e.state === 'failed')) { spoken = e.spoken || []; state = e.state; break; }
      }
      if (state) break;
    }
  } catch (e) { if (e.name !== 'AbortError') throw e; }
  finally { clearTimeout(timer); ctrl.abort(); }
  return text(state === 'failed' ? 'The tutor could not answer that.' : spoken ? `The answer is playing on the stage; the lesson goes on after it. It says:\n${spoken.join('\n')}` : 'No answer arrived in time.');
});

server.registerTool('stage', {
  title: 'What is on the stage',
  description: 'The tutor\'s current scene as its markup (what is drawn now), the chat id, and whether it is busy. Use to see what the learner is looking at before adding to it.',
  inputSchema: {},
}, async () => {
  const info = await ensureTutor();
  const frame = path.join(ROOT, 'chat', 'sessions', info.session, 'frame_end.png');
  return text(`Chat ${info.session} (${info.busy ? 'busy' : 'idle'}).\n\nStage:\n${info.state?.trim() || '(empty)'}\n\n${fs.existsSync(frame) ? `Last frame: ${frame}` : ''}`);
});

return server;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url))
  await makeServer().connect(new StdioServerTransport());
