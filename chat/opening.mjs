// A new chat's opening. A chat nobody has asked anything in does not show an empty stage with "Ask me anything":
// it shows what the tutor does. One of the scenes in chat/openings/ plays on the stage, a question and the picture
// that goes with it, drawn by the engine in the look worn, silent (no Say line: nothing is asked of the voice).
// Under the stage that question can be tapped, and is then asked as the learner's own. The scene is the stage's
// alone: it is never part of the chat (not in state.dan, not sent to Claude, not in a cover or a saved video), it
// stays while the tutor thinks about the first question, as a lesson's picture would, and the answer's first words
// take its place. This file is the part that is pure; the server shows and clears it (`showOpening`, `runTurn`).
import fs from 'node:fs';
import path from 'node:path';

// the question an opening is drawn for: its title, which is also what a tap asks
export const askOf = (text) => (/^title "([^"]+)"/m.exec(text) || [])[1] || '';

// the scenes in a folder, by name: [{ name, ask, text }]. One without a question on top is left out.
export function openings(dir) {
  let names = [];
  try { names = fs.readdirSync(dir).filter((f) => f.endsWith('.dan')).sort(); } catch {}
  return names.map((f) => { const text = fs.readFileSync(path.join(dir, f), 'utf8'); return { name: f.slice(0, -4), ask: askOf(text), text }; })
    .filter((o) => o.ask);
}

// Which one a chat opens on: the one after the last shown, so no opening is seen twice running; with none shown
// yet (the tutor has just started), the chat's own, by its id.
export function pick(list, id, last = '') {
  if (!list.length) return null;
  const was = list.findIndex((o) => o.name === last);
  if (was >= 0) return list[(was + 1) % list.length];
  let h = 0;
  for (const ch of String(id)) h = (h * 31 + ch.charCodeAt(0)) >>> 0;
  return list[h % list.length];
}

// a chat made for one thing (a card's side lesson) opens on that thing's name instead, large on an empty stage
export const named = (name) => `title "${String(name).replace(/"/g, "'").replace(/\s+/g, ' ').trim()}"\n`;
