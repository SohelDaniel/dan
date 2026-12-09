// A day of use, counted (chat/count.mjs): when a request is due, that it is one request to the release's own
// file and says nothing, that a day is counted once, that nothing is counted for a Dan that is no installed
// release or whose learner said no, and that a failure neither throws nor is kept. The server and the page have it.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { due, count, addressOf, dayOf, FILES } from '../chat/count.mjs';
import { choices } from '../chat/settings.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const box = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-count-'));
const stamp = path.join(box, 'used');
const asked = [];
const net = (answer) => async (url, opt) => { asked.push({ url, opt }); if (answer === 'down') throw new Error('offline'); return { ok: answer !== 404 }; };
const dan = { installed: true, version: '1.4.0', system: 'mac', stamp, today: '2026-12-10', env: {} };

check('an installed release that has not counted today is due', due({ ...dan, last: '2026-12-09' }) && due({ ...dan, last: '' }));
check('not a Dan run from its repository, a version that is no release, a system it has no file for', !due({ ...dan, installed: false }) && !due({ ...dan, version: 'dev' }) && !due({ ...dan, version: 'a1b2c3d' }) && !due({ ...dan, system: 'linux' }));
check('not when the learner said no, in a test, or twice a day', !due({ ...dan, on: false }) && !due({ ...dan, env: { DAN_NO_COUNT: '1' } }) && !due({ ...dan, last: '2026-12-10' }));
check('the day is the learner\'s own', dayOf(new Date(2026, 11, 9, 23, 59)) === '2026-12-09' && dayOf(new Date(2027, 0, 1, 0, 1)) === '2027-01-01');
check('the address is the file of the release the app is', addressOf('1.4.0', 'mac') === 'https://github.com/SohelDaniel/dan/releases/download/v1.4.0/used-macos.txt'
  && addressOf('1.4.0', 'windows').endsWith('/v1.4.0/used-windows.txt') && Object.keys(FILES).join() === 'mac,windows');

let did = await count({ ...dan, fetch: net(200) });
check('a day of use is one request for that file', did === true && asked.length === 1 && asked[0].url === addressOf('1.4.0', 'mac'), asked);
check('which carries nothing: no body, no header, no query', !asked[0].url.includes('?') && Object.keys(asked[0].opt).join() === 'signal', asked[0]);
check('and the day is kept', fs.readFileSync(stamp, 'utf8').trim() === '2026-12-10');
did = await count({ ...dan, fetch: net(200) });
check('the same day asks nothing more', did === false && asked.length === 1);
did = await count({ ...dan, today: '2026-12-11', fetch: net(200) });
check('the next day asks once more', did === true && asked.length === 2 && fs.readFileSync(stamp, 'utf8').trim() === '2026-12-11');
did = await count({ ...dan, today: '2026-12-12', on: false, fetch: net(200) });
check('a learner who said no is asked for nothing', did === false && asked.length === 2);
did = await count({ ...dan, today: '2026-12-12', fetch: net('down') });
check('with no network it neither throws nor keeps the day', did === false && asked.length === 3 && fs.readFileSync(stamp, 'utf8').trim() === '2026-12-11');
did = await count({ ...dan, today: '2026-12-12', fetch: net(404) });
check('nor for a release without the file', did === false && fs.readFileSync(stamp, 'utf8').trim() === '2026-12-11');
did = await count({ ...dan, today: '2026-12-12', fetch: net(200) });
check('so the day\'s next answer counts it', did === true && fs.readFileSync(stamp, 'utf8').trim() === '2026-12-12');
did = await count({ ...dan, stamp: path.join(box, 'none', 'used'), today: '2026-12-12', fetch: net(200) });
check('a day that cannot be kept does not throw', did === false);
const slow = async (url, { signal }) => new Promise((ok, no) => signal.addEventListener('abort', () => no(new Error('gave up'))));
const awake = setInterval(() => {}, 50); // the wait's own timer does not keep a program running
const t0 = Date.now(); did = await count({ ...dan, today: '2026-12-13', fetch: slow, wait: 150 });
clearInterval(awake);
check('a request nobody answers is given up', did === false && Date.now() - t0 < 2000, Date.now() - t0);

// ---- the server and the page
const server = fs.readFileSync(path.join(root, 'chat/server.mjs'), 'utf8'), html = fs.readFileSync(path.join(root, 'chat/index.html'), 'utf8');
check('a choice in Settings is the only thing that changes it', choices({ count: false }).count === false && choices({ count: true }).count === true && !('count' in choices({ count: 'no' })) && !('count' in choices({})));
check('the server counts a day when an answer has been saved, only as an installed app', /cover\(S\.id\);[^\n]*\n\s*used\(\);/.test(server) && server.includes('countUse({ installed: INSTALLED, version: VERSION'));
check('keeps a no, and says so to the page', server.includes("...(counting ? {} : { count: false })") && server.includes('count: counting') && server.includes("url.pathname === '/api/count'"));
check('it is counted until the learner says no, and not before they were told', server.includes("let counting = saved.count !== false, told = saved.countTold === true;") && server.includes('on: counting && told')
  && choices({ told: true }).told === true && !('told' in choices({ told: 'yes' })) && server.includes("...(told ? { countTold: true } : {})"));
check('the page says so once, with the way to Settings, and tells the server it has', html.includes("if (!a.installed || a.count === false || a.countTold) return;")
  && html.includes("toast('Dan counts the days it is used. Nothing says who you are.', 'Settings', () => $('#settings').click(), 15000);") && html.includes("post('/api/count', { told: true });")
  && html.includes("if (document.querySelector('dialog[open]')) return;")
  && /info = await get\('\/api\/info'\);\n\s*countNote\(\);/.test(html));
check('Settings has the switch, shown only in an installed Dan, with what is sent in words', html.includes('id="countOn"') && html.includes("post('/api/count', { on: e.target.checked })")
  && html.includes("$('#countRow').hidden = !a.installed") && /fetches one small file from GitHub\..*nothing about you or your lessons/s.test(html));
check('nothing of the learner goes into the request', !/addressOf\([^)]*(S\.|chat|session|id\b)/.test(server) && !/fetch\([^)]*\{[^}]*(body|headers)/.test(fs.readFileSync(path.join(root, 'chat/count.mjs'), 'utf8')));

fs.rmSync(box, { recursive: true, force: true });
console.log(failed ? `\n${failed} FAILED` : '\ncount: all ok');
process.exit(failed ? 1 : 0);
