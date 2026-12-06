// Courses: a workspace whose chats share its files and its map.
//
//   chat/courses/<id>/course.json   name, when made, how the planning went
//   chat/courses/<id>/map.md        the course's map: the one question it answers, the questions under it, the
//                                   parts and which are done, the picture each idea is drawn in, the notation.
//                                   Written by the tutor, edited freely by the learner, given with every question
//   chat/courses/<id>/files/        the material, added once, there for every chat of the course
//   chat/courses/<id>/files.json    what each file holds, in a few lines (written by the planning call)
//
// A chat belongs to a course through `course` in its session.json. A chat outside any course has a map of its own
// (sessions/<id>/map.md): the same format, for one topic. All of this is the learner's data, never in git.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { kindOf, looksLikeText, pageCount, blocksFor, textOf } from './ingest.mjs';
import { ask, fence } from './claude.mjs';
import { kept } from './paths.mjs';

const HERE = path.dirname(fileURLToPath(import.meta.url));
export const COURSES = process.env.TUTOR_COURSES || kept('courses'); // a test points this at a scratch folder
const PLAN_PROMPT = path.join(HERE, 'course-prompt.md');
const PDF_PAGES = 100; // above this Claude reads a PDF's text (with page marks) instead of its pages
const FILE_LIMIT = 60e6;

const readJson = (f, dflt) => { try { return JSON.parse(fs.readFileSync(f, 'utf8')); } catch { return dflt; } };
const writeJson = (f, v) => fs.writeFileSync(f, JSON.stringify(v, null, 2) + '\n');
const safeId = (id) => (/^[a-z0-9][a-z0-9-]{0,60}$/.test(String(id)) ? String(id) : '');
export const courseDir = (id) => path.join(COURSES, safeId(id) || '_');
const slug = (s) => String(s).toLowerCase().normalize('NFKD').replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 40) || 'course';
// a file name as the learner gave it, minus anything that could leave the folder
const safeName = (n) => path.basename(String(n || '')).replace(/[\0/\\]/g, '').replace(/^\.+/, '').slice(0, 160);

export function course(id) {
  if (!safeId(id)) return null;
  return readJson(path.join(courseDir(id), 'course.json'), null);
}
// when a course was last saved: never the same moment twice, so "most recently touched first" is an order (two
// saves within one millisecond used to tie, and the list then fell back to folder order)
let lastSave = 0;
const saveTime = () => (lastSave = Math.max(Date.now(), lastSave + 1));
export function saveCourse(m) {
  m.updated = saveTime();
  writeJson(path.join(courseDir(m.id), 'course.json'), m);
  return m;
}
export function createCourse(name) {
  const clean = String(name || '').replace(/\s+/g, ' ').trim().slice(0, 80) || 'New course';
  fs.mkdirSync(COURSES, { recursive: true });
  let id = slug(clean);
  for (let n = 2; fs.existsSync(courseDir(id)); n++) id = `${slug(clean)}-${n}`;
  fs.mkdirSync(path.join(courseDir(id), 'files'), { recursive: true });
  return saveCourse({ id, name: clean, created: Date.now(), status: 'new' });
}
export function listCourses() {
  if (!fs.existsSync(COURSES)) return [];
  return fs.readdirSync(COURSES).map(course).filter(Boolean)
    .map((m) => ({ ...m, question: parseMap(readMap(m.id)).question, files: courseFiles(m.id).length }))
    .sort((a, b) => b.updated - a.updated);
}

export const readMap = (id) => { try { return fs.readFileSync(path.join(courseDir(id), 'map.md'), 'utf8'); } catch { return ''; } };
export function writeMap(id, text) {
  const m = course(id);
  if (!m) return false;
  fs.writeFileSync(path.join(courseDir(id), 'map.md'), String(text).trim() + '\n');
  saveCourse(m);
  return true;
}

// ---------------------------------------------------------------- the map, read for the interface
// The map is prose for the tutor and the learner; the interface needs three things out of it: the title, the
// question, and the parts with their state. "- [x]" is done, "- [>]" is where we are, "- [ ]" is to come.
export function parseMap(text) {
  const out = { title: '', question: '', parts: [] };
  let inParts = false;
  for (const raw of String(text || '').split('\n')) {
    const line = raw.trim();
    if (!out.title && /^#\s+/.test(line)) out.title = line.replace(/^#\s+/, '');
    const q = /^\**\s*question\s*\**\s*:\s*\**\s*(.+)$/i.exec(line); // "Question: …", "**Question:** …"
    if (q && !out.question) out.question = q[1].replace(/\*+$/, '').trim();
    if (/^##\s+/.test(line)) inParts = /^##\s+(parts|stages|this lesson|lesson)\b/i.test(line) && !out.parts.length;
    const p = /^[-*]\s*\[( |x|X|>)\]\s*(.+)$/.exec(line);
    if (p && inParts) out.parts.push({ state: p[1] === ' ' ? 'todo' : p[1] === '>' ? 'now' : 'done', text: p[2].trim() });
  }
  return out;
}

// ---------------------------------------------------------------- files
export function courseFiles(id) {
  const dir = path.join(courseDir(id), 'files');
  if (!safeId(id) || !fs.existsSync(dir)) return [];
  const about = readJson(path.join(courseDir(id), 'files.json'), {});
  return fs.readdirSync(dir).filter((n) => !n.startsWith('.')).sort().map((name) => {
    const p = path.join(dir, name), kind = kindOf(name);
    return { name, path: p, kind, size: fs.statSync(p).size, pages: about[name]?.pages || 0, about: about[name]?.about || '' };
  });
}
// files: [{ name, data (base64) }] -> the names kept, and why any was refused
export function addFiles(id, files) {
  const m = course(id);
  if (!m) return { kept: [], refused: ['no such course'] };
  const dir = path.join(courseDir(id), 'files');
  fs.mkdirSync(dir, { recursive: true });
  const about = readJson(path.join(courseDir(id), 'files.json'), {});
  const kept = [], refused = [];
  for (const f of files || []) {
    const name = safeName(f.name), buf = Buffer.from(String(f.data || ''), 'base64');
    if (!name || !buf.length) { refused.push(`${f.name || 'a file'}: empty`); continue; }
    if (buf.length > FILE_LIMIT) { refused.push(`${name}: over ${FILE_LIMIT / 1e6} MB`); continue; }
    if (kindOf(name) === 'text' && !looksLikeText(buf)) { refused.push(`${name}: not a PDF, an image or text`); continue; }
    fs.writeFileSync(path.join(dir, name), buf);
    about[name] = { pages: kindOf(name) === 'pdf' ? pageCount({ path: path.join(dir, name) }) : 0, about: about[name]?.about || '' };
    kept.push(name);
  }
  writeJson(path.join(courseDir(id), 'files.json'), about);
  if (kept.length) saveCourse(m);
  return { kept, refused };
}
// Taken out of the course, not destroyed: it moves to files/.removed, where the learner can find it again.
export function removeFile(id, name) {
  const from = path.join(courseDir(id), 'files', safeName(name));
  if (!safeId(id) || !fs.existsSync(from)) return false;
  const bin = path.join(courseDir(id), 'files', '.removed');
  fs.mkdirSync(bin, { recursive: true });
  fs.renameSync(from, path.join(bin, `${Date.now()}-${safeName(name)}`));
  return true;
}
// The course files a message names ("the LU slides", "tutorial 3.pdf"): matched on the file's name without its ending.
export function filesNamed(id, text) {
  const said = String(text || '').toLowerCase();
  return courseFiles(id).filter((f) => {
    const stem = f.name.replace(/\.[^.]+$/, '').toLowerCase();
    return stem.length >= 4 && (said.includes(stem) || said.includes(stem.replace(/[-_]+/g, ' ')));
  });
}

// ---------------------------------------------------------------- what a turn is given
// The course as the tutor sees it with every question: its map, and what material there is.
export function courseContext(id) {
  const m = course(id);
  if (!m) return '';
  const map = readMap(id).trim();
  const files = courseFiles(id);
  const list = files.map((f) => `- ${f.name}${f.pages ? ` (${f.pages} pages)` : ''}${f.about ? `: ${f.about}` : ''}`).join('\n');
  return `<course name="${m.name.replace(/"/g, "'")}">\n` +
    (map || '(no map yet: this course has not been planned. Draft one from what you know of the subject, say plainly that it is from standard material, and write it in a ```course block.)') +
    (files.length ? `\n\n<course_files>\n${list}\n(the learner can attach any of these to a question; a file named in a question comes with it)\n</course_files>` : '') +
    '\n</course>';
}

// ---------------------------------------------------------------- planning a course from its files
// One call reads every file and writes the map (and a few lines about each file). The learner reads it and
// changes what they like; the tutor works from it from then on.
export function planBlocks(id) {
  const blocks = [];
  for (const f of courseFiles(id)) {
    blocks.push({ type: 'text', text: `File: ${f.name}${f.pages ? ` (${f.pages} pages)` : ''}` });
    blocks.push(...(f.kind === 'pdf' && f.pages > PDF_PAGES ? [{ type: 'text', text: `<file name="${f.name}">\n${textOf(f)}\n</file>` }] : blocksFor(f)));
  }
  return blocks;
}
export async function planCourse(id, { model = 'opus', effort = 'high', profile = '', log = () => {}, asker = ask } = {}) {
  const m = course(id);
  if (!m) throw new Error('no such course');
  const files = courseFiles(id);
  const system = fs.readFileSync(PLAN_PROMPT, 'utf8').replace('{{PROFILE}}', profile.trim() || '(nothing known yet)');
  const content = [...planBlocks(id), { type: 'text', text: `The course is called "${m.name}". ` +
    (files.length ? 'Read all of the material above, then plan the course.' : 'No material was given: plan it from standard material for a course of this name, and say so in the map.') }];
  saveCourse(Object.assign(m, { status: 'planning', error: undefined }));
  log(`planning ${m.name} (${files.length} files, ${model}/${effort})...`);
  const r = await asker({ system, content, model, effort, why: 'course-plan' });
  const map = r.error ? '' : fence(r.text, 'map');
  if (!map.trim() || !parseMap(map).question) {
    saveCourse(Object.assign(course(id), { status: 'failed', error: r.error || 'the plan came back without a map and its question' }));
    throw new Error(course(id).error);
  }
  fs.writeFileSync(path.join(courseDir(id), 'map.md'), map.trim() + '\n');
  let about = {};
  try { about = JSON.parse(fence(r.text, 'files') || '{}'); } catch {}
  const known = readJson(path.join(courseDir(id), 'files.json'), {});
  for (const f of files) known[f.name] = { pages: f.pages, about: String(about[f.name] || known[f.name]?.about || '').slice(0, 400) };
  writeJson(path.join(courseDir(id), 'files.json'), known);
  saveCourse(Object.assign(course(id), { status: 'planned', planSecs: Math.round(r.secs || 0) }));
  return parseMap(map);
}
