// The player's bar (chat/player.mjs): the lesson's parts and their spoken lines, where the stage is among them,
// and what each press means. No stage, no Claude.
//   node tests/player.mjs
import fs from 'node:fs';
import vm from 'node:vm';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';
import { sayCount, partName, partTools, partAnswers, lessonParts, lessonTitle, placeOf, lineOn, press, spokenText, bornPlace } from '../chat/player.mjs';
import { SPEEDS } from '../chat/settings.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok || got === undefined ? '' : '  got ' + JSON.stringify(got)}`); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

const one = 'scene "The rule"\ntitle "Why does it work?"\nmark a dot v=2\nSay: "First."\nmark a v=5\nSay: "Then |a| it moves."\n';
const two = 'mark b dot v=1\nsay: "A follow-up, with no scene line."\n';
const three = 'scene "Where it bends"\nSay: "One."\nSay: "Two."\n  Say: "Three."\nwith Say: "not a line of its own"\n';
const parts = lessonParts([one, two, three]);

check('a part is an answer: its name is its scene\'s, its length its spoken lines',
  same(parts.map(({ turn, name, says }) => ({ turn, name, says })), [{ turn: 1, name: 'The rule', says: 2 }, { turn: 2, name: '', says: 1 }, { turn: 3, name: 'Where it bends', says: 3 }]), parts);
check('each spoken line is kept as its words: no quotes, no cue marks', same(parts[0].lines, ['First.', 'Then  it moves.']) && same(parts[1].lines, ['A follow-up, with no scene line.']) && parts[2].lines.length === 3 && parts[2].lines[2] === 'Three.', parts.map((x) => x.lines));
check('and no pointers, at a thing, a cell of a grid or a part of a formula',
  spokenText('Say: "Take [p[0]]one and [M[1][0]]two, so [rules[win]]six wins, and [game]five games."') === 'Take one and two, so six wins, and five games.',
  spokenText('Say: "Take [p[0]]one and [M[1][0]]two, so [rules[win]]six wins, and [game]five games."'));
check('a line that only mentions Say is not one', sayCount('mark a card label="Say: no"\n# Say: no\nsaying nothing\n') === 0);
check('a scene with no name has none', partName('scene\nSay: "x"\n') === '');

// what a lesson says about itself, in its own script: a part's name, the tools it leans on, its question
const told = 'title "How worried should a positive test make me?"\npart "Count who tests positive"   # the chapter\nmark a box\nSay: "One."\n' +
  'Say: "A share is an area: width times height."\ntool "Area as a product"\nSay: "Three."\ntool area as a product\ntool The dot product\n';
check('a part names itself with a part line', partName(told) === 'Count who tests positive', partName(told));
check('which wins over the scene it opens with', partName('scene "Fresh"\npart "The easy version"\n') === 'The easy version');
check('a mark called part, or a word that begins with it, is no name', partName('mark part box\nparticle "x"\nSay: "part of it"\n') === '');
check('a tool comes up at the sentence it was written after, once', same(partTools(told), [{ name: 'Area as a product', say: 1 }, { name: 'The dot product', say: 2 }]), partTools(told));
check('before any sentence: at the part\'s start', same(partTools('tool "Vectors"\nSay: "x"\n'), [{ name: 'Vectors', say: -1 }]));
check('the parts carry their tools', same(lessonParts([told, two]).map((p) => p.tools.length), [2, 0]));
// the answers a learner may tap: written after the question a part ends on
const asked = 'Say: "One."\nanswer "too early"\nSay: "Which way does it tip?"\nanswer "To the left"\nanswer "It stays level"   # the tempting one\nanswer "To the left"\n';
check('a part that ends on a question offers the answers written after it, each once', same(partAnswers(asked), ['To the left', 'It stays level']), partAnswers(asked));
check('an answer written before the last sentence is not one for the end', !partAnswers(asked).includes('too early') && same(partAnswers('answer "x"\nSay: "One."\n'), []));
check('the parts carry their answers', same(lessonParts([told, asked]).map((p) => p.answers.length), [0, 2]));
check('the lesson\'s title is the question on its first stage', lessonTitle([two, told, one]) === 'How worried should a positive test make me?' && lessonTitle([two]) === '', lessonTitle([two, told, one]));

// where the stage is: the engine counts the spoken lines it holds, from 0
check('nothing of the lesson on the stage (a chat just opened): nowhere', placeOf(parts, [], -1) === null);
check('one part on the stage, before its first line', same(placeOf(parts, [3], -1), { turn: 3, say: -1 }));
check('and at its second line', same(placeOf(parts, [3], 1), { turn: 3, say: 1 }));
check('two answers given since the chat was opened: the second one\'s lines come after the first\'s', same(placeOf(parts, [2, 3], 2), { turn: 3, say: 1 }) && same(placeOf(parts, [2, 3], 0), { turn: 2, say: 0 }));
check('more lines on the stage than the parts account for: the last line, not an error', same(placeOf(parts, [1], 7), { turn: 1, say: 1 }));
check('a part being written, not yet among the parts, is skipped', same(placeOf(parts, [3, 4], 1), { turn: 3, say: 1 }));
check('the engine\'s number for a line of a part on the stage', lineOn(parts, [2, 3], 3, 2) === 3 && lineOn(parts, [2, 3], 2, 0) === 0 && lineOn(parts, [3], 3, 0) === 0);
check('a part that is not on the stage has none', lineOn(parts, [3], 1, 0) === -1 && lineOn(parts, [], 3, 0) === -1);
check('a line past a part\'s end is its last', lineOn(parts, [3], 3, 99) === 2);

// what a press means
const at = (turn, say, state = 'playing') => ({ parts, here: { turn, say }, state });
check('pause and play are lines for the stage while it plays', same(press('pause', at(3, 1)), { line: '#!pause' }) && same(press('play', at(3, 1, 'paused')), { line: '#!play' }) && same(press('play', at(3, 1, 'waiting')), { line: '#!play' }));
check('back and forward too', same(press('back', at(3, 1)), { line: '#!back' }) && same(press('forward', at(3, 1)), { line: '#!forward' }));
check('play at the end of a part: the next part that has been made', same(press('play', at(1, 1, 'ended')), { show: 2, say: 0 }));
check('play at the end of the last part: that part again', same(press('play', at(3, 2, 'ended')), { show: 3, say: 0 }));
check('play in a chat just opened: its last part, from the start', same(press('play', { parts, here: null, state: 'ended' }), { show: 3, say: 0 }));
check('back in a chat just opened: the last thing that was said', same(press('back', { parts, here: null, state: 'ended' }), { show: 3, say: 2 }));
check('forward at the end of a part goes on to the next, and at the end of the lesson nowhere', same(press('forward', at(2, 0, 'ended')), { show: 3, say: 0 }) && same(press('forward', at(3, 2, 'ended')), {}));
check('a click on the timeline: that line of that part', same(press('to', at(3, 1), { turn: 1, say: 1 }), { show: 1, say: 1 }));
check('a click past a part\'s end is its last line; a part that is not there is nothing', same(press('to', at(3, 1), { turn: 2, say: 9 }), { show: 2, say: 0 }) && same(press('to', at(3, 1), { turn: 8, say: 0 }), {}));
check('an empty lesson has nothing to press', same(press('play', { parts: [], here: null, state: 'ended' }), {}));
check('a press that is none is nothing', same(press('rewind', at(3, 1)), {}));

// the server counts spoken lines as the engine does: over real scripts, the count here is the engine's
{
  const tutor = path.join(root, 'tutor');
  const scripts = fs.readdirSync(path.join(root, 'scripts')).filter((f) => f.endsWith('.dan')).sort().filter((_, i) => i % 3 === 0);
  const wrong = [];
  for (const f of scripts) {
    const text = fs.readFileSync(path.join(root, 'scripts', f), 'utf8');
    const r = spawnSync(tutor, [path.join(root, 'scripts', f), '--layout-report', '-'], { encoding: 'utf8', cwd: root });
    let engine = -1;
    try { engine = JSON.parse(r.stdout).timeline.filter((l) => /^\S+ say /.test(l)).length; } catch { /* reported below */ }
    if (engine !== sayCount(text)) wrong.push({ f, engine, here: sayCount(text) });
  }
  check(`spoken lines are counted as the engine counts them (${scripts.length} scripts)`, scripts.length >= 10 && !wrong.length, wrong);
}

// the page has the bar, and each of its buttons a press the server knows
{
  const page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8');
  const server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8');
  // (a slip there leaves a window with nothing in it, and no test of a function would say so)
  const parses = (() => { try { new vm.Script([...page.matchAll(/<script>([\s\S]*?)<\/script>/g)].map((m) => m[1]).join('\n')); return true; } catch (e) { return String(e.message); } })();
  check('the page\'s script is one a browser can read', parses === true, parses);
  const pressed = [...page.matchAll(/press\('(\w+)'/g)].map((m) => m[1]);
  check('the page has back, play or pause, forward and a timeline', ['back', 'play', 'pause', 'forward', 'to'].every((w) => pressed.includes(w)), pressed);
  // ('leave' is the way back from a side explanation: chat/aside.mjs, tests/aside.mjs)
  check('and every press it sends is one the player knows', pressed.length > 0 && pressed.every((w) => w === 'leave' || Object.keys(press(w, at(3, 1), { turn: 1, say: 0 })).length > 0), pressed);
  check('the server has the route, and tells the page where the lesson is', server.includes("url.pathname === '/api/player'") && server.includes("t: 'place'"));
  check('over the timeline the bar says the part and the sentence, and no tick is left to a browser tooltip',
    page.includes('id="peek"') && /onmousemove/.test(page) && !/class="tick[^>]*title=/.test(page));
  check('no icon in the header is without its word', !/<button class="ib" id="(video|save|talkBtn)"/.test(page));
  // the speed: a button in the bar as a video player has one, not a menu in Settings (the user, 2026-12-05)
  const speeds = JSON.parse((page.match(/const SPEEDS = (\[[^\]]*\])/) || [])[1] || '[]');
  check('the bar has the speed, with the speeds the server takes', page.includes('id="pSpeed"') && page.includes('id="speedRow"') && speeds.join() === SPEEDS.join(), speeds);
  check('a speed chosen is sent, kept, told to the stage and to every page', page.includes("post('/api/speed'") && server.includes("url.pathname === '/api/speed'") &&
    server.includes("stageSend('#!speed ' + speed)") && server.includes("broadcast({ t: 'speed', speed })") && page.includes("e.t === 'speed'"));
  check('a stage is told the speed as it starts, and a video is made at its own', /function attachStage[\s\S]*?stageSend\('#!speed ' \+ speed\)/.test(server) &&
    /'--stdin', \.\.\.stageArgs\(\), \.\.\.\(speed !== 1/.test(server) && !/const (voiceArgs|stageArgs)[^\n]*speed/.test(server));
  check('the keys are a video player\'s: Shift+. faster, Shift+, slower', /k === '>' \|\| k === '<'/.test(page));
  check('Settings no longer has a speed', !page.includes('id="speed"') && !/api\/voice', \{ speed/.test(page));
}

// ---- a thing clicked on the stage (2026-12-06): where it was introduced, and the page and the server have the click
{
  const one = 'title "q"\nmark a box label="A"\nSay: "one"\nmark b box\nSay: "two |x|cue"\n@x mark c dot game\nwith mark d dot game\nSay: "three"\nlink ab a -> b\n';
  const is = (got, turn, say) => !!got && got.turn === turn && got.say === say;
  check('a thing made before a sentence came with that sentence', is(bornPlace([one], 'a'), 1, 0) && is(bornPlace([one], 'b'), 1, 1));
  check('one made on a cue came with the sentence that says the cue, and a `with` line goes with its line', is(bornPlace([one], 'c'), 1, 1) && is(bornPlace([one], 'd'), 1, 1));
  check('one made after the last sentence belongs to that sentence', is(bornPlace([one], 'ab'), 1, 2));
  check('a cell or a part is its thing\'s, a kind is its first thing\'s', is(bornPlace([one], 'a[2]'), 1, 0) && is(bornPlace([one], 'game'), 1, 1));
  check('it is found in the part that made it, and a later `mark` of it is not its birth', is(bornPlace(['mark q box\nSay: "zero"\n', one + 'mark q box label="again"\n'], 'q'), 1, 0) && is(bornPlace(['mark q box\n', one], 'b'), 2, 1));
  check('a thing no part makes has no such sentence', bornPlace([one], 'zz') === null && bornPlace([one], '') === null && bornPlace(['mark a box\n'], 'a') === null);
  check('an id is taken as it is written, never as a pattern', bornPlace([one], 'a.') === null && bornPlace(['mark a.b box\nSay: "x"\n'], 'a.b')?.say === 0);

  const page = fs.readFileSync(path.join(root, 'chat', 'index.html'), 'utf8'), server = fs.readFileSync(path.join(root, 'chat', 'server.mjs'), 'utf8');
  const engine = fs.readFileSync(path.join(root, 'markup', 'touch.cpp'), 'utf8') + fs.readFileSync(path.join(root, 'main.cpp'), 'utf8');
  const shell = fs.readFileSync(path.join(root, 'app', 'shell.mm'), 'utf8');
  check('in the app the keyboard is the page\'s: the window takes it back from the stage, and the stage opens no typing bar',
    shell.includes('if (gWeb && gWin.firstResponder == gStage) [gWin makeFirstResponder:gWeb];') && /\} else if \(app\) \{\s*while \(GetCharPressed\(\)\) \{\}/.test(engine));
  check('the stage says which thing was clicked, and the server keeps it with the sentence that introduced it',
    engine.includes('emit("touch {\\"ref\\":"') && server.includes("kind === 'touch'") && server.includes('bornPlace(partTexts(), thing.ref)') && server.includes("broadcast({ t: 'touch', thing: touched })"));
  check('the page shows it in the question box, and lets go of it with its button or Escape',
    page.includes('id="about"') && page.includes("e.t === 'touch'") && page.includes("post('/api/touch', { do: 'clear' })") && /e\.key === 'Escape' && info\.touch/.test(page));
  check('"Where did this come from?" plays the sentence that brought it, only when that is known',
    page.includes('id="origin"') && page.includes("$('#origin').hidden = !thing?.born") && page.includes("post('/api/touch', { do: 'origin' })") && /b\.do === 'origin' && touched\?\.born/.test(server));
  check('the server has the route, tells the stage to let go, and a page that loads is told what is held',
    server.includes("url.pathname === '/api/touch'") && server.includes("stageSend('#!touch clear')") && server.includes('touch: touched,'));
  check('a click asks only where a lesson is: the stage is told with each load, and an opening turns it off',
    /else spawnStage\(\);\n  stageSend\('#!touch on'\);/.test(server) && /lastOpening = o\.name; stageSend\('#!touch off'\);/.test(server) && engine.includes('eng.touchLine(l)'));
}

process.exit(failed ? 1 : 0);
