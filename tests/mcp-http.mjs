// The tutor's tools over HTTP (chat/mcp/http.mjs), as claude.ai's connector uses them: an initialize starts a
// session; a request naming a session the server does not know (it was dropped, or the server restarted) is
// answered 404, which is what makes an MCP client start a new session by itself, and that new session works; a
// request with no session that is not an initialize is 400; any path but /mcp/<token> is 404.
// The 404 is the fix under test: the server answered 400, and the connector stayed dead until reconnected by hand.
//   node tests/mcp-http.mjs        (cd chat/mcp && npm install once)
import fs from 'node:fs';
import net from 'node:net';
import path from 'node:path';
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

const freePort = () => new Promise((ok) => { const s = net.createServer(); s.listen(0, '127.0.0.1', () => { const p = s.address().port; s.close(() => ok(p)); }); });
const port = await freePort();
const child = spawn(process.execPath, [path.join(ROOT, 'chat/mcp/http.mjs'), '--port', String(port)], { stdio: ['ignore', 'pipe', 'inherit'] });
await new Promise((ok, no) => {
  child.stdout.on('data', (d) => { if (String(d).includes(String(port))) ok(); });
  child.on('exit', (c) => no(new Error(`http.mjs exited (${c})`)));
  setTimeout(() => no(new Error('http.mjs did not start')), 8000);
});

const token = fs.readFileSync(path.join(ROOT, '.tutor_cache', 'mcp-token'), 'utf8').trim();
const url = `http://127.0.0.1:${port}/mcp/${token}`;
const post = (body, sid, to = url) => fetch(to, {
  method: 'POST',
  headers: { 'content-type': 'application/json', accept: 'application/json, text/event-stream', ...(sid ? { 'mcp-session-id': sid } : {}) },
  body: JSON.stringify(body),
});
const init = { jsonrpc: '2.0', id: 1, method: 'initialize', params: { protocolVersion: '2025-03-26', capabilities: {}, clientInfo: { name: 'test', version: '0' } } };
const list = { jsonrpc: '2.0', id: 2, method: 'tools/list' };
const start = async () => {
  const r = await post(init);
  const sid = r.headers.get('mcp-session-id');
  await r.text();
  if (sid) await (await post({ jsonrpc: '2.0', method: 'notifications/initialized' }, sid)).text();
  return { status: r.status, sid };
};

try {
  const first = await start();
  check('initialize starts a session', first.status === 200 && !!first.sid, first);
  let r = await post(list, first.sid);
  let body = await r.text();
  check('the session lists the tools', r.status === 200 && body.includes('"show"'), [r.status, body.slice(0, 120)]);

  r = await post(list, '00000000-dead-beef-0000-000000000000');
  body = await r.text();
  check('an unknown session is 404, so the client starts a new one', r.status === 404, [r.status, body.slice(0, 120)]);
  const again = await start();
  r = await post(list, again.sid);
  body = await r.text();
  check('the new session after a 404 works', again.status === 200 && again.sid !== first.sid && r.status === 200 && body.includes('"show"'), [again, r.status]);

  r = await post(list);
  await r.text();
  check('no session and not an initialize is 400', r.status === 400, r.status);
  r = await post(init, null, `http://127.0.0.1:${port}/mcp/not-the-token`);
  await r.text();
  check('a path without the token is 404', r.status === 404, r.status);
} finally {
  child.kill();
}
process.exit(failed ? 1 : 0);
