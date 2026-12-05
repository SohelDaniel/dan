// How often would a prompt cache shared by all chats have been warm? Times only, nothing from a chat is printed.
// Run from the repo's root:  node research_notes/fine-tuning/measure/first-answers.mjs
// For each question: was any question asked or answer given, in any chat, within the hour before it (the life of a
// cache entry on a subscription) or within five minutes (on an API key)? Also the sizes of the prompt's parts.
import fs from 'node:fs';
import path from 'node:path';

const ROOT = process.cwd();
const SESS = path.join(ROOT, 'chat', 'sessions');
const events = []; // { t, chat, role, firstOfChat }
for (const s of fs.existsSync(SESS) ? fs.readdirSync(SESS).sort() : []) {
  const log = path.join(SESS, s, 'messages.jsonl');
  if (!fs.existsSync(log)) continue;
  let asked = 0;
  for (const line of fs.readFileSync(log, 'utf8').split('\n').filter(Boolean)) {
    let m; try { m = JSON.parse(line); } catch { continue; }
    const t = new Date(m.ts).getTime();
    if (!Number.isFinite(t) || (m.role !== 'user' && m.role !== 'assistant')) continue;
    events.push({ t, chat: s, role: m.role, firstOfChat: m.role === 'user' && asked++ === 0 });
  }
}
events.sort((a, b) => a.t - b.t);
const warm = (e, minutes, sameChat) => events.some((o) => o !== e && o.t < e.t && e.t - o.t <= minutes * 60000
  && (sameChat ? o.chat === e.chat : true));
const questions = events.filter((e) => e.role === 'user');
const firsts = questions.filter((e) => e.firstOfChat);
const laters = questions.filter((e) => !e.firstOfChat);
const share = (list, f) => `${list.filter(f).length} of ${list.length}`;
console.log('questions', { all: questions.length, firstOfAChat: firsts.length, later: laters.length });
console.log('a first question with any chat active in the hour before', share(firsts, (e) => warm(e, 60, false)));
console.log('a first question with any chat active in the five minutes before', share(firsts, (e) => warm(e, 5, false)));
console.log('a later question with its own chat active in the hour before', share(laters, (e) => warm(e, 60, true)));
console.log('a later question with its own chat active in the five minutes before', share(laters, (e) => warm(e, 5, true)));

// the prompt's parts, in characters
const read = (f) => fs.readFileSync(path.join(ROOT, f), 'utf8');
const readme = read('README.md');
const lang = readme.slice(readme.indexOf('## The language'), readme.indexOf('## The dictionary'));
const examples = fs.readdirSync(path.join(ROOT, 'chat', 'examples')).filter((f) => f.endsWith('.dan'))
  .reduce((n, f) => n + read(path.join('chat', 'examples', f)).length, 0);
console.log('the prompt, characters', { teachingHabits: read('chat/prompt.md').length, languageReference: lang.length,
  toolbox: read('chat/toolbox.md').length, workedExamples: examples });
