// Is there a newer Dan? Asked only when the learner asks (Settings, "Check for updates"): nothing checks by
// itself, and nothing is downloaded from here. A release is a few files on GitHub; one among them says what the
// newest is for this system, as `key=value` lines (`latest.txt` for the Mac, `latest-windows.txt` for Windows:
// the installers read the same files, install.sh and install.ps1). Updating is the install command run again,
// and the page behind PAGE shows it.
import { WINDOWS } from './system.mjs';

export const PAGE = 'https://danielsohel.com/dan';
// each system's line to paste and its list of the newest release; a release for one system carries the other's
// list along as it was, so each list always names the newest app there is for its system
export const COMMANDS = { mac: 'curl -fsSL https://danielsohel.com/dan/install.sh | bash', windows: 'irm https://danielsohel.com/dan/install.ps1 | iex' };
export const FEEDS = { mac: 'https://github.com/SohelDaniel/dan/releases/latest/download/latest.txt',
  windows: 'https://github.com/SohelDaniel/dan/releases/latest/download/latest-windows.txt' };
export const COMMAND = COMMANDS[WINDOWS ? 'windows' : 'mac'];
export const FEED = FEEDS[WINDOWS ? 'windows' : 'mac'];

const VERSION = /^(\d+)\.(\d+)\.(\d+)$/;
// "1.4.0" as three numbers, or null for anything that is not a release's version ("dev", a git commit)
export const numbers = (v) => { const m = VERSION.exec(String(v ?? '').trim()); return m ? m.slice(1).map(Number) : null; };
// Is version `a` newer than version `b`? Never, when either is not a version.
export function newer(a, b) {
  const x = numbers(a), y = numbers(b);
  if (!x || !y) return false;
  for (let i = 0; i < 3; i++) if (x[i] !== y[i]) return x[i] > y[i];
  return false;
}

// The list as an object. Only a known key with a value of its shape is kept: the text comes from the network.
const SHAPES = { version: VERSION, date: /^\d{4}-\d{2}-\d{2}$/, min_macos: /^\d+(\.\d+){0,2}$/, min_windows: /^\d+(\.\d+){0,2}$/, arch: /^[a-z0-9_]+$/, file: /^[A-Za-z0-9._-]+$/,
  sha256: /^[0-9a-f]{64}$/, size: /^\d+$/, notes: /^[^\x00-\x1f\x7f]{0,300}$/ };
export function manifest(text) {
  const out = {};
  for (const line of String(text).split('\n').slice(0, 40)) {
    const at = line.indexOf('='), key = line.slice(0, at).trim(), value = line.slice(at + 1).trim();
    if (at > 0 && SHAPES[key] && !(key in out) && SHAPES[key].test(value)) out[key] = value;
  }
  return out;
}

// What Settings says: 'dev' (a checkout of the repository, which git updates), 'current', 'newer' (with the
// version, its date and a line on what changed) or 'unknown' with why. `fetch` is an argument so a test can
// stand in for the network.
export async function check({ version, installed, feed = FEED, fetch = globalThis.fetch, timeout = 8000 }) {
  const mine = { version: numbers(version) ? version : 'dev', page: PAGE, command: COMMAND };
  if (!installed || !numbers(version)) return { ...mine, state: 'dev' };
  let m;
  try {
    const res = await fetch(feed, { redirect: 'follow', cache: 'no-store', signal: AbortSignal.timeout(timeout) });
    if (!res.ok) return { ...mine, state: 'unknown', why: `the list of releases answered ${res.status}` };
    m = manifest(await res.text());
  } catch (e) {
    return { ...mine, state: 'unknown', why: e?.name === 'TimeoutError' ? 'no answer in time' : 'no connection' };
  }
  if (!m.version) return { ...mine, state: 'unknown', why: 'the list of releases could not be read' };
  return newer(m.version, version) ? { ...mine, state: 'newer', latest: m.version, date: m.date || '', notes: m.notes || '' }
    : { ...mine, state: 'current', latest: m.version };
}
