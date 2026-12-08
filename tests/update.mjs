// "Check for updates" and the set-up (chat/update.mjs, the sign-in question in chat/claude.mjs): which version is
// newer, the list of releases as it is read, what Settings is told in each case, over a stand-in for the network
// and for Claude Code. And that the page and the server have both.
//   node tests/update.mjs        (make test runs it; nothing is asked of the network)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { claudeStandIn } from './stand-in.mjs';
import { execFileSync } from 'node:child_process';
import { numbers, newer, manifest, check, PAGE, COMMAND, FEED, COMMANDS, FEEDS } from '../chat/update.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check_ = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- versions
check_('a version is three numbers', JSON.stringify(numbers('1.12.3')) === '[1,12,3]' && numbers('1.2') === null && numbers('dev') === null && numbers('1.2.3-beta') === null && numbers(undefined) === null);
check_('newer goes by the numbers, not the letters', newer('1.10.0', '1.9.9') && newer('2.0.0', '1.99.99') && newer('1.0.1', '1.0.0') && !newer('1.9.0', '1.10.0'));
check_('the same version is not newer, and nothing is newer than what is no version', !newer('1.0.0', '1.0.0') && !newer('1.0.0', 'dev') && !newer('zzz', '1.0.0'));

// ---- the list of releases: only known keys with values of their shape
const sha = 'a'.repeat(64);
const text = `version=1.2.0\ndate=2026-12-10\nmin_macos=13.5\narch=arm64\nfile=Dan-1.2.0-macos-arm64.tar.gz\nsha256=${sha}\nsize=81234567\nnotes=Faster covers; a fix for the microphone.\n`;
const m = manifest(text);
check_('a release is read whole', m.version === '1.2.0' && m.date === '2026-12-10' && m.file === 'Dan-1.2.0-macos-arm64.tar.gz' && m.sha256 === sha && m.size === '81234567' && m.notes.startsWith('Faster covers'), m);
const bad = manifest('version=1.2\nfile=../../etc/passwd\nsha256=xyz\nnotes=ok\nrm -rf=1\nversion=9.9.9\n<html>not found</html>\n');
check_('a value of the wrong shape is left out, and so is a key nobody knows', !bad.version?.startsWith('1.2') && !bad.file && !bad.sha256 && bad.notes === 'ok' && Object.keys(bad).every((k) => ['version', 'notes'].includes(k)), bad);
check_('a key said twice keeps its first value', manifest('version=1.0.0\nversion=2.0.0\n').version === '1.0.0');
check_('a page that is not the list reads as nothing', Object.keys(manifest('<!DOCTYPE html><html><body>Not Found</body></html>')).length === 0);

// ---- what Settings is told
const net = (body, { ok = true, status = 200 } = {}) => { const asked = []; const f = async (url, opt) => { asked.push({ url, opt }); return { ok, status, text: async () => body }; }; f.asked = asked; return f; };
const dev = net(text);
const r0 = await check({ version: '', installed: false, fetch: dev });
check_('a checkout of the repository is "dev", and nothing is asked of the network', r0.state === 'dev' && r0.version === 'dev' && dev.asked.length === 0, r0);
const f1 = net(text);
const r1 = await check({ version: '1.1.0', installed: true, fetch: f1 });
check_('an older install is told the newer version, its date and what changed', r1.state === 'newer' && r1.latest === '1.2.0' && r1.date === '2026-12-10' && r1.notes.startsWith('Faster') && r1.version === '1.1.0', r1);
const mine = process.platform === 'win32' ? 'windows' : 'mac';
check_('and where the line to paste is', r1.page === PAGE && r1.command === COMMAND);
check_("each system has its own line to paste, and this one's is given",
  /^curl -fsSL https:\/\/\S+\/install\.sh \| bash$/.test(COMMANDS.mac) && /^irm https:\/\/\S+\/install\.ps1 \| iex$/.test(COMMANDS.windows) && COMMAND === COMMANDS[mine], COMMAND);
check_('the list is asked of the release on GitHub, not from a cache', f1.asked[0].url === FEED && f1.asked[0].opt.cache === 'no-store' && f1.asked[0].opt.signal);
check_("each system has its own list of the newest release, and this one's is asked",
  /releases\/latest\/download\/latest\.txt$/.test(FEEDS.mac) && /releases\/latest\/download\/latest-windows\.txt$/.test(FEEDS.windows) && FEED === FEEDS[mine], FEED);
const windowsList = manifest(`version=1.2.0\ndate=2026-12-10\nmin_windows=10.0.17763\narch=x64\nfile=Dan-1.2.0-windows-x64.zip\nsha256=${sha}\nsize=41234567\nnotes=The first for Windows.\n`);
check_("Windows' list is read whole too", windowsList.version === '1.2.0' && windowsList.min_windows === '10.0.17763' && windowsList.arch === 'x64' && windowsList.file === 'Dan-1.2.0-windows-x64.zip', windowsList);
// the installers and the app agree on where each list and each line is
const ps1 = fs.readFileSync(path.join(root, 'install.ps1'), 'utf8'), sh = fs.readFileSync(path.join(root, 'install.sh'), 'utf8');
check_('the installers read the lists the app asks, and say the lines the app shows',
  ps1.includes('/latest/download/latest-windows.txt') && ps1.includes(COMMANDS.windows) && sh.includes('/latest/download/latest.txt') && sh.includes(COMMANDS.mac)
  && FEEDS.windows.startsWith(/\$github = '(https:[^']+)'/.exec(ps1)?.[1] ?? 'none') && FEEDS.mac.startsWith(/^GITHUB="(https:[^"]+)"/m.exec(sh)?.[1] ?? 'none'));
const r2 = await check({ version: '1.2.0', installed: true, fetch: net(text) });
check_('the newest install is told so', r2.state === 'current' && r2.latest === '1.2.0', r2);
const r3 = await check({ version: '1.3.0', installed: true, fetch: net(text) });
check_('an install ahead of the list is not sent back', r3.state === 'current', r3);
const r4 = await check({ version: '1.0.0', installed: true, fetch: net('', { ok: false, status: 404 }) });
check_('no list: it says it could not check, with why', r4.state === 'unknown' && /404/.test(r4.why) && r4.command === COMMAND, r4);
const r5 = await check({ version: '1.0.0', installed: true, fetch: async () => { throw new TypeError('fetch failed'); } });
check_('no network: it says so', r5.state === 'unknown' && r5.why === 'no connection', r5);
const r6 = await check({ version: '1.0.0', installed: true, fetch: net('<html>hello</html>') });
check_('a page that is not the list: it says it could not read it', r6.state === 'unknown' && /could not be read/.test(r6.why), r6);
const r7 = await check({ version: '1.0.0', installed: true, fetch: async () => { const e = new Error('late'); e.name = 'TimeoutError'; throw e; } });
check_('no answer in time: it says so', r7.state === 'unknown' && r7.why === 'no answer in time', r7);

// ---- is Claude Code signed in? asked of Claude Code itself (the stand-in here), and only its yes or no is read
const bin = fs.mkdtempSync(path.join(os.tmpdir(), 'tutor-update-'));
const standIn = claudeStandIn(bin);
const ask = (env) => execFileSync(process.execPath, ['--input-type=module', '-e',
  `import { signedIn } from ${JSON.stringify(pathToFileURL(path.join(root, 'chat/claude.mjs')).href)}; console.log(JSON.stringify(await signedIn()));`],
  { env: { ...process.env, ...standIn, TUTOR_CLAUDE_HOME: path.join(bin, 'home'), ...env }, encoding: 'utf8' }).trim();
check_('signed in: yes', ask({}) === 'true', ask({}));
check_('signed out: no (Claude Code exits with an error and still says so)', ask({ FAKE_SIGNED_OUT: '1' }) === 'false', ask({ FAKE_SIGNED_OUT: '1' }));
check_('a Claude Code from before `auth`: it is not asked, and it cannot be told', ask({ FAKE_OLD: '1', FAKE_SIGNED_OUT: '1' }) === 'null');
check_('no Claude Code: it cannot be told', ask({ PATH: [path.dirname(process.execPath), '/usr/bin', '/bin'].join(path.delimiter), TUTOR_CLAUDE: '' }) === 'null');
fs.rmSync(bin, { recursive: true, force: true });

// ---- the wiring
const page = fs.readFileSync(path.join(root, 'chat/index.html'), 'utf8'), server = fs.readFileSync(path.join(root, 'chat/server.mjs'), 'utf8');
check_('the server answers both, and says which Dan this is', /url\.pathname === '\/api\/update'/.test(server) && /url\.pathname === '\/api\/setup'/.test(server) && /about: about\(\)/.test(server));
check_('the server sends only whether Claude Code is signed in', !/email|subscriptionType|orgName/.test(server.slice(server.indexOf('const signed = '), server.indexOf('const about = '))));
check_('nothing checks for an update by itself: the page asks only from its button', (page.match(/\/api\/update/g) || []).length === 1 && /\$\('#updCheck'\)\.onclick = async \(\) => \{[^}]*get\('\/api\/update'\)/.test(page)
  && !/setInterval[^\n]*update\.check|setTimeout[^\n]*update\.check/.test(server) && (server.match(/update\.check\(/g) || []).length === 1);
check_('Settings shows the version and the button, and the line to paste when there is a newer one', /id="aboutVersion"/.test(page) && /id="updCheck"/.test(page) && /id="updCmd"/.test(page) && /data-copy="updCmd"/.test(page));
check_('the set-up has the two lines to paste, a step for the voice, and opens by itself', /id="cmdInstall"/.test(page) && /id="cmdSign"/.test(page) && /id="stepVoice"/.test(page)
  && /function offerSetup\(\)[\s\S]{0,300}if \(!canAnswer\(s\)\) openSetup\(\)/.test(page) && /flagSetup\(\); offerSetup\(\);/.test(page));
check_('the page links to where a voice key is made', /https:\/\/platform\.inworld\.ai\/api-keys/.test(page));
check_('an installed app without ffmpeg shows no Save video button', /\$\('#video'\)\.hidden = !!info\.about\?\.installed && !!info\.setup && !info\.setup\.ffmpeg/.test(page));
check_('a link out of the page opens beside it, never in its place', [...page.matchAll(/<a [^>]*href="https?:[^>]*>/g)].every((a) => /target="_blank"/.test(a[0])));

// ---- the page in Windows' words: one page, the Mac's sentences said for Windows as it is served
const { PAGE_WORDS, pageFor } = await import('../chat/system.mjs');
const { signInLine } = await import('../chat/claude.mjs');
const gone = PAGE_WORDS.filter(([mac]) => !page.includes(mac)).map(([mac]) => mac);
check_('every sentence said differently on Windows stands in the page as the Mac says it', gone.length === 0, gone);
check_("on the Mac the page is served as it is written", pageFor(page, false) === page);
// what a learner reads: the page without its script's comments
const read = (html) => html.replace(/\/\*[\s\S]*?\*\//g, '').split('\n').map((l) => l.replace(/(^|\s)\/\/ .*$/, '')).join('\n');
const macs = (html) => read(html).split('\n').filter((l) => /\bTerminal\b|\bFinder\b|⌘|\b[Tt]his Mac\b|\bthe Mac\b|\bMovies\b|\bbrew\b/.test(l)).map((l) => l.trim());
const left = macs(pageFor(page, true));
check_("on Windows nothing a learner reads names the Mac's things (but the Mac developer's own app, which is not there)", macs(page).length >= 10 && left.length === 1 && /tutor app install/.test(left[0]), left.map((l) => l.slice(0, 100)));
check_('and it says PowerShell, this PC and the Windows key', ['Two lines in PowerShell, once.', 'press the Windows key', 'Claude Code is on this PC.', 'As Windows is'].every((t) => pageFor(page, true).includes(t)));
check_("the sign-in line names Claude Code by where it is, in the Mac's way", signInLine('/Users/dana/.local/bin/claude', false, '/Users/dana') === '~/.local/bin/claude auth login' && signInLine('', false, '/Users/dana') === '~/.local/bin/claude auth login');
check_("and in PowerShell's: quoted after &, also in a folder with a space or a quote in its name", signInLine('C:\\Users\\Dana Lev\\.local\\bin\\claude.exe', true) === "& 'C:\\Users\\Dana Lev\\.local\\bin\\claude.exe' auth login"
  && signInLine("C:\\Users\\O'Neil\\claude.exe", true) === "& 'C:\\Users\\O''Neil\\claude.exe' auth login" && signInLine('', true) === '& "$HOME\\.local\\bin\\claude.exe" auth login', signInLine('', true));

// ---- a program the server starts opens no console window on Windows: each is started through chat/system.mjs
const reaches = fs.readdirSync(path.join(root, 'chat')).filter((f) => f.endsWith('.mjs') && f !== 'system.mjs')
  .filter((f) => /node:child_process|require\(['"]child_process/.test(fs.readFileSync(path.join(root, 'chat', f), 'utf8')));
check_('no module of the server but chat/system.mjs starts a program by itself', reaches.length === 0, reaches);
const system = await import('../chat/system.mjs');
const said = system.spawnSync(process.execPath, ['-e', 'process.stdout.write(JSON.stringify(process.argv.length))'], { encoding: 'utf8' });
check_('a program started through it runs as it would, its options kept', said.status === 0 && said.stdout === '1', said.stderr);
const src = fs.readFileSync(path.join(root, 'chat', 'system.mjs'), 'utf8');
check_('and each of its four ways of starting one says windowsHide', ['spawn', 'spawnSync', 'execFile', 'execFileSync']
  .every((n) => new RegExp(`export const ${n} = \\(program, args, options(, done)?\\) => child\\.${n}\\(program, args, unseen\\(options\\)`).test(src)) && /const unseen = \(options\) => \(\{ windowsHide: true, \.\.\.options \}\);/.test(src));
check_("the stage beside a browser is the one program started to be seen", /stage = spawnSeen\(TUTOR/.test(server));

console.log(failed ? `\n${failed} FAILED` : '\nupdate: all ok');
process.exit(failed ? 1 : 0);
