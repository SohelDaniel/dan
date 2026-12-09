#!/usr/bin/env node
// A made-up release served the way GitHub serves one, for the installers' tests: a folder laid out as GitHub's,
// over HTTP on this machine only. A file is first answered with a redirect to where it really is, as GitHub does,
// and every first request is written down: that request is what GitHub's download count is made of, so the log
// is what a test reads to see what an installer would have had counted.
// While the folder holds a file named `hold`, a request for a counting file (first-install-… or update-…, never
// the list of releases, whose name on Windows ends the same way) is written down and never answered: an installer
// must not wait on its count.
//   node tests/release-server.mjs FOLDER LOG PORTFILE     (it writes its port to PORTFILE; end it by its pid)
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';

const [folder, log, portFile] = process.argv.slice(2);
if (!folder || !log || !portFile) { console.error('release-server.mjs FOLDER LOG PORTFILE'); process.exit(2); }
const root = path.resolve(folder), STORE = '/_stored';
const fileOf = (name) => { const f = path.join(root, name); return f === root || f.startsWith(root + path.sep) ? f : null; }; // never outside the folder

http.createServer((req, res) => {
  let name = '/';
  try { name = decodeURIComponent(new URL(req.url, 'http://localhost').pathname); } catch { /* not an address: answered as missing */ }
  const stored = name.startsWith(STORE + '/'), file = fileOf(stored ? name.slice(STORE.length) : name);
  if (!stored) fs.appendFileSync(log, `${req.method} ${name}\n`);
  if (/\/(first-install|update)-(macos|windows)\.txt$/.test(name) && fs.existsSync(path.join(root, 'hold'))) return; // never answered
  if (!file || !fs.existsSync(file) || !fs.statSync(file).isFile()) { res.writeHead(404, { 'content-type': 'text/plain' }); res.end('Not Found'); return; }
  if (!stored) { res.writeHead(302, { location: STORE + name }); res.end(); return; }
  const data = fs.readFileSync(file);
  res.writeHead(200, { 'content-type': 'application/octet-stream', 'content-length': data.length });
  res.end(req.method === 'HEAD' ? undefined : data);
}).listen(0, '127.0.0.1', function () { fs.writeFileSync(portFile, String(this.address().port)); });
