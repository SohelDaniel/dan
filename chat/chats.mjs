// The learner's chats as folders (chat/sessions/<id>/, each with a session.json), and what the sidebar's menu
// does to one: a new name, a move into a course or out of it, and delete. Nothing of the learner's is ever
// removed: a deleted chat's folder is moved to .trash beside the others, whole, and can be put back.
// The server carries these out (chat/server.mjs, /api/chat); the chat that is open is its to look after.
import fs from 'node:fs';
import path from 'node:path';

const TRASH = '.trash';
const one = (id) => path.basename(String(id || '')); // an id is a folder's name, never a path
const metaFile = (root, id) => path.join(root, one(id), 'session.json');
const readJson = (f) => { try { return JSON.parse(fs.readFileSync(f, 'utf8')); } catch { return null; } };

export const cleanTitle = (t) => String(t ?? '').replace(/\s+/g, ' ').trim().slice(0, 120);

export const readMeta = (root, id) => (one(id) && !one(id).startsWith('.') ? readJson(metaFile(root, id)) : null);
// Change what a chat's session.json says. `updated` is left alone: a new name is not a new lesson, and the
// sidebar's order is by when a chat was last asked something.
function edit(root, id, change) {
  const m = readMeta(root, id);
  if (!m) return null;
  const next = { ...m, ...change };
  fs.writeFileSync(metaFile(root, id), JSON.stringify(next, null, 1));
  return next;
}

// Every chat in a folder, newest first, as the sidebar lists them.
function listIn(dir) {
  let names = [];
  try { names = fs.readdirSync(dir); } catch {}
  return names.filter((d) => !d.startsWith('.')).flatMap((d) => {
    const m = readJson(path.join(dir, d, 'session.json'));
    return m ? [{ id: d, title: m.title || 'New chat', turns: m.turn || 0, updated: m.updated || 0, course: m.course || null }] : [];
  }).sort((a, b) => b.updated - a.updated);
}
export const list = (root) => listIn(root);
export const listTrash = (root) => listIn(path.join(root, TRASH));

// A name the learner gave: kept as typed, on one line. An empty one changes nothing.
export function rename(root, id, title) {
  const t = cleanTitle(title);
  return t ? edit(root, id, { title: t }) : null;
}
// Into a course (its id), or out of any (null). The files the chat's Claude was given were another course's.
export const move = (root, id, course) => edit(root, id, { course: course || undefined, sent: [] });

function carry(from, to) {
  if (!fs.existsSync(path.join(from, 'session.json')) || fs.existsSync(to)) return false;
  fs.mkdirSync(path.dirname(to), { recursive: true });
  fs.renameSync(from, to);
  return true;
}
export const trash = (root, id) => !!readMeta(root, id) && carry(path.join(root, one(id)), path.join(root, TRASH, one(id)));
export const restore = (root, id) => !!one(id) && !one(id).startsWith('.') && carry(path.join(root, TRASH, one(id)), path.join(root, one(id)));
