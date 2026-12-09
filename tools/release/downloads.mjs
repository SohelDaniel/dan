#!/usr/bin/env node
// How often Dan was downloaded, as far as anybody can tell. GitHub keeps one number for each file of each release
// and nothing else counts anything: `tutor release status` prints what this file makes of those numbers, and
// `tutor release snapshot` (run once a day by `tutor release daily on`) writes the day's numbers down, because
// GitHub keeps no history of them. `tutor release page` is the same numbers as a page (downloads-page.mjs).
//
// What the number is (measured 2026-12-08, research_notes/sharing-and-accounts/notes.md, section 7): a request
// that reached GitHub's redirect to the file, whether or not the file was then fetched; one address asking again
// within seconds is counted once, and two minutes later it is counted again; it shows some minutes late. So it is an upper bound on downloads and says nothing
// of people. The developer's own checks of a release with the real line are in it too, which is what `mine.tsv`
// is for: what is left when those are taken away is the nearest thing there is to "by others".
//
// First installs and updates apart: from the release after 1.2.0 an installer that has put Dan in place asks for
// one more file of the release, one name after a first install and another after an update. Their counts are
// `first` and `updates`; a release from before has neither (empty in the file, null here). A check of a release
// in a scratch folder asks for neither, so the two do not add up to the app's count.
//
// A counting file fetched by itself is no install: the files are public on the release's page, and whoever opens
// one there, or a crawler, is in its count (it happened within a quarter of an hour of the first such release).
// A real first install or update comes with a fetch of the app, which is how a lone fetch is known; it is
// written down in strays.tsv (`tutor release stray`) and left out of what is said from then on.
//
// Days of use: from the release after 1.3.0 an installed Dan asks for one more file of its own release once on a
// day the tutor answers in it (chat/count.mjs; the learner turns it off in Settings). Its count is `used`: how
// many days Dan was used, all installs of that release together. What it grew by between two readings a day
// apart is how many installs were in use that day. A request, as every count here: it says nothing of who, and
// whoever opens the file from the release's page is in it.
//
// Four files in one folder (docs/downloads, which the public repository ignores), tabs between the fields:
//   counts.tsv    day tag system app line list first updates used   a row whenever a release's numbers for a system have changed
//   traffic.tsv   day views visitors clones cloners   the repository page's days (GitHub forgets them after 14)
//   mine.tsv      when tag system n who note       this Mac's own fetches of the app, one row a sitting
//   strays.tsv    when tag system which n note     lone fetches of a counting file (`which`: first, updates or used)
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { page } from './downloads-page.mjs'; // the two name each other: neither uses the other before it is asked for something

// Which file of a release is which. `app` is the download itself, `line` the installer (fetched each time the
// install line is run, whatever comes of it), `list` what the installer and "Check for updates" both read,
// `first` and `updates` the file an installer asks for after a first install and after an update.
export const SYSTEMS = {
  mac: { name: 'the Mac', app: (f) => f.endsWith('.tar.gz'), line: 'install.sh', list: 'latest.txt', first: 'first-install-macos.txt', updates: 'update-macos.txt', used: 'used-macos.txt' },
  windows: { name: 'Windows', app: (f) => f.endsWith('.zip'), line: 'install.ps1', list: 'latest-windows.txt', first: 'first-install-windows.txt', updates: 'update-windows.txt', used: 'used-windows.txt' },
};
const COUNTS = ['day', 'tag', 'system', 'app', 'line', 'list', 'first', 'updates', 'used'];
const KEPT = ['app', 'line', 'list', 'first', 'updates', 'used']; // the numbers of a row
const TRAFFIC = ['day', 'views', 'visitors', 'clones', 'cloners'];
const MINE = ['when', 'tag', 'system', 'n', 'who', 'note'];
const STRAYS = ['when', 'tag', 'system', 'which', 'n', 'note'];
const TAG = /^v(\d+)\.(\d+)\.(\d+)$/;

// a table as rows, and a row as its line; a line that starts with # is a comment
export const table = (text, cols) => String(text ?? '').split(/\r?\n/).filter((l) => l && !l.startsWith('#'))
  .map((l) => Object.fromEntries(l.split('\t').map((v, i) => [cols[i], v]).filter(([k]) => k)));
const lineOf = (row, cols) => cols.map((c) => String(row[c] ?? '').replace(/[\t\r\n]/g, ' ')).join('\t');
const num = (v) => (/^\d+$/.test(String(v)) ? Number(v) : null); // a count, or null for one nobody wrote down
const range = (a, b) => (a === b ? String(a) : `${a} to ${b}`);
const plural = (n, word) => `${n} ${word}${n === 1 ? '' : 's'}`;
const newestFirst = (a, b) => { const x = TAG.exec(a).slice(1).map(Number), y = TAG.exec(b).slice(1).map(Number); return y[0] - x[0] || y[1] - x[1] || y[2] - x[2]; };

// GitHub's list of releases as one row for each release and system that has a file there.
export function counted(releases) {
  const rows = [];
  for (const r of releases ?? []) {
    if (r.draft || !TAG.test(r.tag_name ?? '')) continue;
    for (const [system, s] of Object.entries(SYSTEMS)) {
      const files = (r.assets ?? []).filter((a) => s.app(a.name) || a.name === s.line || a.name === s.list);
      const sum = (is) => files.filter((a) => is(a.name)).reduce((n, a) => n + (Number(a.download_count) || 0), 0);
      const one = (name) => { const a = (r.assets ?? []).find((a) => a.name === name); return a ? Number(a.download_count) || 0 : null; }; // null: a release without that file
      if (files.length) rows.push({ tag: r.tag_name, system, app: sum(s.app), line: sum((f) => f === s.line), list: sum((f) => f === s.list), first: one(s.first), updates: one(s.updates), used: one(s.used) });
    }
  }
  return rows;
}

// The newest row kept for each release and system.
export function standing(history) {
  const last = new Map();
  for (const r of history) last.set(r.tag + ' ' + r.system, r);
  return [...last.values()].filter((r) => TAG.test(r.tag) && SYSTEMS[r.system] && num(r.app) !== null)
    .map((r) => ({ ...r, ...Object.fromEntries(KEPT.map((k) => [k, num(r[k])])) })).sort((a, b) => newestFirst(a.tag, b.tag));
}

// What a day's reading adds to the history: a row for each release and system whose numbers are not the last kept.
export function added(history, now, day) {
  const last = new Map(history.map((r) => [r.tag + ' ' + r.system, r]));
  return now.filter((r) => { const was = last.get(r.tag + ' ' + r.system); return !was || KEPT.some((k) => num(was[k]) !== (r[k] ?? null)); })
    .map((r) => ({ day, ...r }));
}

// On which days the app's number grew, newest first: [{ day, more: [{ system, tag, n }] }]. A release's first
// row counts from nothing: the daily reading meets a release on its first day.
export function lately(history, days = 3) {
  const last = new Map(), by = new Map();
  for (const r of history) {
    const key = r.tag + ' ' + r.system, app = num(r.app);
    if (app === null || !TAG.test(r.tag)) continue;
    const n = app - (last.get(key) ?? 0);
    last.set(key, app);
    if (n > 0) { const d = by.get(r.day) ?? new Map(); by.set(r.day, d.set(key, (d.get(key) ?? 0) + n)); }
  }
  return [...by].sort(([a], [b]) => (a < b ? 1 : -1)).slice(0, days)
    .map(([day, more]) => ({ day, more: [...more].map(([key, n]) => ({ tag: key.split(' ')[0], system: key.split(' ')[1], n })) }));
}

// The days of use, as the readings show them: { all: { mac, windows }, days: [{ day, mac, windows }] (oldest first:
// what each system's number grew by at that day's reading), week, month (the last 7 and 30 days, both systems) },
// or null when no release counts them yet. A reading a day is what makes a day's growth "installs in use that
// day"; readings further apart add their days up.
export function use(history, today, strays = []) {
  const last = new Map(), by = new Map(), all = Object.fromEntries(Object.keys(SYSTEMS).map((s) => [s, 0]));
  // A file of days opened by itself (from the release's page, by a crawler) is no day of use. No install tells
  // it apart, so it is known only from outside (no Dan of that release was installed yet) and written down:
  // it is then taken from the first growth of that file.
  const lone = new Map();
  for (const s of strays) if (s.which === 'used') lone.set(s.tag + ' ' + s.system, (lone.get(s.tag + ' ' + s.system) ?? 0) + (num(s.n) ?? 0));
  let counts = false, left = 0;
  for (const r of [...history].sort((a, b) => (a.day < b.day ? -1 : a.day > b.day ? 1 : 0))) {
    const used = num(r.used), key = r.tag + ' ' + r.system;
    if (used === null || !TAG.test(r.tag) || !SYSTEMS[r.system]) continue;
    counts = true;
    let n = used - (last.get(key) ?? 0);
    last.set(key, used);
    const none = Math.min(Math.max(n, 0), lone.get(key) ?? 0);
    lone.set(key, (lone.get(key) ?? 0) - none);
    n -= none; left += none;
    if (n <= 0) continue;
    all[r.system] += n;
    const d = by.get(r.day) ?? { day: r.day, ...Object.fromEntries(Object.keys(SYSTEMS).map((s) => [s, 0])) };
    d[r.system] += n;
    by.set(r.day, d);
  }
  if (!counts) return null;
  const days = [...by.values()], within = (n) => days.filter((d) => (Date.parse(today) - Date.parse(d.day)) / 86400000 < n)
    .reduce((sum, d) => sum + Object.keys(SYSTEMS).reduce((m, s) => m + d[s], 0), 0);
  return { all, days, week: today ? within(7) : null, month: today ? within(30) : null, lone: left };
}

// How many of a system's downloads were anybody else's: [at least, at most]. A row of mine.tsv is one sitting
// (fetches made from this Mac within two minutes of each other): GitHub counted it at least once and at most as
// often as it fetched. Fetches further apart are each counted, so each is a row of its own.
export function others(rows, mine) {
  let least = 0, most = 0;
  for (const r of rows) {
    const sittings = mine.filter((m) => m.tag === r.tag && m.system === r.system && num(m.n) > 0);
    least += Math.max(0, r.app - sittings.reduce((n, m) => n + num(m.n), 0));
    most += Math.max(0, r.app - sittings.length);
  }
  return [least, most];
}

// The Dan installed on this Mac is the developer's own: its download is written down once for each version.
export function ownRow(mine, version, when) {
  const tag = 'v' + version;
  if (!TAG.test(tag) || mine.some((m) => m.who === 'own' && m.system === 'mac' && m.tag === tag)) return null;
  return { when, tag, system: 'mac', n: 1, who: 'own', note: 'the Dan in /Applications' };
}

// A check of a release with the real line, to be written down: the row, or { error } in words.
export function mineRow({ version, system, n, note, when, history }) {
  const tag = 'v' + String(version ?? '').replace(/^v/, '');
  if (!TAG.test(tag)) return { error: `${version ?? 'nothing'} is not a version (1.2.3)` };
  if (!SYSTEMS[system]) return { error: `the system is mac or windows, not ${system ?? 'nothing'}` };
  if (!/^[1-9]\d?$/.test(String(n))) return { error: `how many times the app was fetched is a number from 1 to 99, not ${n ?? 'nothing'}` };
  if (history.length && !history.some((r) => r.tag === tag && r.system === system)) return { error: `no release ${tag} has been counted for ${SYSTEMS[system].name}` };
  return { when, tag, system, n: Number(n), who: 'check', note: note ?? '' };
}

// What stands, cleared of the lone fetches written down: each row's first installs and updates less those that
// were a counting file fetched by itself, never less than none; `lone` is how many were taken from the row.
export function cleared(now, strays = []) {
  return now.map((r) => {
    if (r.first === null || r.updates === null) return { ...r, lone: 0 };
    const of = (which) => strays.filter((s) => s.tag === r.tag && s.system === r.system && s.which === which).reduce((n, s) => n + (num(s.n) ?? 0), 0);
    const first = Math.max(0, r.first - of('first')), updates = Math.max(0, r.updates - of('updates'));
    return { ...r, first, updates, lone: r.first - first + r.updates - updates };
  });
}

// How many of a row's first installs and updates cannot be installs: more than its app was fetched for by anything
// but this Mac's checks (a check asks for neither file, and a sitting of checks was counted once at least).
export function tooMany(r, mine) {
  if (r.first === null || r.updates === null) return 0;
  const checks = mine.filter((m) => m.tag === r.tag && m.system === r.system && m.who === 'check' && num(m.n) > 0).length;
  return Math.max(0, r.first + r.updates - Math.max(0, r.app - checks));
}

// A lone fetch of a counting file, to be written down: the row, or { error } in words. `which`: first, update or used.
export function strayRow({ version, system, which, n, note, when, history, strays = [] }) {
  const tag = 'v' + String(version ?? '').replace(/^v/, '');
  if (!TAG.test(tag)) return { error: `${version ?? 'nothing'} is not a version (1.2.3)` };
  if (!SYSTEMS[system]) return { error: `the system is mac or windows, not ${system ?? 'nothing'}` };
  const count = { first: 'first', update: 'updates', updates: 'updates', used: 'used' }[which];
  if (!count) return { error: `the count it is in is first, update or used, not ${which ?? 'nothing'}` };
  if (!/^[1-9]\d?$/.test(String(n))) return { error: `how many such fetches is a number from 1 to 99, not ${n ?? 'nothing'}` };
  const row = cleared(standing(history), strays).find((r) => r.tag === tag && r.system === system);
  if (count === 'used') {
    const had = strays.filter((s) => s.tag === tag && s.system === system && s.which === 'used').reduce((sum, s) => sum + (num(s.n) ?? 0), 0);
    const there = num(row?.used);
    if (there === null) return { error: `no days of use have been counted for ${tag} on ${SYSTEMS[system].name}` };
    if (Number(n) > there - had) return { error: `${tag} has ${plural(there - had, 'day')} of use on ${SYSTEMS[system].name} left to take from, not ${n}` };
    return { when, tag, system, which: count, n: Number(n), note: note ?? '' };
  }
  if (!row || row.first === null || row.updates === null) return { error: `no first installs or updates have been counted for ${tag} on ${SYSTEMS[system].name}` };
  if (Number(n) > row[count]) return { error: `${tag} has ${plural(row[count], count === 'first' ? 'first install' : 'update')} on ${SYSTEMS[system].name} left to take from, not ${n}` };
  return { when, tag, system, which: count, n: Number(n), note: note ?? '' };
}

// The repository page's days, with what GitHub says now laid over what was kept (it corrects its newest days).
export function trafficWith(kept, views, clones) {
  const by = new Map(kept.map((r) => [r.day, { ...r }]));
  const put = (day, more) => by.set(day, { day, views: 0, visitors: 0, clones: 0, cloners: 0, ...by.get(day), ...more });
  for (const v of views?.views ?? []) put(v.timestamp.slice(0, 10), { views: v.count, visitors: v.uniques });
  for (const c of clones?.clones ?? []) put(c.timestamp.slice(0, 10), { clones: c.count, cloners: c.uniques });
  return [...by.values()].sort((a, b) => (a.day < b.day ? -1 : 1));
}

// The app's downloads added up over the releases as the days went: [{ day, mac, windows }], a row for each day
// a reading changed a count, and one for `today` (a count holds until the next reading changes it).
export function series(history, today) {
  const last = new Map(), out = [];
  const total = (system) => [...last].reduce((n, [key, app]) => n + (key.endsWith(' ' + system) ? app : 0), 0);
  const close = (day) => out.push({ day, ...Object.fromEntries(Object.keys(SYSTEMS).map((s) => [s, total(s)])) });
  let day = null;
  for (const r of [...history].sort((a, b) => (a.day < b.day ? -1 : a.day > b.day ? 1 : 0))) {
    const app = num(r.app);
    if (app === null || !TAG.test(r.tag) || !SYSTEMS[r.system]) continue;
    if (day !== null && r.day !== day) close(day);
    day = r.day;
    last.set(r.tag + ' ' + r.system, app);
  }
  if (day !== null) close(day);
  if (today && out.length && out.at(-1).day < today) out.push({ ...out.at(-1), day: today });
  return out;
}

// What `tutor release status` prints. `taken`: the last reading ({ day, page: { views, visitors } }) or null;
// `daily`: 'on' or 'off'; `today`: the day it is.
export function report({ history, mine, strays = [], taken, daily, today }) {
  const now = cleared(standing(history), strays);
  if (!now.length) return ['downloads: nothing has been counted yet'];
  const out = ['downloads, as GitHub counts them (requests, some minutes behind; they say nothing of who):'];
  for (const [system, s] of Object.entries(SYSTEMS)) {
    const rows = now.filter((r) => r.system === system);
    if (!rows.length) continue;
    const all = rows.reduce((n, r) => n + r.app, 0), [least, most] = others(rows, mine);
    out.push(`  ${(s.name + ':').padEnd(9)}${String(all).padStart(4)} in all, ${range(least, most)} by others (this Mac's own checks and updates: ${range(all - most, all - least)})`);
  }
  const apart = now.filter((r) => r.first !== null && r.updates !== null); // the releases whose installer says which it was
  if (apart.length) {
    const of = (system) => { const rows = apart.filter((r) => r.system === system); return rows.length ? `${SYSTEMS[system].name} ${plural(rows.reduce((n, r) => n + r.first, 0), 'first install')} and ${plural(rows.reduce((n, r) => n + r.updates, 0), 'update')}` : ''; };
    out.push(`  since ${apart.at(-1).tag} the installer says which it was: ${Object.keys(SYSTEMS).map(of).filter(Boolean).join('; ')}`);
    const lone = apart.reduce((n, r) => n + r.lone, 0);
    out.push(`  (your own Dan is among them; a check of a release in a scratch folder is in neither${lone ? `; ${lone} lone fetch${lone === 1 ? '' : 'es'} of a counting file, no install, ${lone === 1 ? 'is' : 'are'} left out` : ''})`);
    for (const r of apart) {
      const n = tooMany(r, mine); // more than the app was fetched for: somebody opened a counting file by itself
      if (n) out.push(`  ${r.tag} on ${SYSTEMS[r.system].name}: ${n} more of these than its app was fetched for, so ${n === 1 ? 'one is' : 'they are'} no install (tutor release stray ${r.tag.slice(1)} ${r.system} first|update ${n} "what")`);
    }
  }
  const u = use(history, today, strays); // the days Dan was used, where a release counts them
  if (u) {
    out.push(`  days of use (an installed Dan says so once on a day it teaches): ${Object.entries(SYSTEMS).map(([system, s]) => `${s.name} ${u.all[system]}`).join(', ')}; ${u.week} in the last 7 days, ${u.month} in the last 30${u.lone ? ` (${plural(u.lone, 'lone fetch').replace(/fetchs$/, 'fetches')} of that file, no day of use, left out)` : ''}`);
    for (const d of u.days.slice(-3).reverse()) out.push(`           ${d.day}: ${Object.entries(SYSTEMS).filter(([system]) => d[system]).map(([system, s]) => `${s.name} ${plural(d[system], 'install')} in use`).join(', ')}`);
  }
  const tags = [...new Set(now.map((r) => r.tag))], shown = tags.slice(0, 3);
  const said = (r) => `${SYSTEMS[r.system].name} ${r.app}${r.first === null || r.updates === null ? '' : ` (${r.first} new, ${plural(r.updates, 'update')})`}${r.line === null ? '' : `, the line ${r.line}`}`;
  for (const tag of shown) out.push(`  ${tag.padEnd(8)} ${now.filter((r) => r.tag === tag).map(said).join('; ')}`);
  const older = now.filter((r) => !shown.includes(r.tag));
  if (older.length) out.push(`  earlier  ${Object.entries(SYSTEMS).map(([system, s]) => [s.name, older.filter((r) => r.system === system)]).filter(([, rows]) => rows.length)
    .map(([name, rows]) => `${name} ${rows.reduce((n, r) => n + r.app, 0)} over ${rows.length} release${rows.length === 1 ? '' : 's'}`).join('; ')}`);
  const grew = (more) => Object.entries(SYSTEMS).map(([system, s]) => [s.name, more.filter((m) => m.system === system)]).filter(([, of]) => of.length)
    .map(([name, of]) => `${name} +${of.reduce((n, m) => n + m.n, 0)} (${of.length === 1 ? of[0].tag : of.map((m) => `${m.tag} +${m.n}`).join(', ')})`).join('; ');
  for (const [i, d] of lately(history).entries()) out.push(`  ${i ? '        ' : 'lately  '} ${d.day}: ${grew(d.more)}`);
  if (taken?.page) out.push(`  the repository's page: ${taken.page.views} views by ${taken.page.visitors} visitors in the 14 days before ${taken.day}`);
  const stale = taken && today && (Date.parse(today) - Date.parse(taken.day)) / 86400000 > 2;
  out.push(`  the daily count is ${daily === 'on' ? 'on' : 'off (tutor release daily on)'}${taken ? `, last taken ${taken.day}` : ', never taken'}${daily === 'on' && stale ? ": it has not run for days (tutor release snapshot says why)" : ''}`);
  return out;
}

// ---- the files and GitHub

const here = (dir, name) => path.join(dir, name);
const read = (file) => { try { return fs.readFileSync(file, 'utf8'); } catch { return ''; } };
const HEADS = { 'counts.tsv': COUNTS, 'traffic.tsv': TRAFFIC, 'mine.tsv': MINE, 'strays.tsv': STRAYS };
function append(dir, name, rows) {
  if (!rows.length) return;
  fs.mkdirSync(dir, { recursive: true });
  const file = here(dir, name), head = fs.existsSync(file) ? '' : '# ' + HEADS[name].join('\t') + '\n';
  fs.appendFileSync(file, head + rows.map((r) => lineOf(r, HEADS[name])).join('\n') + '\n');
}
export const kept = (dir) => ({ history: table(read(here(dir, 'counts.tsv')), COUNTS), traffic: table(read(here(dir, 'traffic.tsv')), TRAFFIC), mine: table(read(here(dir, 'mine.tsv')), MINE), strays: table(read(here(dir, 'strays.tsv')), STRAYS) });
const viaGh = (what) => JSON.parse(execFileSync('gh', ['api', what], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'], timeout: 60000 }));

// One reading, written down: the counts that changed, the page's days, this Mac's own Dan if it is a new one.
// `api(path)` answers GitHub's API (a test stands in for it). The traffic is the owner's to read: without it
// the counts are still taken.
export function snapshot({ dir, repo, day, when, installed, stamp, api = viaGh }) {
  const releases = api(`repos/${repo}/releases?per_page=100`);
  let views = null, clones = null;
  try { views = api(`repos/${repo}/traffic/views`); clones = api(`repos/${repo}/traffic/clones`); } catch { /* not this account's to see */ }
  const was = kept(dir), rows = added(was.history, counted(releases), day);
  append(dir, 'counts.tsv', rows);
  if (views) {
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(here(dir, 'traffic.tsv'), '# ' + TRAFFIC.join('\t') + '\n' + trafficWith(was.traffic, views, clones).map((r) => lineOf(r, TRAFFIC)).join('\n') + '\n');
  }
  const own = installed ? ownRow(was.mine, installed, when) : null;
  if (own && rows.concat(was.history).some((r) => r.tag === own.tag && r.system === 'mac')) append(dir, 'mine.tsv', [own]);
  const taken = { day, added: rows.length, page: views ? { views: views.count, visitors: views.uniques } : null };
  if (stamp) { fs.mkdirSync(path.dirname(stamp), { recursive: true }); fs.writeFileSync(stamp, JSON.stringify(taken) + '\n'); }
  return taken;
}

// ---- the command:  downloads.mjs status|snapshot|mine|stray|page … --repo OWNER/NAME --dir DIR [--stamp FILE] [--installed VERSION] [--daily on|off] [--out FILE]
function main(argv) {
  const opt = {}, words = [];
  for (let i = 0; i < argv.length; i++) { if (argv[i].startsWith('--')) opt[argv[i].slice(2)] = argv[++i] ?? ''; else words.push(argv[i]); }
  const [what, ...rest] = words, at = new Date(), two = (n) => String(n).padStart(2, '0');
  const day = `${at.getFullYear()}-${two(at.getMonth() + 1)}-${two(at.getDate())}`, when = `${day} ${two(at.getHours())}:${two(at.getMinutes())}`;
  const take = () => snapshot({ dir: opt.dir, repo: opt.repo, day, when, installed: opt.installed, stamp: opt.stamp });
  if (what === 'snapshot') {
    try { const t = take(); console.log(`${when}  ${t.added ? `${t.added} count${t.added === 1 ? '' : 's'} changed` : 'nothing new'}`); } catch (e) {
      console.log(`${when}  GitHub did not say (is gh signed in?): ${String(e.stderr || e.message).trim().split('\n')[0]}`);
      return 1;
    }
  } else if (what === 'status') {
    let failed = false;
    try { take(); } catch { failed = true; }
    let taken = null;
    try { taken = JSON.parse(read(opt.stamp)); } catch { /* never taken */ }
    for (const l of report({ ...kept(opt.dir), taken, daily: opt.daily, today: day })) console.log(l);
    if (failed) console.log('  (GitHub did not say just now, so this is the last reading kept: is gh signed in?)');
  } else if (what === 'mine') {
    const row = mineRow({ version: rest[0], system: rest[1], n: rest[2], note: rest.slice(3).join(' '), when, history: kept(opt.dir).history });
    if (row.error) { console.error(`release: ${row.error}\n  tutor release mine VERSION mac|windows HOW-MANY ["what it was"]`); return 1; }
    append(opt.dir, 'mine.tsv', [row]);
    console.log(`written down: ${row.n} fetch${row.n === 1 ? '' : 'es'} of ${row.tag} for ${SYSTEMS[row.system].name} were this Mac's own`);
  } else if (what === 'stray') {
    const k = kept(opt.dir);
    const row = strayRow({ version: rest[0], system: rest[1], which: rest[2], n: rest[3], note: rest.slice(4).join(' '), when, history: k.history, strays: k.strays });
    if (row.error) { console.error(`release: ${row.error}\n  tutor release stray VERSION mac|windows first|update|used HOW-MANY ["what it was"]`); return 1; }
    append(opt.dir, 'strays.tsv', [row]);
    console.log(`written down: ${row.n} lone fetch${row.n === 1 ? '' : 'es'} among ${row.tag}'s ${row.which === 'first' ? 'first installs' : row.which === 'used' ? 'days of use' : 'updates'} for ${SYSTEMS[row.system].name}, left out of the count from now on`);
  } else if (what === 'page') { // the same numbers as a page to look at, written to --out
    if (!opt.out) { console.error('downloads.mjs page --out FILE'); return 1; }
    try { take(); } catch { /* the page is then the last reading kept */ }
    let taken = null;
    try { taken = JSON.parse(read(opt.stamp)); } catch { /* never taken */ }
    fs.mkdirSync(path.dirname(opt.out), { recursive: true });
    fs.writeFileSync(opt.out, page({ ...kept(opt.dir), taken, daily: opt.daily, today: day, repo: opt.repo }));
    console.log(`the downloads as a page: ${opt.out}`);
  } else { console.error('downloads.mjs status|snapshot|mine|stray|page'); return 1; }
  return 0;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(main(process.argv.slice(2)));
