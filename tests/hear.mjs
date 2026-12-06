// A spoken question (chat/hear.mjs): the lesson's words as key terms, the request Inworld is sent, what comes back
// and what is said when it does not, over a stand-in for the network. And that the page has the button, the
// server its route, the app's window its recorder and the bundle its reason for the microphone.
//   node tests/hear.mjs        (make test runs it; nothing is recorded and nothing is sent anywhere)
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { clean, termsOf, encodingOf, request, hear, STT_URL, MODEL, MAX_TERMS, MAX_BYTES } from '../chat/hear.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
let failed = 0;
const check = (name, ok, got) => { if (!ok) failed++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : '  got ' + JSON.stringify(got)}`); };

// ---- key terms: Inworld refuses a whole request for one character it does not allow in one of them
const allowed = /^[\p{L}\p{N} .,'():!?;-]+$/u;
check('a term keeps its letters, digits and the few marks allowed', clean("Bayes' theorem (1763): P, Q; a-b!?") === "Bayes' theorem (1763): P, Q; a-b!?");
check('curly quotes and long dashes become plain ones', clean('Newton’s law — again') === "Newton's law - again", clean('Newton’s law — again'));
check('anything else is taken out', clean('u × v = (−1, −1, 1) & more_#@') === 'u v ( 1, 1, 1) more', clean('u × v = (−1, −1, 1) & more_#@'));
check('a lone letter is no term (it would turn every "you" into "u")', clean('u') === '' && clean(' = ') === '' && clean('x1') === 'x1');
check('a term is short', clean('a'.repeat(200)).length === 60);

const lesson = ['title "Two arrows in space: what flat sheet are they on?"\npart "Mix two arrows, see the sheet"\nschema space\n'
  + 'mark u arrow x=1 y=0 z=1 label="u = (1, 0, 1)"\nmark s plane label="the sheet"\nmark note label label="a very long note that nobody would say as one name"\n'
  + 'Say: "You\'ve got two arrows. Later Poisson comes in, and so does perpendicularity."\ntool "The dot product"\n',
  'part "The arrow straight out"\nmark n arrow label="the normal"\nSay: "The [n]normal is what the cross product gives, as Gram and Schmidt knew."\ntool "The cross product"\n'];
const terms = termsOf(lesson, ['Planes in space']);
check('the chat\'s name comes first', terms[0] === 'Planes in space', terms);
check('then the newest part: its name, its tool, what is drawn in it', terms.indexOf('The arrow straight out') < terms.indexOf('Mix two arrows, see the sheet') && terms.includes('The cross product') && terms.includes('the normal'), terms);
check('a name drawn with its value is the name', !terms.some((t) => t.includes('(1, 0, 1)')), terms);
check('a long caption is not a name', !terms.some((t) => t.startsWith('a very long note')), terms);
check('names of people said mid-sentence, and long words, are terms', ['Poisson', 'Gram', 'Schmidt', 'perpendicularity'].every((t) => terms.includes(t)), terms);
check('a capital that only starts a sentence is not', !terms.includes('Later') && !terms.includes('You') && !terms.includes("You've"), terms);
check('a pointer in a sentence is not a word of it', !terms.some((t) => /\[|\]/.test(t)), terms);
check('every term is one Inworld accepts, each once', terms.every((t) => allowed.test(t)) && new Set(terms.map((t) => t.toLowerCase())).size === terms.length, terms);
check('never more than Inworld takes', termsOf([Array.from({ length: 300 }, (_, i) => `mark m${i} box label="thing number${i}"`).join('\n')]).length === MAX_TERMS && MAX_TERMS <= 100);

// ---- the request
const wav = Buffer.concat([Buffer.from('RIFF\0\0\0\0WAVEfmt '), Buffer.alloc(64)]);
const webm = Buffer.concat([Buffer.from([0x1a, 0x45, 0xdf, 0xa3]), Buffer.alloc(64)]);
check('a WAV, a WebM and an MP4 are recordings; anything else is not', encodingOf(wav) && encodingOf(webm) && encodingOf(Buffer.from('\0\0\0\x20ftypisom....')) && !encodingOf(Buffer.from('hello there, not audio')));
const req = request(wav, ['Poisson']);
check('the request names the model, lets Inworld read the format, and carries the terms and the recording',
  req.transcribeConfig.modelId === MODEL && req.transcribeConfig.audioEncoding === 'AUTO_DETECT' && req.transcribeConfig.language === 'en'
  && req.transcribeConfig.prompts[0] === 'Poisson' && Buffer.from(req.audioData.content, 'base64').equals(wav), req.transcribeConfig);
check('with no terms there is no empty list', !('prompts' in request(wav).transcribeConfig));

// ---- the call, over a stand-in for the network
const net = (answer) => { const calls = []; const ask = async (url, init) => { calls.push({ url, init }); return answer(); }; ask.calls = calls; return ask; };
const says = (status, data) => () => ({ status, ok: status >= 200 && status < 300, json: async () => data });
{
  const ask = net(says(200, { transcription: { transcript: '  what is  the cross product\n' } }));
  const got = await hear(wav, { key: 'KEY', terms: ['cross product'], ask });
  check('what was heard comes back as one tidy line', got.text === 'what is the cross product', got);
  const { url, init } = ask.calls[0];
  check('it is asked of Inworld on the voice\'s key', url === STT_URL && init.method === 'POST' && init.headers.Authorization === 'Basic KEY' && JSON.parse(init.body).transcribeConfig.prompts[0] === 'cross product', init.headers);
}
{
  const ask = net(says(200, {}));
  check('with no key nothing is sent, and the learner is told where the key goes', (await hear(wav, { key: '', ask })).why === 'no-key' && ask.calls.length === 0);
  check('an empty recording is nothing heard, and nothing is sent', (await hear(Buffer.alloc(0), { key: 'KEY', ask })).text === '' && ask.calls.length === 0);
  check('nor is something that is no recording', !!(await hear(Buffer.from('not audio at all'), { key: 'KEY', ask })).error && ask.calls.length === 0);
  check('nor one too long for a request', !!(await hear(Buffer.concat([wav, Buffer.alloc(MAX_BYTES)]), { key: 'KEY', ask })).error && ask.calls.length === 0);
  check('silence is heard as nothing', (await hear(wav, { key: 'KEY', ask })).text === '');
}
check('a key Inworld refuses is said to be the key', /voice key/.test((await hear(wav, { key: 'KEY', ask: net(says(401, {})) })).error));
check('any other refusal says so, with its number', /429/.test((await hear(wav, { key: 'KEY', ask: net(says(429, {})) })).error));
check('offline, it says so', /online/.test((await hear(wav, { key: 'KEY', ask: async () => { throw new Error('no network'); } })).error));
check('an answer that is not JSON is an error, not a crash', !!(await hear(wav, { key: 'KEY', ask: net(() => ({ status: 200, ok: true, json: async () => { throw new Error('bad'); } })) })).error);

// ---- the wiring
const page = fs.readFileSync(path.join(root, 'chat/index.html'), 'utf8');
const server = fs.readFileSync(path.join(root, 'chat/server.mjs'), 'utf8');
const shell = fs.readFileSync(path.join(root, 'app/shell.mm'), 'utf8');
check('the page has the button, with its icon', /id="mic"[^>]*><i data-ic="mic">/.test(page) && fs.existsSync(path.join(root, 'chat/icons/mic.svg')));
check('it sends the recording to the server and puts the words in the box', /fetch\('\/api\/hear'/.test(page) && /input\.value = .*heard\.text/.test(page));
check('the lesson stops while the learner speaks, and goes on if nothing was asked', /do: 'pause'/.test(page.slice(page.indexOf('function micListening'))) && /mic\.paused[^\n]*do: 'play'/.test(page));
check('in the app the window records, and tells the page', /messageHandlers\.mic\.postMessage\(\{ do: 'start' \}\)/.test(page) && /window\.tutorMic = /.test(page)
  && /addScriptMessageHandler:gShell name:@"mic"/.test(shell) && /AVAudioRecorder/.test(shell) && /window\.tutorMic/.test(shell));
check('the server has the route, for this page only, before a body is read as JSON', /url\.pathname === '\/api\/hear'/.test(server)
  && server.indexOf("'/api/hear'") < server.indexOf('const b = await body(req);') && /ownPage\(req\)[^\n]*\n[^\n]*bytes\(req, MAX_BYTES\)/.test(server.slice(server.indexOf("'/api/hear'"))));
check('the bundle says why it wants the microphone, and an app installed before is given the line',
  /NSMicrophoneUsageDescription/.test(fs.readFileSync(path.join(root, 'app/Info.plist'), 'utf8')) && /NSMicrophoneUsageDescription/.test(fs.readFileSync(path.join(root, 'app/install.sh'), 'utf8'))
  && /objectForInfoDictionaryKey:@"NSMicrophoneUsageDescription"/.test(shell));
check('the app is built with the framework that records', /-framework AVFoundation/.test(fs.readFileSync(path.join(root, 'Makefile'), 'utf8')));

console.log(failed ? `\n${failed} FAILED` : '\nhear: all ok');
process.exit(failed ? 1 : 0);
