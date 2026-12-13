// The lessons that come with the app (chat/starters/), so that somebody who has just installed it has something
// to press play on. A starter is a folder of parts (1.dan, 2.dan, …: each a scene as the stage plays it) and, when
// the lesson has parts still to come, its map (map.md); index.json names them in the order the Lessons page shows
// them, each with the field it belongs to and the question it answers.
//
// They are the tutor's own files and are read where they lie. A starter becomes a chat of the learner's only when
// it is opened: from then on it is a lesson like any other, to go on with, to ask about, to delete. That chat has
// no conversation behind it, so the tutor is told what the lesson said with the first thing the learner says in it.
// This file is the part that is pure; the server lists, opens and plays them (`starterList`, `openStarter`).
import fs from 'node:fs';
import path from 'node:path';
import { parseMap } from './courses.mjs';
import { lessonTitle, spokenText } from './player.mjs';

const read = (f) => { try { return fs.readFileSync(f, 'utf8'); } catch { return ''; } };
const said = (text) => text.split('\n').filter((l) => /^\s*say[: ]/i.test(l)).map(spokenText);

// Every starter in a folder, in the index's order: { name, title, subject, ask, turns, map, parts, toCome }.
// One the index names and the folder does not have (or that has no part) is left out.
export function starters(dir) {
  let index = [];
  try { index = JSON.parse(read(path.join(dir, 'index.json'))); } catch {}
  return (Array.isArray(index) ? index : []).flatMap((e) => {
    const name = path.basename(String(e?.name || '')), turns = [];
    for (let n = 1; name; n++) { const t = read(path.join(dir, name, n + '.dan')); if (!t.trim()) break; turns.push(t); }
    if (!turns.length) return [];
    const map = read(path.join(dir, name, 'map.md'));
    return [{ name, title: String(e.title || '') || lessonTitle(turns) || name, subject: String(e.subject || ''), ask: String(e.ask || ''), turns, map,
      parts: turns.length, toCome: parseMap(map).parts.filter((p) => p.state !== 'done').length }];
  });
}

// the ones the learner has not opened yet (`chats`: chats.list, each with the starter it was opened from)
export const untaken = (list, chats) => list.filter((s) => !chats.some((c) => c.starter === s.name));
// a starter as the Lessons page shows it
export const tile = (s) => ({ name: s.name, title: s.title, subject: s.subject, parts: s.parts, toCome: s.toCome });

// What the chat of an opened starter holds, by file, but for the stage as the lesson leaves it (state.dan: the
// engine's to say). The transcript has the question and what each part said, as a chat that was really asked has.
export function chatFiles(s, now = Date.now()) {
  const files = { 'turn.dan': '' };
  s.turns.forEach((t, i) => { files[path.join('turns', String(i + 1).padStart(3, '0') + '.dan')] = t; });
  if (s.map.trim()) files['map.md'] = s.map;
  files['messages.jsonl'] = s.turns.flatMap((t, i) => [
    { role: 'user', text: i ? 'Continue.' : s.ask || s.title, ts: now },
    { role: 'assistant', spoken: said(t), plan: '', memory: false, stage: null, meta: null, error: null, cut: false, ts: now },
  ]).map((m) => JSON.stringify(m)).join('\n') + '\n';
  files['session.json'] = JSON.stringify({ sid: null, home: 'shared', turn: s.turns.length, title: s.title, subject: s.subject || undefined,
    starter: s.name, lints: [], sent: [], updated: now }, null, 1);
  return files;
}

// What the tutor is told with the first message in such a chat: it did not hear this lesson being given.
export function note(s) {
  const parts = s.turns.map((t, i) => `Part ${i + 1}:\n${said(t).join('\n')}`).join('\n\n');
  return `<lesson_so_far>\nThis chat is a lesson that came with the app. The learner has watched it; you have no conversation of it, so here is what was asked and what each part said. The stage holds its picture (<stage>). Go on from it as you would from a lesson of your own.\nAsked: ${s.ask || s.title}\n\n${parts}\n</lesson_so_far>`;
}
