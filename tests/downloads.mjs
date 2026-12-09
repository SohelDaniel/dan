// How often Dan was downloaded (tools/release/downloads.mjs): GitHub's list of releases read as counts, what a
// day's reading adds to the history, what is left when this Mac's own checks are taken away, the report, and
// the files, over a stand-in for GitHub in a scratch folder. And that `tutor release` has the commands.
//   node tests/downloads.mjs        (make test runs it; nothing is asked of the network)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';
import { counted, standing, added, lately, others, ownRow, mineRow, cleared, tooMany, strayRow, trafficWith, report, snapshot, kept, table, series, use, SYSTEMS } from '../tools/release/downloads.mjs';
import { page, chart } from '../tools/release/downloads-page.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

// ---- GitHub's releases as counts
const file = (name, n) => ({ name, download_count: n });
const release = (tag, mac, windows, more = {}) => ({ tag_name: tag, ...more, assets: [
  ...(mac ? [file(`Dan-${tag.slice(1)}-macos-arm64.tar.gz`, mac[0]), file('install.sh', mac[1]), file('latest.txt', mac[2])] : []),
  ...(windows ? [file(`Dan-${tag.slice(1)}-windows-x64.zip`, windows[0]), file('install.ps1', windows[1]), file('latest-windows.txt', windows[2])] : []) ] });
const github = [release('v1.1.0', [3, 2, 4], [2, 3, 2]), release('v1.0.2', [6, 6, 6], null), release('v9.9.9', [50, 50, 50], null, { draft: true }),
  { tag_name: 'nightly', assets: [file('Dan-nightly.tar.gz', 7)] }];
const now = counted(github);
const before = { first: null, updates: null, used: null }; // a release from before the installers said which it was, and before Dan counted its days of use
check('each release has a row for each system that has a file there', same(now, [
  { tag: 'v1.1.0', system: 'mac', app: 3, line: 2, list: 4, ...before }, { tag: 'v1.1.0', system: 'windows', app: 2, line: 3, list: 2, ...before },
  { tag: 'v1.0.2', system: 'mac', app: 6, line: 6, list: 6, ...before }]), now);
check('a draft and a tag that is no version are not counted', !now.some((r) => r.tag === 'v9.9.9' || r.tag === 'nightly'), now);
const carried = counted([{ tag_name: 'v1.2.0', assets: [file('Dan-1.2.0-macos-arm64.tar.gz', 1), file('install.sh', 1), file('latest.txt', 1), file('install.ps1', 4), file('latest-windows.txt', 5)] }]);
check("a release for the Mac alone still counts Windows' installer and list, which it carries", same(carried[1], { tag: 'v1.2.0', system: 'windows', app: 0, line: 4, list: 5, ...before }), carried);
check('nothing from GitHub reads as nothing', same(counted(undefined), []) && same(counted([{ tag_name: 'v1.0.0' }]), []));

// ---- first installs and updates apart: the file an installer asks for after each
const told = (tag, mac, windows, firsts) => { const r = release(tag, mac, windows); r.assets.push(file('first-install-macos.txt', firsts[0]), file('update-macos.txt', firsts[1]), file('first-install-windows.txt', firsts[2]), file('update-windows.txt', firsts[3])); return r; };
const apart = counted([told('v1.2.1', [7, 9, 12], [4, 5, 6], [2, 3, 1, 0]), ...github]);
check('a release whose installers say which it was has both counts for each system', same(apart[0], { tag: 'v1.2.1', system: 'mac', app: 7, line: 9, list: 12, first: 2, updates: 3, used: null })
  && same(apart[1], { tag: 'v1.2.1', system: 'windows', app: 4, line: 5, list: 6, first: 1, updates: 0, used: null }), apart.slice(0, 2));
check('a release from before has neither, which is not the same as none', apart[2].first === null && apart[2].updates === null && apart[1].updates === 0, apart[2]);
check('the four files alone make no row: a release for the Mac that carries them has none for Windows', counted([{ tag_name: 'v1.3.0', assets: [file('Dan-1.3.0-macos-arm64.tar.gz', 1), file('install.sh', 1), file('latest.txt', 1),
  file('first-install-macos.txt', 1), file('update-macos.txt', 0), file('first-install-windows.txt', 0), file('update-windows.txt', 0)] }]).map((r) => r.system).join() === 'mac');
const cols = ['day', 'tag', 'system', 'app', 'line', 'list', 'first', 'updates'];
const filed = (rows) => table(rows.map((r) => cols.map((c) => r[c] ?? '').join('\t')).join('\n'), cols); // as the file gives them back: all text, nothing for null
const apartDay = added([], apart, '2026-12-10'), apartKept = filed(apartDay);
check('written down and read back, an update that came is a change and the same numbers are none', same(added(apartKept, apart, '2026-12-11'), [])
  && same(added(apartKept, apart.map((r) => (r.tag === 'v1.2.1' && r.system === 'mac' ? { ...r, updates: 4 } : r)), '2026-12-11').map((r) => [r.tag, r.system, r.updates]), [['v1.2.1', 'mac', 4]]));
check('rows kept before there were such counts are no change for a release that has none', same(added(table(now.map((r) => ['2026-12-07', r.tag, r.system, r.app, r.line, r.list].join('\t')).join('\n'), cols), now, '2026-12-08'), []));
check('what stands keeps them as numbers, and as nothing where there were none', standing(apartKept)[0].first === 2 && standing(apartKept)[0].updates === 3 && standing(apartKept).at(-1).first === null, standing(apartKept));
const apartText = report({ history: apartKept, mine: [], taken: null, daily: 'on', today: '2026-12-10' }).join('\n');
check('the report says first installs and updates for each system, from the release that began it', /since v1\.2\.1 the installer says which it was: the Mac 2 first installs and 3 updates; Windows 1 first install and 0 updates/.test(apartText), apartText);
check('and beside each such release, with older ones as they were', /v1\.2\.1 +the Mac 7 \(2 new, 3 updates\), the line 9; Windows 4 \(1 new, 0 updates\), the line 5/.test(apartText) && /v1\.1\.0 +the Mac 3, the line 2; Windows 2, the line 3/.test(apartText), apartText);

// ---- a day's reading against the history
const day1 = added([], now, '2026-12-07');
check('a first reading writes every row down, with its day', day1.length === 3 && day1.every((r) => r.day === '2026-12-07'), day1);
check('the same numbers again add nothing', same(added(day1, now, '2026-12-08'), []));
const grown = now.map((r) => (r.tag === 'v1.1.0' && r.system === 'mac' ? { ...r, app: 5, line: 3 } : r));
const day2 = added(day1, grown, '2026-12-08');
check('only what changed is written down', day2.length === 1 && day2[0].app === 5 && day2[0].system === 'mac' && day2[0].tag === 'v1.1.0', day2);
const asKept = table(day1.concat(day2).map((r) => [r.day, r.tag, r.system, r.app, r.line, r.list].join('\t')).join('\n'), ['day', 'tag', 'system', 'app', 'line', 'list']);
check('read back from its file (all text), the history still knows what changed', same(added(asKept, grown, '2026-12-09'), []) && added(asKept, now, '2026-12-09').length === 1);
const half = [{ day: '2026-12-06', tag: 'v1.0.2', system: 'mac', app: '6', line: '6', list: '-' }];
check('a number nobody wrote down is not taken for a count', added(half, now, '2026-12-08').some((r) => r.tag === 'v1.0.2') && standing(half)[0].list === null, standing(half));
const stand = standing(asKept);
check('what stands is the newest row of each, newest release first', stand.length === 3 && stand[0].tag === 'v1.1.0' && stand.find((r) => r.system === 'mac' && r.tag === 'v1.1.0').app === 5 && stand[2].tag === 'v1.0.2', stand);
check('1.10.0 is newer than 1.9.0', standing([{ day: 'd', tag: 'v1.9.0', system: 'mac', app: '1', line: '1', list: '1' }, { day: 'd', tag: 'v1.10.0', system: 'mac', app: '1', line: '1', list: '1' }])[0].tag === 'v1.10.0');

// ---- when it grew
const days = lately(asKept);
check('the days the app was fetched, newest first, a release counted from nothing on its first day',
  same(days[0], { day: '2026-12-08', more: [{ tag: 'v1.1.0', system: 'mac', n: 2 }] }) && days[1].day === '2026-12-07' && days[1].more.length === 3 && days[1].more.find((m) => m.tag === 'v1.0.2').n === 6, days);
check('a day on which only the installer was fetched is no day of downloads', lately(asKept.concat([{ day: '2026-12-09', tag: 'v1.1.0', system: 'mac', app: '5', line: '9', list: '9' }]))[0].day === '2026-12-08');
check('only the newest few days are told', lately(asKept, 1).length === 1);

// ---- by others: what is left without this Mac's own
const sit = (tag, system, n, who = 'check') => ({ when: '2026-12-07 20:00', tag, system, n: String(n), who, note: '' });
const mac = stand.filter((r) => r.system === 'mac'); // v1.1.0: 5, v1.0.2: 6
check('with nothing of this Mac written down, every download is somebody else\'s', same(others(mac, []), [11, 11]));
check('one fetch of this Mac is one download less', same(others(mac, [sit('v1.1.0', 'mac', 1)]), [10, 10]));
check('a sitting of three fetches was counted once at least and three times at most', same(others(mac, [sit('v1.1.0', 'mac', 3)]), [8, 10]));
check('two sittings are two at least', same(others(mac, [sit('v1.1.0', 'mac', 3), sit('v1.1.0', 'mac', 1, 'own')]), [7, 9]));
check('more written down than GitHub counted is nobody else, never less than nobody', same(others(mac, [sit('v1.1.0', 'mac', 9), sit('v1.0.2', 'mac', 1)]), [5, 9]));
check("another system's sittings, or another release's, take nothing away", same(others(mac, [sit('v1.1.0', 'windows', 2), sit('v0.9.0', 'mac', 2)]), [11, 11]));

// ---- this Mac's own Dan, and a check written down
check('a Dan installed here is written down once for its version', ownRow([], '1.1.0', 'now')?.who === 'own' && ownRow([sit('v1.1.0', 'mac', 1, 'own')], '1.1.0', 'now') === null && ownRow([sit('v1.1.0', 'mac', 2)], '1.1.0', 'now') !== null);
check('what is no version is no Dan (a build from the repository says "dev")', ownRow([], 'dev', 'now') === null && ownRow([], '', 'now') === null);
const m = mineRow({ version: '1.1.0', system: 'windows', n: '2', note: 'the real line, twice', when: '2026-12-08 02:10', history: asKept });
check('a check is written down as a sitting', m.tag === 'v1.1.0' && m.n === 2 && m.who === 'check' && m.when === '2026-12-08 02:10' && mineRow({ version: 'v1.1.0', system: 'mac', n: 1, history: asKept }).tag === 'v1.1.0', m);
check('and refused in words: no version, no such system, no number, a release nobody counted',
  /not a version/.test(mineRow({ version: '1.1', system: 'mac', n: 1, history: [] }).error) && /mac or windows/.test(mineRow({ version: '1.1.0', system: 'linux', n: 1, history: [] }).error)
  && /1 to 99/.test(mineRow({ version: '1.1.0', system: 'mac', n: '0', history: [] }).error) && /1 to 99/.test(mineRow({ version: '1.1.0', system: 'mac', n: 'two', history: [] }).error)
  && /no release v1.0.2 .* Windows/.test(mineRow({ version: '1.0.2', system: 'windows', n: 1, history: asKept }).error));

// ---- a counting file fetched by itself is no install: written down, it is left out
// (v1.2.1 as kept above: the Mac's app 7 with 2 first installs and 3 updates, Windows' app 4 with 1 and 0)
const lone = [{ when: '2026-12-10 06:05', tag: 'v1.2.1', system: 'mac', which: 'first', n: '1', note: 'no app fetched beside it' }];
const stood = standing(apartKept), less = cleared(stood, lone);
check('a lone fetch written down is taken from the count it was in, and from no other', less[0].first === 1 && less[0].updates === 3 && less[0].lone === 1
  && less[1].first === 1 && less[1].lone === 0 && less.at(-1).first === null && less.at(-1).lone === 0 && less[0].app === 7, less.slice(0, 2));
check('with nothing written down, what stands is what GitHub said', same(cleared(stood).map((r) => [r.first, r.updates, r.lone]), stood.map((r) => [r.first, r.updates, 0])));
check('more written down than was counted is none, never less than none', cleared(stood, [{ ...lone[0], n: '9' }])[0].first === 0 && cleared(stood, [{ ...lone[0], n: '9' }])[0].lone === 2);
const stray = strayRow({ version: '1.2.1', system: 'mac', which: 'update', n: '2', note: 'a crawler', when: '2026-12-10 07:00', history: apartKept, strays: lone });
check('a lone fetch is written down by release, system and the count it is in', stray.tag === 'v1.2.1' && stray.which === 'updates' && stray.n === 2 && stray.note === 'a crawler' && stray.when === '2026-12-10 07:00'
  && strayRow({ version: 'v1.2.1', system: 'windows', which: 'first', n: 1, history: apartKept }).which === 'first', stray);
check('and refused in words: no version, no system, no such count, no number, a release that counts neither, more than is left',
  /not a version/.test(strayRow({ version: 'x', system: 'mac', which: 'first', n: 1, history: apartKept }).error)
  && /mac or windows/.test(strayRow({ version: '1.2.1', system: 'linux', which: 'first', n: 1, history: apartKept }).error)
  && /first, update or used/.test(strayRow({ version: '1.2.1', system: 'mac', which: 'app', n: 1, history: apartKept }).error)
  && /1 to 99/.test(strayRow({ version: '1.2.1', system: 'mac', which: 'first', n: 0, history: apartKept }).error)
  && /no first installs or updates have been counted for v1\.1\.0 on the Mac/.test(strayRow({ version: '1.1.0', system: 'mac', which: 'first', n: 1, history: apartKept }).error)
  && /has 1 first install on the Mac left to take from, not 2/.test(strayRow({ version: '1.2.1', system: 'mac', which: 'first', n: 2, history: apartKept, strays: lone }).error)
  && /has 0 updates on Windows left/.test(strayRow({ version: '1.2.1', system: 'windows', which: 'update', n: 1, history: apartKept }).error));
const loneText = report({ history: apartKept, mine: [], strays: lone, taken: null, daily: 'on', today: '2026-12-10' }).join('\n');
check('the report counts without it, beside the release too, and says how many were left out', /the Mac 1 first install and 3 updates; Windows 1 first install and 0 updates/.test(loneText)
  && /v1\.2\.1 +the Mac 7 \(1 new, 3 updates\)/.test(loneText) && /in neither; 1 lone fetch of a counting file, no install, is left out\)/.test(loneText) && !/lone fetch/.test(apartText), loneText);
// more first installs and updates than the app was fetched for cannot all be installs
const r13 = (app, first, updates) => ({ tag: 'v1.3.0', system: 'mac', app, line: 0, list: 0, first, updates });
check('as many of them as the app was fetched for, this Mac\'s checks aside, are not too many', tooMany(r13(3, 1, 2), []) === 0 && tooMany(r13(2, 1, 0), [sit('v1.3.0', 'mac', 2)]) === 0
  && tooMany(r13(2, 1, 1), [sit('v1.3.0', 'mac', 1, 'own')]) === 0 && tooMany(r13(1, null, null), []) === 0);
check('more of them than that are lone fetches: a check asks for neither file, and its sitting was counted once at least', tooMany(r13(2, 2, 1), []) === 1
  && tooMany(r13(2, 1, 0), [sit('v1.3.0', 'mac', 1), sit('v1.3.0', 'mac', 1)]) === 1 && tooMany(r13(2, 1, 0), [sit('v1.3.0', 'windows', 1), sit('v1.2.0', 'mac', 1), sit('v1.3.0', 'mac', 1)]) === 0);
const overKept = filed(added([], counted([told('v1.3.0', [2, 2, 2], [1, 1, 1], [2, 1, 0, 0])]), '2026-12-12'));
const overText = report({ history: overKept, mine: [], taken: null, daily: 'on', today: '2026-12-12' }).join('\n');
check('the report says so, with the line that writes it down', /v1\.3\.0 on the Mac: 1 more of these than its app was fetched for, so one is no install \(tutor release stray 1\.3\.0 mac first\|update 1 "what"\)/.test(overText)
  && !/more of these/.test(apartText), overText);
check('and no longer once it is written down', !/more of these/.test(report({ history: overKept, mine: [], strays: [{ ...lone[0], tag: 'v1.3.0' }], taken: null, daily: 'on', today: '2026-12-12' }).join('\n')));

// ---- the repository page's days
const views = { count: 14, uniques: 9, views: [{ timestamp: '2026-12-05T00:00:00Z', count: 1, uniques: 1 }, { timestamp: '2026-12-06T00:00:00Z', count: 11, uniques: 6 }] };
const clones = { count: 5, uniques: 2, clones: [{ timestamp: '2026-12-06T00:00:00Z', count: 5, uniques: 2 }] };
const t = trafficWith([{ day: '2026-11-20', views: '3', visitors: '2', clones: '0', cloners: '0' }, { day: '2026-12-06', views: '4', visitors: '3', clones: '0', cloners: '0' }], views, clones);
check('a day GitHub has forgotten is kept, and a day it corrects takes the new numbers', t.length === 3 && t[0].day === '2026-11-20' && t[0].views === '3' && same(t[2], { day: '2026-12-06', views: 11, visitors: 6, clones: 5, cloners: 2 }), t);

// ---- the report
const text = report({ history: asKept, mine: [sit('v1.1.0', 'mac', 3), sit('v1.1.0', 'windows', 1)], taken: { day: '2026-12-08', page: { views: 14, visitors: 9 } }, daily: 'on', today: '2026-12-08' }).join('\n');
check('each system: all, by others, this Mac\'s own', /the Mac: +11 in all, 8 to 10 by others \(this Mac's own checks and updates: 1 to 3\)/.test(text) && /Windows: +2 in all, 1 by others \(this Mac's own checks and updates: 1\)/.test(text), text);
check('each release with its systems, the line beside the app', /v1\.1\.0 +the Mac 5, the line 3; Windows 2, the line 3/.test(text) && /v1\.0\.2 +the Mac 6, the line 6/.test(text), text);
check('when it grew, the page, and the daily count', /lately +2026-12-08: the Mac \+2 \(v1\.1\.0\)/.test(text) && /14 views by 9 visitors/.test(text) && /daily count is on, last taken 2026-12-08$/.test(text), text);
check('a day on which several releases grew gives each system its sum and the releases beside it', /2026-12-07: the Mac \+9 \(v1\.1\.0 \+3, v1\.0\.2 \+6\); Windows \+2 \(v1\.1\.0\)/.test(text), text);
const many = ['v1.0.0', 'v1.0.1', 'v1.0.2', 'v1.0.3', 'v1.1.0'].map((tag, i) => ({ day: '2026-12-07', tag, system: 'mac', app: String(i + 1), line: '1', list: '1' }));
const long = report({ history: many, mine: [], taken: null, daily: 'off', today: '2026-12-08' }).join('\n');
check('older releases are folded into one line', /v1\.1\.0/.test(long) && /v1\.0\.2/.test(long) && !/^  v1\.0\.1 /m.test(long) && /earlier +the Mac 3 over 2 releases/.test(long), long);
check('off and never taken are said, with the way to turn it on', /daily count is off \(tutor release daily on\), never taken/.test(long), long);
check('a daily count that is on and has not run for days says so', /has not run for days/.test(report({ history: many, mine: [], taken: { day: '2026-12-01', page: null }, daily: 'on', today: '2026-12-08' }).join('\n'))
  && !/has not run/.test(report({ history: many, mine: [], taken: { day: '2026-12-07', page: null }, daily: 'on', today: '2026-12-08' }).join('\n')));
check('nothing counted yet is said so', same(report({ history: [], mine: [], taken: null, daily: 'off', today: '2026-12-08' }), ['downloads: nothing has been counted yet']));

// ---- the files, over a stand-in for GitHub
const box = fs.mkdtempSync(path.join(os.tmpdir(), 'dan-downloads-test.'));
const dir = path.join(box, 'downloads'), stamp = path.join(box, 'cache', 'taken.json');
let answers = { releases: github, views, clones }, asked = [];
const api = (what) => { asked.push(what); if (/releases/.test(what)) return answers.releases; if (!answers.views) throw new Error('403'); return /views/.test(what) ? answers.views : answers.clones; };
const first = snapshot({ dir, repo: 'someone/dan', day: '2026-12-07', when: '2026-12-07 11:00', installed: '1.1.0', stamp, api });
check('a reading asks GitHub for the releases and the page, of the repository named', asked.length === 3 && asked.every((a) => a.startsWith('repos/someone/dan/')), asked);
check('and writes the counts, the page\'s days, this Mac\'s own Dan and when it was taken', first.added === 3 && kept(dir).history.length === 3 && kept(dir).traffic.length === 2
  && same(kept(dir).mine.map((r) => [r.tag, r.system, r.n, r.who]), [['v1.1.0', 'mac', '1', 'own']]) && JSON.parse(fs.readFileSync(stamp, 'utf8')).page.visitors === 9, kept(dir));
check('each file starts with a line that names its fields', ['counts.tsv', 'traffic.tsv', 'mine.tsv'].every((f) => fs.readFileSync(path.join(dir, f), 'utf8').startsWith('# ')));
const again = snapshot({ dir, repo: 'someone/dan', day: '2026-12-08', when: '2026-12-08 11:00', installed: '1.1.0', stamp, api });
check('read again with nothing new, nothing is added and the day it was taken moves on', again.added === 0 && kept(dir).history.length === 3 && kept(dir).mine.length === 1 && JSON.parse(fs.readFileSync(stamp, 'utf8')).day === '2026-12-08');
answers = { releases: [release('v1.1.0', [4, 2, 4], [2, 3, 2])], views: null };
const blind = snapshot({ dir, repo: 'someone/dan', day: '2026-12-09', when: '2026-12-09 11:00', installed: '2.0.0', stamp, api });
check('an account that may not see the page\'s traffic still has its counts taken, and the days kept stay', blind.added === 1 && blind.page === null && kept(dir).traffic.length === 2 && kept(dir).history.at(-1).app === '4', kept(dir));
check('a Dan of a version no release was counted for is not written down', kept(dir).mine.length === 1);
let threw = false;
try { snapshot({ dir, repo: 'someone/dan', day: '2026-12-10', when: 'w', stamp, api: () => { throw new Error('gh: not signed in'); } }); } catch { threw = true; }
check('when GitHub does not answer, nothing is written and the day it was last taken stands', threw && kept(dir).history.length === 4 && JSON.parse(fs.readFileSync(stamp, 'utf8')).day === '2026-12-09');

// ---- as a command, where GitHub is not asked: a check written down, and one refused
const cli = (...args) => { try { return { code: 0, out: execFileSync(process.execPath, [path.join(root, 'tools/release/downloads.mjs'), ...args, '--dir', dir], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'] }) }; } catch (e) { return { code: e.status, out: String(e.stderr) }; } };
const wrote = cli('mine', '1.1.0', 'windows', '2', 'the real line in a scratch profile');
check('`mine` writes a sitting down and says so', wrote.code === 0 && /2 fetches of v1\.1\.0 for Windows/.test(wrote.out) && same(kept(dir).mine.at(-1).note, 'the real line in a scratch profile') && kept(dir).mine.at(-1).who === 'check', wrote);
const refused = cli('mine', '1.1.0', 'linux', '2');
check('and refuses what it cannot count, with how it is written', refused.code === 1 && /mac or windows/.test(refused.out) && /tutor release mine VERSION/.test(refused.out) && kept(dir).mine.length === 2, refused);
const dir3 = path.join(box, 'apart');
fs.mkdirSync(dir3, { recursive: true });
fs.writeFileSync(path.join(dir3, 'counts.tsv'), '# ' + cols.join('\t') + '\n' + apartDay.map((r) => cols.map((c) => r[c] ?? '').join('\t')).join('\n') + '\n');
const cli3 = (...args) => { try { return { code: 0, out: execFileSync(process.execPath, [path.join(root, 'tools/release/downloads.mjs'), ...args, '--dir', dir3], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'] }) }; } catch (e) { return { code: e.status, out: String(e.stderr) }; } };
const strayed = cli3('stray', '1.2.1', 'mac', 'first', '1', 'opened from the release page');
check('`stray` writes a lone fetch down and says so, in a file that names its fields', strayed.code === 0 && /1 lone fetch among v1\.2\.1's first installs for the Mac/.test(strayed.out)
  && same(kept(dir3).strays.map((r) => [r.tag, r.system, r.which, r.n, r.note]), [['v1.2.1', 'mac', 'first', '1', 'opened from the release page']])
  && fs.readFileSync(path.join(dir3, 'strays.tsv'), 'utf8').startsWith('# when\ttag\tsystem\twhich\tn\tnote\n'), strayed);
const twice = cli3('stray', '1.2.1', 'mac', 'first', '2');
check('what is already written down counts against what is left, and a refusal says how it is written', twice.code === 1 && /has 1 first install on the Mac left/.test(twice.out) && /tutor release stray VERSION mac\|windows first\|update/.test(twice.out)
  && kept(dir3).strays.length === 1, twice);
check('the kept counts are read with it from then on', /the Mac 1 first install and 3 updates/.test(report({ ...kept(dir3), taken: null, daily: 'off', today: '2026-12-10' }).join('\n')));

// ---- the same numbers as a page
const past = [
  { day: '2026-12-06', tag: 'v1.0.0', system: 'mac', app: '4', line: '4', list: '5' },
  { day: '2026-12-07', tag: 'v1.0.0', system: 'mac', app: '6', line: '5', list: '6' },
  { day: '2026-12-07', tag: 'v1.1.0', system: 'mac', app: '3', line: '2', list: '4' },
  { day: '2026-12-07', tag: 'v1.1.0', system: 'windows', app: '2', line: '3', list: '2' },
  { day: '2026-12-09', tag: 'v1.1.0', system: 'windows', app: '5', line: '6', list: '4' }];
const byDay = series(past, '2026-12-10');
check('the days add each system up over its releases, and the last count runs on to today', same(byDay, [
  { day: '2026-12-06', mac: 4, windows: 0 }, { day: '2026-12-07', mac: 9, windows: 2 }, { day: '2026-12-09', mac: 9, windows: 5 }, { day: '2026-12-10', mac: 9, windows: 5 }]), byDay);
check('rows out of order and rows that are no count change nothing', same(series([past[4], ...past.slice(0, 4), { day: '2026-12-08', tag: 'nightly', system: 'mac', app: '9' }, { day: '2026-12-08', tag: 'v1.1.0', system: 'mac', app: '' }], '2026-12-10'), byDay));
const drawn = chart(byDay);
check('the chart has a line and a name with its number for each system, and each day has its place', (drawn.svg.match(/<path class="line /g) ?? []).length === 2
  && drawn.svg.includes('>Mac 9<') && drawn.svg.includes('>Windows 5<') && drawn.at.length === 4 && drawn.at[0].x < drawn.at[3].x && drawn.at[1].windows === 2, drawn.at);
check('a system nobody downloaded for has no line', same(chart(series(past.slice(0, 2), '2026-12-08')).systems, ['mac']));
const sittings = [{ when: '2026-12-07 10:00', tag: 'v1.1.0', system: 'mac', n: '2', who: 'check', note: '' }];
const shown = page({ history: past, mine: sittings, traffic: [{ day: '2026-12-08', views: '3', visitors: '2', clones: '40', cloners: '9' }], taken: { day: '2026-12-10', page: { views: 14, visitors: 9 } }, daily: 'on', today: '2026-12-10' });
check('the page says what status says: each system in all and by others, the page views, the daily count', /<span>Mac<\/span><b>9<\/b><span>7 to 8 by others/.test(shown) && /<span>Windows<\/span><b>5<\/b><span>5 by others/.test(shown)
  && shown.includes('<b>14</b><span>views by 9 visitors') && shown.includes('a reading each day by itself'), shown.slice(0, 400));
check('it has the chart, the same as a table, the days it grew and each release', shown.includes('<svg') && shown.includes('The same as a table') && shown.includes('<td>2026-12-09</td><td></td><td>+3</td><td>v1.1.0</td>')
  && shown.includes('<tr><td>v1.1.0</td><td>3</td><td>2</td><td>5</td><td>6</td></tr>') && shown.includes('<tr><td>v1.0.0</td><td>6</td><td>5</td><td></td><td></td></tr>'));
check('with no release that says which it was, the table has no columns for it', !shown.includes('<th>new</th>'));
const apartPage = page({ history: [...past, { day: '2026-12-10', tag: 'v1.2.1', system: 'mac', app: '7', line: '9', list: '9', first: '2', updates: '5' }], mine: sittings, taken: null, daily: 'off', today: '2026-12-10' });
check('a release whose installer says which it was has its first installs and updates beside the app, and older releases have none', apartPage.includes('<th>Mac: the app</th><th>new</th><th>updates</th><th>its install line</th>')
  && apartPage.includes('<tr><td>v1.2.1</td><td>7</td><td>2</td><td>5</td><td>9</td><td></td><td></td><td></td><td></td></tr>') && apartPage.includes('<tr><td>v1.0.0</td><td>6</td><td></td><td></td><td>5</td><td></td><td></td><td></td><td></td></tr>')
  && apartPage.includes('A release tried in a scratch folder is in neither'), apartPage.match(/<tr><td>v1\.2\.1.*?<\/tr>/)?.[0]);
const lonePage = page({ history: [...past, { day: '2026-12-10', tag: 'v1.2.1', system: 'mac', app: '7', line: '9', list: '9', first: '2', updates: '5' }], mine: sittings, strays: lone, taken: null, daily: 'off', today: '2026-12-10' });
check('a lone fetch written down is left out of the page too, which says so', lonePage.includes('<tr><td>v1.2.1</td><td>7</td><td>1</td><td>5</td><td>9</td>') && lonePage.includes('1 lone fetch of a counting file, which was no install, is left out.')
  && !apartPage.includes('lone fetch'), lonePage.match(/<tr><td>v1\.2\.1.*?<\/tr>/)?.[0]);
check('it is one file that asks the network for nothing', !/(src|href)=|https?:|@import|url\(/.test(shown + apartPage + lonePage));
check('with nothing counted it says so', page({ history: [], mine: [], taken: null, daily: 'off', today: '2026-12-10' }).includes('Nothing has been counted yet'));
const file2 = path.join(box, 'page', 'downloads.html');
const paged = cli('page', '--out', file2, '--repo', 'someone/dan', '--stamp', stamp, '--daily', 'off');
check('`page` writes the file and says where, also when GitHub does not answer', paged.code === 0 && paged.out.includes(file2) && fs.readFileSync(file2, 'utf8').includes('<svg'), paged);

fs.rmSync(box, { recursive: true, force: true });

// ---- `tutor release` has it
const tool = fs.readFileSync(path.join(root, 'tools/release.sh'), 'utf8');
check('the release tool has the commands: status prints it, page, snapshot, mine, daily', ['page) counted page --out', 'snapshot) counted snapshot', 'mine) shift; counted mine', 'stray) shift; counted stray', 'daily) shift; daily'].every((c) => tool.includes(`  ${c}`))
  && tool.includes('tools/release/downloads.mjs') && /\n  counted status\n\}/.test(tool));
check('what is kept lies in a folder the public repository ignores', /^\/docs\/downloads\/$/m.test(fs.readFileSync(path.join(root, '.gitignore'), 'utf8')) && tool.includes('docs/downloads'));
check('the daily job is written for the Mac it is turned on at: no home folder is named in the tool', !/\/Users\/[a-z]/i.test(tool) && !/\/Users\/[a-z]/i.test(fs.readFileSync(path.join(root, 'tools/release/downloads.mjs'), 'utf8')));
check('both systems are named', Object.keys(SYSTEMS).join() === 'mac,windows');
// The names of the four files are written in four places, and a count nobody asks for is a count of nothing.
const text4 = (f) => fs.readFileSync(path.join(root, f), 'utf8');
const names = Object.values(SYSTEMS).flatMap((s) => [s.first, s.updates]);
check('the release tool makes and publishes the very files the count reads', names.every((n) => tool.includes(n)) && /APART=\(([^)]*)\)/.exec(tool)?.[1].split(/\s+/).sort().join() === [...names].sort().join()
  && tool.includes('apart_files $OUT/out') && tool.includes('$OUT/out/${^APART}'), names);
check("and each installer asks for its system's two, by those names", text4('install.sh').includes('/$2-macos.txt') && /count "\$version" first-install; else count "\$version" update/.test(text4('install.sh'))
  && text4('install.ps1').includes('/$what-windows.txt') && /'first-install' \} else \{ 'update' \}/.test(text4('install.ps1'))
  && same(names, ['first-install-macos.txt', 'update-macos.txt', 'first-install-windows.txt', 'update-windows.txt']));
check('the history file is told of its new fields where it is made', text4('tools/release/downloads.mjs').includes("'list', 'first', 'updates', 'used']"));

// ---- days of use: the file an installed Dan asks for once on a day it teaches
const usedIn = (tag, mac, windows) => { const r = told(tag, [5, 5, 5], [3, 3, 3], [1, 1, 1, 1]); r.assets.push(file('used-macos.txt', mac), file('used-windows.txt', windows)); return r; };
const useOne = counted([usedIn('v1.4.0', 2, 0)]);
check('a release that counts days of use has the count for each system', useOne[0].used === 2 && useOne[1].used === 0, useOne);
let useHist = added([], counted([told('v1.3.0', [9, 9, 9], [4, 4, 4], [2, 2, 1, 1])]), '2026-12-09');
check('with no release that counts them there are no days of use to speak of', use(useHist, '2026-12-12') === null && !report({ history: useHist, mine: [], taken: null, daily: 'on', today: '2026-12-12' }).join('\n').includes('days of use'));
useHist = useHist.concat(added(useHist, counted([usedIn('v1.4.0', 0, 0)]), '2026-12-10'));
check('a release that has counted none yet says so as nothing', same(use(useHist, '2026-12-12'), { all: { mac: 0, windows: 0 }, days: [], week: 0, month: 0, lone: 0 }), use(useHist, '2026-12-12'));
useHist = useHist.concat(added(useHist, counted([usedIn('v1.4.0', 3, 1)]), '2026-12-11'));
useHist = useHist.concat(added(useHist, counted([usedIn('v1.4.0', 5, 1)]), '2026-12-12'));
useHist = useHist.concat(added(useHist, counted([usedIn('v1.4.1', 2, 2), usedIn('v1.4.0', 6, 1)]), '2026-12-13'));
const useNow = use(useHist, '2026-12-13');
check('what the count grew by at a day\'s reading is the installs in use that day, releases together', same(useNow.days, [{ day: '2026-12-11', mac: 3, windows: 1 }, { day: '2026-12-12', mac: 2, windows: 0 }, { day: '2026-12-13', mac: 3, windows: 2 }]), useNow.days);
check('and the sums: all, the last 7 days, the last 30', same(useNow.all, { mac: 8, windows: 3 }) && useNow.week === 11 && useNow.month === 11 && use(useHist, '2026-12-19').week === 5 && use(useHist, '2027-01-20').month === 0, useNow);
const useSaid = report({ history: useHist, mine: [], taken: null, daily: 'on', today: '2026-12-13' }).join('\n');
check('status says the days of use and the newest days', useSaid.includes('days of use') && useSaid.includes('the Mac 8, Windows 3; 11 in the last 7 days, 11 in the last 30') && useSaid.includes('2026-12-13: the Mac 3 installs in use, Windows 2 installs in use'), useSaid);
const usePage = page({ history: useHist, mine: [], taken: { day: '2026-12-13' }, daily: 'on', today: '2026-12-13', repo: 'someone/dan' });
check('the page has them as a number, a table and a sentence to quote', usePage.includes('<span>Days of use</span><b>11</b>') && usePage.includes('<h2>Days of use</h2>') && usePage.includes('<td>2026-12-12</td><td>2</td><td></td>')
  && usePage.includes('In use on 11 install-days in the last 30 days (11 in the last 7).'), usePage.slice(usePage.indexOf('Days of use'), usePage.indexOf('Days of use') + 200));
check('what is quoted is the careful end, with its source and its day, and never "users"', /Downloaded at least \d+ times by other people \(Mac \d+, Windows \d+\), over 3 releases since 2026-12-09\./.test(usePage)
  && usePage.includes('api.github.com/repos/someone/dan/releases') && usePage.includes('read 2026-12-13') && !/\busers\b(?!")/.test(usePage.replace('never "users"', '')), usePage.slice(usePage.indexOf('To quote'), usePage.indexOf('To quote') + 500));
check('a page with no release that counts use says nothing of it', !page({ history: added([], counted(github), '2026-12-08'), mine: [], taken: null, daily: 'off', today: '2026-12-08' }).includes('Days of use'));
// the names of the two files: the release tool makes and publishes them, the app asks for its system's
const appCount = await import(new URL('../chat/count.mjs', import.meta.url));
const usedNames = Object.values(SYSTEMS).map((s) => s.used);
check('the release tool makes and publishes the files days of use are counted by, and the app asks for those', /USED=\(([^)]*)\)/.exec(tool)?.[1].split(/\s+/).sort().join() === [...usedNames].sort().join()
  && tool.includes('for f in $USED; do') && tool.includes('$OUT/out/${^USED}') && same(Object.values(appCount.FILES), usedNames) && same(Object.keys(appCount.FILES), Object.keys(SYSTEMS)), usedNames);

console.log(failed ? `\n${failed} FAILED` : '\ndownloads: all ok');
process.exit(failed ? 1 : 0);

// a file of days opened by itself is no day of use: written down, it is left out
{
  const hist = [
    { day: '2026-12-09', tag: 'v1.4.0', system: 'mac', app: 2, line: 1, list: 2, first: 0, updates: 0, used: 1 },
    { day: '2026-12-10', tag: 'v1.4.0', system: 'mac', app: 5, line: 3, list: 4, first: 1, updates: 2, used: 3 },
    { day: '2026-12-10', tag: 'v1.4.0', system: 'windows', app: 3, line: 2, list: 2, first: 1, updates: 0, used: 1 },
  ];
  const plain = use(hist, '2026-12-10');
  check('with nothing written down, every fetch of the file is a day', plain.all.mac === 3 && plain.all.windows === 1 && plain.month === 4 && plain.lone === 0, JSON.stringify(plain));
  const row = strayRow({ version: '1.4.0', system: 'mac', which: 'used', n: '1', note: 'opened from the page', when: '2026-12-09', history: hist, strays: [] });
  check('a lone fetch of the file of days can be written down', row.which === 'used' && row.n === 1 && row.tag === 'v1.4.0' && !row.error, JSON.stringify(row));
  const less = use(hist, '2026-12-10', [row]);
  check('and is then no day of use: taken from the first growth of that file', less.all.mac === 2 && less.all.windows === 1 && less.month === 3 && less.lone === 1 && !less.days.some((d) => d.day === '2026-12-09'), JSON.stringify(less));
  const much = strayRow({ version: '1.4.0', system: 'mac', which: 'used', n: '3', when: '2026-12-10', history: hist, strays: [row] });
  check('no more can be taken than the file was fetched', /2 days of use on the Mac left/.test(much.error ?? ''), JSON.stringify(much));
  const none = strayRow({ version: '1.3.0', system: 'mac', which: 'used', n: '1', when: '2026-12-10', history: [{ day: '2026-12-09', tag: 'v1.3.0', system: 'mac', app: 2, line: 1, list: 1, first: 0, updates: 0, used: null }], strays: [] });
  check('nor from a release that counts no days', /no days of use have been counted/.test(none.error ?? ''), JSON.stringify(none));
  const told = report({ history: hist, mine: [], strays: [row], taken: null, daily: 'on', today: '2026-12-10' }).join('\n');
  check('the report says how many were left out', /1 lone fetch of that file, no day of use, left out/.test(told), told.split('\n').filter((l) => /days of use/.test(l)).join(' | '));
}
