// The same tools over HTTP, for claude.ai in the browser: Claude connects from Anthropic's servers, so the port
// is shared on the internet by Tailscale Funnel (`tutor mcp web on`), and the only path that answers carries a
// secret token (.tutor_cache/mcp-token, made once). Streamable HTTP with sessions, as claude.ai expects: an
// initialize starts one, later requests name it in mcp-session-id; a session that is quiet for half a day is
// dropped. A request naming a session this server does not know (dropped, or from before a restart) gets 404:
// that is the answer that makes an MCP client start a new session by itself. It used to get 400, and the
// connector then kept knocking with the dead id until someone reconnected it by hand.
//   node chat/mcp/http.mjs [--port 4749]        (kept running by launchd: `tutor mcp web on`)
import crypto from 'node:crypto';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { StreamableHTTPServerTransport } from '@modelcontextprotocol/sdk/server/streamableHttp.js';
import { makeServer } from './server.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const TOKEN_FILE = path.join(ROOT, '.tutor_cache', 'mcp-token');
const argv = process.argv.slice(2);
const port = Number(argv[argv.indexOf('--port') + 1]) || 4749;

export function token() {
  if (!fs.existsSync(TOKEN_FILE)) {
    fs.mkdirSync(path.dirname(TOKEN_FILE), { recursive: true });
    fs.writeFileSync(TOKEN_FILE, crypto.randomBytes(18).toString('base64url') + '\n', { mode: 0o600 });
  }
  return fs.readFileSync(TOKEN_FILE, 'utf8').trim();
}

// One line per request in the log (.tutor_cache/mcp-http.log), so "the connector stopped working" can be read
// off afterwards: did claude.ai reach this server, with what, and what was it told. Never the token, a session
// id or a body.
const note = (req, parsed, session, status) => {
  const rpc = Array.isArray(parsed) ? 'batch' : parsed?.method ? parsed.method + (parsed.params?.name ? `[${parsed.params.name}]` : '') : '-';
  console.log(`${new Date().toISOString().slice(0, 19)} ${req.method} ${rpc} session=${session} -> ${status}`);
};

const body = (req) => new Promise((ok) => { let s = ''; req.on('data', (d) => (s += d)); req.on('end', () => { try { ok(s ? JSON.parse(s) : undefined); } catch { ok(undefined); } }); });

const secret = token();
const sessions = new Map(); // mcp-session-id -> { transport, server, used }
const IDLE = 12 * 60 * 60_000;
setInterval(() => {
  for (const [id, s] of sessions) if (Date.now() - s.used > IDLE) { s.transport.close(); s.server.close(); sessions.delete(id); }
}, 60_000).unref();

http.createServer(async (req, res) => {
  const url = new URL(req.url, 'http://x');
  if (url.pathname !== `/mcp/${secret}`) { res.writeHead(404); return res.end(); }
  let parsed, how = 'none';
  try {
    parsed = req.method === 'POST' ? await body(req) : undefined;
    const id = req.headers['mcp-session-id'];
    let s = id && sessions.get(id);
    how = s ? 'known' : id ? 'unknown' : 'none';
    res.on('finish', () => note(req, parsed, how, res.statusCode));
    if (!s) {
      const refuse = (status, message) => { res.writeHead(status, { 'content-type': 'application/json' }); res.end(JSON.stringify({ jsonrpc: '2.0', error: { code: status === 404 ? -32001 : -32000, message }, id: null })); };
      if (id) return refuse(404, 'session not found: initialize again'); // the client starts a new session on 404 (MCP spec)
      if (req.method !== 'POST' || parsed?.method !== 'initialize') return refuse(400, 'no session: initialize first');
      const transport = new StreamableHTTPServerTransport({
        sessionIdGenerator: () => crypto.randomUUID(),
        onsessioninitialized: (sid) => sessions.set(sid, s),
      });
      const server = makeServer({ localFiles: false }); // the caller is remote: no reading this Mac's files for it
      s = { transport, server, used: Date.now() };
      how = 'new';
      transport.onclose = () => { if (transport.sessionId) sessions.delete(transport.sessionId); };
      await server.connect(transport);
    }
    s.used = Date.now();
    await s.transport.handleRequest(req, res, parsed);
  } catch (e) {
    if (!res.headersSent) { res.writeHead(500, { 'content-type': 'application/json' }); res.end(JSON.stringify({ error: String(e.message || e) })); }
  }
}).listen(port, '127.0.0.1', () => console.log(`tutor mcp over http: port ${port}, path /mcp/<token> (token in ${TOKEN_FILE})`));
