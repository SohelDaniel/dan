// What is chosen in Settings: the model, how long it thinks, the voice on or off, which voice and how fast. Kept
// in chat/settings.json (ignored by git). A choice is kept when it is made: the model and the thinking level
// used to be kept only when the next question was sent, so a choice not followed by one was gone at the next
// chat, and the voice turned off was back on at the next start.
import fs from 'node:fs';

export const EFFORTS = ['low', 'medium', 'high', 'xhigh', 'max'];
export const readSettings = (file) => { try { return JSON.parse(fs.readFileSync(file, 'utf8')) || {}; } catch { return {}; } };
export const writeSettings = (file, s) => fs.writeFileSync(file, JSON.stringify(s, null, 2) + '\n');

// What a request changes: only the fields it carries, and only values that mean something.
export function choices(b) {
  const c = {};
  if (typeof b?.model === 'string' && b.model.trim() && b.model.length <= 80) c.model = b.model.trim();
  if (EFFORTS.includes(b?.effort)) c.effort = b.effort;
  if (typeof b?.on === 'boolean') c.mute = !b.on;
  if (typeof b?.voice === 'string') c.voice = b.voice;
  if (Number(b?.speed) >= 0.5 && Number(b?.speed) <= 1.5) c.speed = Number(b.speed);
  return c;
}
