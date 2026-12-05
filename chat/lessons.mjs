// The learner's lessons as a page of covers (the "Lessons" page). A lesson is a chat that has been answered at
// least once. It is its scripts (turns/NNN.dan), never a video: a cover is a picture the engine draws of where
// the lesson stands, and a click opens the chat, where the script plays on the stage.
//
// The page decides for the learner what is on top: the lessons with a part still to come ("Continue"), then
// some that were finished days ago ("Come back to"). Under that, a shelf for each course, then one for each subject.
// A card's side lesson hangs under the lesson it was opened from, and a tool no card was opened for is there
// as a lesson not made yet.
//
// (`chat/library/` is something else: scenes kept for the tutor to load again by name.)
import fs from 'node:fs';
import path from 'node:path';
import { parseMap } from './courses.mjs';
import { lessonParts, lessonTitle } from './player.mjs';

const DAY = 864e5;
const TOP = 4; // of each kind on top: a row of the page at its usual width
const AGAIN = { after: 2, within: 45 }; // days since a lesson was last asked something, for "Come back to"

// a chat's scenes, one for each answer, oldest first
export function turnsOf(dir) {
  try { return fs.readdirSync(path.join(dir, 'turns')).sort().map((f) => fs.readFileSync(path.join(dir, 'turns', f), 'utf8')); } catch { return []; }
}

// One chat (a row of chats.list) as a lesson, or null when it has no answer yet.
//   title    the question on its stage, unless the learner named the chat
//   toCome   parts of its map not done yet    tools: what its parts lean on, each with the part that names it first
export function lessonOf(root, chat) {
  const dir = path.join(root, chat.id), turns = turnsOf(dir);
  if (!turns.length) return null;
  let map = '';
  try { map = fs.readFileSync(path.join(dir, 'map.md'), 'utf8'); } catch {}
  const tools = [];
  for (const p of lessonParts(turns))
    for (const t of p.tools) if (!tools.some((x) => x.name.toLowerCase() === t.name.toLowerCase())) tools.push({ name: t.name, turn: p.turn });
  return { id: chat.id, title: (chat.named ? '' : lessonTitle(turns)) || chat.title, subject: chat.subject || '', course: chat.course || null,
    updated: chat.updated, parts: turns.length, toCome: parseMap(map).parts.filter((p) => p.state !== 'done').length, tools, from: chat.from || null };
}

// The page: { top: { go, again }, shelves: [{ kind, id?, name, lessons }] }. lessons: what lessonOf gives, for
// every chat; courses: [{ id, name }] in the order the sidebar lists them. A lesson carries `sides`: its side
// lessons and the tools not opened yet ({ name, id } or { name, turn } for one not made).
export function page(lessons, courses, now = Date.now()) {
  const byId = new Map(lessons.map((l) => [l.id, l]));
  const side = (l) => l.from && byId.has(l.from.chat);
  const main = lessons.filter((l) => !side(l)).map((l) => {
    const opened = lessons.filter((s) => side(s) && s.from.chat === l.id);
    const made = opened.map((s) => ({ name: s.from.tool || s.title, id: s.id }));
    const not = l.tools.filter((t) => !made.some((m) => m.name.toLowerCase() === t.name.toLowerCase())).map((t) => ({ name: t.name, turn: t.turn }));
    return { ...l, sides: [...made, ...not] };
  }).sort((a, b) => b.updated - a.updated);

  const go = main.filter((l) => l.toCome).slice(0, TOP);
  const again = main.filter((l) => !l.toCome && now - l.updated >= AGAIN.after * DAY && now - l.updated <= AGAIN.within * DAY).slice(0, TOP);

  const shelves = [];
  for (const c of courses) {
    const mine = main.filter((l) => l.course === c.id);
    if (mine.length) shelves.push({ kind: 'course', id: c.id, name: c.name, lessons: mine });
  }
  const known = new Set(courses.map((c) => c.id)), loose = main.filter((l) => !known.has(l.course));
  const subjects = [...new Set(loose.map((l) => l.subject).filter(Boolean))]
    .map((s) => ({ kind: 'subject', name: s, lessons: loose.filter((l) => l.subject === s) }))
    .sort((a, b) => b.lessons.length - a.lessons.length || a.name.localeCompare(b.name));
  shelves.push(...subjects);
  const unfiled = loose.filter((l) => !l.subject);
  if (unfiled.length) shelves.push({ kind: 'unfiled', name: '', lessons: unfiled });
  return { top: { go, again }, shelves };
}
