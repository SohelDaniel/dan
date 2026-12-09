// What the learner has chosen: in Settings the voice on or off, which voice, and the look; under the stage how
// fast a lesson plays. Kept in chat/settings.json (ignored by git). A choice is kept when it is made, not when the
// next question is sent.
import fs from 'node:fs';
import { MODES } from './theme.mjs';

export const EFFORTS = ['low', 'medium', 'high', 'xhigh', 'max'];

// The tutor's model and how long it thinks are not the learner's to choose: Opus with long thinking, what every
// habit in the prompt was written and measured on (a friend's first lessons ran on a model nobody had tuned,
// because Settings offered it). A model chosen there before, still in the file, is not read. For the developer:
// the flags --model and --effort, or "developer": { "model", "effort" } in the file, which the app reads too.
export function modelOf(saved, flag) {
  const dev = saved?.developer || {};
  const effort = flag('--effort', dev.effort || 'high');
  return { model: flag('--model', dev.model || 'opus'), effort: EFFORTS.includes(effort) ? effort : 'high' };
}
// How fast a lesson is played: the speeds a video player offers. (An older version kept the pace the voice was
// asked to speak at under the same name, 0.85 to 1.25: one that is not a speed here is not read.)
export const SPEEDS = [0.75, 1, 1.25, 1.5, 1.75, 2];
export const speedOf = (s) => (SPEEDS.includes(Number(s)) ? Number(s) : 1);
export const readSettings = (file) => { try { return JSON.parse(fs.readFileSync(file, 'utf8')) || {}; } catch { return {}; } };
export const writeSettings = (file, s) => fs.writeFileSync(file, JSON.stringify(s, null, 2) + '\n');

// What a request changes: only the fields it carries, and only values that mean something.
export function choices(b) {
  const c = {};
  if (typeof b?.on === 'boolean') c.mute = !b.on;
  if (typeof b?.voice === 'string') c.voice = b.voice;
  if (SPEEDS.includes(Number(b?.speed))) c.speed = Number(b.speed);
  if (typeof b?.look === 'string' && /^[a-z]+$/.test(b.look)) c.look = b.look; // one of the looks on offer (chat/theme.mjs)
  if (MODES.includes(b?.mode)) c.mode = b.mode; // the look's light or dark version, or the Mac's
  if (b?.scheme === 'day' || b?.scheme === 'night') c.scheme = b.scheme; // the Mac's appearance, as the page reports it
  if (typeof b?.count === 'boolean') c.count = b.count; // whether a day of use is counted (chat/count.mjs)
  if (b?.told === true) c.told = true; // the learner has been shown that days of use are counted
  return c;
}
