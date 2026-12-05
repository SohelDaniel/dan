// Courses (chat/courses.mjs) and the theme (chat/theme.mjs), without Claude: the store, the map as the interface
// reads it, files, what a turn is given, and planning over a stub of the call.
//   node tests/courses.mjs        (make test runs it)
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'courses-test-'));
process.env.TUTOR_COURSES = path.join(scratch, 'courses');
const c = await import('../chat/courses.mjs');
const { readTheme, shellVars } = await import('../chat/theme.mjs');

let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };
const b64 = (s) => Buffer.from(s).toString('base64');

// the store
const prob = c.createCourse('  Probability   (M) ');
check('a course gets a folder and an id from its name', prob.id === 'probability-m' && fs.existsSync(path.join(c.courseDir(prob.id), 'files')), prob);
const twin = c.createCourse('Probability (M)');
check('a second course of the same name gets its own id', twin.id === 'probability-m-2', twin);
check('an id that could leave the folder is no course', c.course('../probability-m') === null && c.course('') === null);
check('courses are listed, newest first', c.listCourses().map((x) => x.id).join() === 'probability-m-2,probability-m', c.listCourses().map((x) => x.id));

// the map
const MAP = `# Probability

**Question:** How likely is this, given what I know?

Who needs it: anyone deciding under uncertainty.

## Under it
1. What is the space of things that can happen?
2. How does information change it?

## Parts
- [x] 0. The lens: probability as area in a unit square (chapters: 1)
- [>] 1. Conditioning: what information does (chapters: 2, 3)
- [ ] 2. Random variables: a number on every outcome (chapters: 4-6)

## Pictures
- probability: area in a unit square

## Side topics and gaps
- [ ] this box is not a part
`;
const m = c.parseMap(MAP);
check('the map gives its title and its question', m.title === 'Probability' && m.question === 'How likely is this, given what I know?', m);
check('and its parts with their state, from the Parts section only', m.parts.length === 3 && m.parts.map((p) => p.state).join() === 'done,now,todo', m.parts);
check('a chat\'s map lists its parts under "This lesson"', c.parseMap('Question: Why flip the condition?\n\n## This lesson\n- [x] the puzzle\n- [ ] the square\n').parts.length === 2);
check('an empty map is empty, not an error', c.parseMap('').parts.length === 0 && c.parseMap(undefined).question === '');
check('writing a map keeps it and updates the course', c.writeMap(prob.id, MAP) && c.readMap(prob.id).startsWith('# Probability') && c.listCourses()[0].id === prob.id);
check('the list carries the question', c.listCourses()[0].question === m.question, c.listCourses()[0]);

// files
const added = c.addFiles(prob.id, [{ name: 'Bayes notes.md', data: b64('# Bayes\nP(A|B) flips.') }, { name: '../../escape.txt', data: b64('x') },
  { name: 'blob.bin', data: Buffer.from([0, 1, 2, 3, 0]).toString('base64') }, { name: 'empty.txt', data: '' }]);
check('text files are kept, by their own name', added.kept.includes('Bayes notes.md'), added);
check('a name cannot leave the course', added.kept.includes('escape.txt') && !fs.existsSync(path.join(scratch, 'escape.txt')), added);
check('a binary that is no PDF or image is refused, and an empty file', added.refused.length === 2, added.refused);
check('the course lists its files', c.courseFiles(prob.id).map((f) => f.name).join() === 'Bayes notes.md,escape.txt', c.courseFiles(prob.id));
check('a file named in a question is found', c.filesNamed(prob.id, 'walk me through the bayes notes please').map((f) => f.name).join() === 'Bayes notes.md');
check('and one that is not named is not', c.filesNamed(prob.id, 'what is a pivot?').length === 0);
check('a removed file leaves the list but is not destroyed', c.removeFile(prob.id, 'escape.txt') && c.courseFiles(prob.id).length === 1 &&
  fs.readdirSync(path.join(c.courseDir(prob.id), 'files', '.removed')).length === 1);

// what a turn is given
const ctx = c.courseContext(prob.id);
check('a turn is given the map and the files', ctx.includes('<course name="Probability (M)">') && ctx.includes('Question:** How likely') && ctx.includes('- Bayes notes.md'), ctx);
check('a course with no map says so, and asks for one', c.courseContext(twin.id).includes('no map yet'), c.courseContext(twin.id));

// planning, over a stub of the call
let asked = null;
const reply = '```map\n' + MAP + '```\n```files\n{ "Bayes notes.md": "Bayes in two lines." }\n```';
const planned = await c.planCourse(prob.id, { profile: 'likes pictures', asker: async (q) => { asked = q; return { text: reply, secs: 1 }; } });
check('planning sends every file and the learner profile', asked.content.some((b) => b.text?.includes('Bayes notes.md')) && asked.system.includes('likes pictures'), asked?.content?.map((b) => b.type));
check('and keeps the map and what each file holds', planned.parts.length === 3 && c.course(prob.id).status === 'planned' && c.courseFiles(prob.id)[0].about === 'Bayes in two lines.', c.courseFiles(prob.id));
let threw = false;
try { await c.planCourse(twin.id, { asker: async () => ({ text: 'no blocks here', secs: 1 }) }); } catch { threw = true; }
check('a reply without a map and its question fails, and leaves no map', threw && c.course(twin.id).status === 'failed' && c.readMap(twin.id) === '', c.course(twin.id));

// the theme
check('shell-style lines are read, comments skipped', JSON.stringify(shellVars('BG="#05182e"  # page\n# ACCENT="#000000"\nFONT=\'Mono\'\n')) === '{"BG":"#05182e","FONT":"Mono"}', shellVars('BG="#05182e"  # page\n'));
const rice = path.join(scratch, 'rice');
fs.mkdirSync(path.join(rice, 'themes'), { recursive: true });
fs.writeFileSync(path.join(rice, 'current'), 'night\n');
fs.writeFileSync(path.join(rice, 'themes', 'night.theme'), 'BG="#05182e"\nFG="#f6dcac"\nACCENT="#faa968"\nLINE="#2a6b78"\n');
fs.writeFileSync(path.join(rice, 'rice.conf'), 'FONT="JetBrainsMono Nerd Font"\n');
const t = readTheme(rice);
check('the desktop\'s theme is worn when there is one', t.name === 'night' && t.accent === '#faa968' && t.font === 'JetBrainsMono Nerd Font' && t.raised === '#05182e', t);
check('and the stage\'s own colours when there is none', readTheme(path.join(scratch, 'nothing')).name === 'stage');
fs.writeFileSync(path.join(rice, 'themes', 'night.theme'), 'BG="navy"\nFG="#f6dcac"\nACCENT="#faa968"\n');
check('a theme that is not colours is not worn', readTheme(rice).name === 'stage');

// ---- a Mac without Claude Code: the call says what to do, and nothing dies (a friend's first run)
{
  const { spawnSync } = await import('node:child_process');
  const call = "import('./chat/lecture/claude.mjs').then(async (m) => { const r = await m.ask({ content: [{ type: 'text', text: 'x' }] }); console.log(r.error); })";
  const r = spawnSync(process.execPath, ['-e', call], { cwd: path.resolve(path.dirname(new URL(import.meta.url).pathname), '..'), env: { PATH: '/nonexistent' }, encoding: 'utf8' });
  check('with no Claude Code on the path, a call answers with how to install it, and does not crash', r.status === 0 && /Claude Code was not found/.test(r.stdout), r.stdout + r.stderr);
}

// ---- the voice key pasted in Settings (chat/voice-key.mjs), with Inworld's answer stubbed
{
  const { saveVoiceKey, readVoiceKey } = await import('../chat/voice-key.mjs');
  const keyFile = path.join(scratch, 'voice.key'), yes = async () => true, no = async () => false, offline = async () => null;
  const was = process.env.INWORLD_API_KEY;
  delete process.env.INWORLD_API_KEY;
  let r = await saveVoiceKey(keyFile, '   ', yes);
  check('nothing pasted is not a key, and nothing is written', !!r.error && !fs.existsSync(keyFile), r);
  r = await saveVoiceKey(keyFile, 'two words', yes);
  check('nor is text with a space in it', !!r.error && !fs.existsSync(keyFile), r);
  r = await saveVoiceKey(keyFile, 'dGVzdDp3cm9uZw==', no);
  check('a key Inworld refuses is not kept, and the answer says so', /did not accept/.test(r.error || '') && !fs.existsSync(keyFile), r);
  r = await saveVoiceKey(keyFile, '  Basic dGVzdDpvbmU=  ', yes);
  check('a key it takes is saved, trimmed, without the word Basic', r.ok && r.checked && readVoiceKey(keyFile) === 'dGVzdDpvbmU=', [r, readVoiceKey(keyFile)]);
  check('and only this user can read the file', (fs.statSync(keyFile).mode & 0o777) === 0o600, (fs.statSync(keyFile).mode & 0o777).toString(8));
  r = await saveVoiceKey(keyFile, 'dGVzdDp0d28=', offline);
  check('offline, a key is kept and said to be unchecked', r.ok && r.checked === false && readVoiceKey(keyFile) === 'dGVzdDp0d28=', r);
  check('a missing file is no key, not an error', readVoiceKey(path.join(scratch, 'none')) === '');
  if (was !== undefined) process.env.INWORLD_API_KEY = was;
}

// ---- what is chosen in Settings is kept when it is chosen (chat/settings.mjs), and the model is not among it:
// one tutor, Opus with long thinking (a friend's first lessons ran on a model nobody had tuned, because Settings
// offered it and a new install started on it)
{
  const { choices, readSettings, writeSettings, modelOf } = await import('../chat/settings.mjs');
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  const none = (name, def) => def, flags = (given) => (name, def) => given[name] ?? def;
  check('a new install starts on Opus with long thinking', same(modelOf({}, none), { model: 'opus', effort: 'high' }), modelOf({}, none));
  check('a model chosen in Settings before is not read any more', same(modelOf({ model: 'sonnet', effort: 'medium' }, none), { model: 'opus', effort: 'high' }), modelOf({ model: 'sonnet', effort: 'medium' }, none));
  check('the developer\'s own, written in the file, is', same(modelOf({ developer: { model: 'sonnet', effort: 'low' } }, none), { model: 'sonnet', effort: 'low' }));
  check('and a flag wins over it', same(modelOf({ developer: { model: 'sonnet' } }, flags({ '--model': 'fable', '--effort': 'max' })), { model: 'fable', effort: 'max' }));
  check('a thinking level that is none is the built-in one', modelOf({}, flags({ '--effort': 'forever' })).effort === 'high');
  check('a request cannot change the model', same(choices({ model: 'sonnet', effort: 'low' }), {}), choices({ model: 'sonnet', effort: 'low' }));
  check('what means nothing changes nothing', same(choices({ model: '', effort: 'forever', on: 'yes', voice: 7, speed: 9 }), {}) && same(choices(undefined), {}), choices({ model: '', effort: 'forever', on: 'yes', voice: 7, speed: 9 }));
  check('the voice turned off is a choice, and so is its speed', same(choices({ on: false, speed: '0.95' }), { mute: true, speed: 0.95 }) && choices({ on: true }).mute === false, choices({ on: false, speed: '0.95' }));
  const kept = path.join(scratch, 'settings.json');
  check('no settings file is no choices yet, not an error', same(readSettings(kept), {}));
  writeSettings(kept, { voice: 'Tyler', speed: 0.95, mute: true });
  check('and what was written is what the next start reads', same(readSettings(kept), { voice: 'Tyler', speed: 0.95, mute: true }), readSettings(kept));
  // the page: each thing to choose in the Settings dialog has a line that sends it as it changes
  const root = path.resolve(path.dirname(new URL(import.meta.url).pathname), '..');
  const page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8');
  const dialog = (/<dialog id="setDlg">([\s\S]*?)<\/dialog>/.exec(page) || [])[1] || '';
  const toChoose = [...dialog.matchAll(/<(?:select|input type="checkbox") id="(\w+)"/g)].map((m) => m[1]);
  const unsent = toChoose.filter((id) => !page.includes(`$('#${id}').onchange =`));
  check('every choice in Settings is sent when it is made, not with the next question', toChoose.length >= 3 && !unsent.length, { toChoose, unsent });
  check('the model and how long it thinks are not among them', !toChoose.includes('model') && !toChoose.includes('effort') && !/model:|effort:/.test(page.match(/post\('\/api\/send'[^\n]*/)?.[0] || ''), toChoose);
  const server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8');
  const routes = [...page.matchAll(/onchange = [^\n]*?post\('(\/api\/\w+)'/g)].map((m) => m[1]);
  check('and the server has the place each is sent to', routes.length >= 3 && routes.every((r) => server.includes(`url.pathname === '${r}'`)), routes);
}

fs.rmSync(scratch, { recursive: true, force: true });
process.exit(failed ? 1 : 0);
