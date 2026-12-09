// A day on which Dan was used, counted with no server of anybody's and nothing that says who. On a day the tutor
// answers, an installed Dan asks GitHub once for one small file of its own release (`used-macos.txt` or
// `used-windows.txt`: tools/release.sh makes them). GitHub keeps one number for each file of a release, how often
// it was asked for, and that number is all anybody learns: no name, no id, nothing of the lesson. The learner
// turns it off in Settings. `tutor release status` reads the numbers (tools/release/downloads.mjs).
//
// Not counted: a Dan run from its repository, a version that is no release, a test (DAN_NO_COUNT), a day
// already counted. A request that fails is asked again with the day's next answer, and never holds one up.
import fs from 'node:fs';
import { numbers } from './update.mjs';

export const FILES = { mac: 'used-macos.txt', windows: 'used-windows.txt' };
export const RELEASES = 'https://github.com/SohelDaniel/dan/releases';
export const addressOf = (version, system, releases = RELEASES) => `${releases}/download/v${version}/${FILES[system]}`;
const two = (n) => String(n).padStart(2, '0');
// the learner's own day, not Greenwich's: a lesson at midnight belongs to the evening
export const dayOf = (at = new Date()) => `${at.getFullYear()}-${two(at.getMonth() + 1)}-${two(at.getDate())}`;

// Is today's use still to be counted? `on`: the learner's choice (not false), `last`: the day last counted.
export const due = ({ installed, version, system, on, last, today, env = process.env }) =>
  !!installed && !!numbers(version) && !!FILES[system] && on !== false && !env.DAN_NO_COUNT && last !== today;

// Count today if it is due: true when the request was made and answered. `stamp`: the file that keeps the day
// last counted. The network is an argument, so a test stands in for it.
export async function count({ installed, version, system, on, stamp, today = dayOf(), fetch = globalThis.fetch, env = process.env, wait = 5000 }) {
  let last = '';
  try { last = fs.readFileSync(stamp, 'utf8').trim(); } catch { /* never counted */ }
  if (!due({ installed, version, system, on, last, today, env })) return false;
  try {
    const r = await fetch(addressOf(version, system), { signal: AbortSignal.timeout(wait) });
    if (!r.ok) return false; // a release without the file, or GitHub is away: nothing is kept, so the next answer asks again
    fs.writeFileSync(stamp, today + '\n');
    return true;
  } catch { return false; }
}
