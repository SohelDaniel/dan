// A study, not part of the tutor: the same four sentences asked of Inworld the way the engine asks (one request a
// sentence, the two before as context), in six ways. Writes one WAV a way and a report of what came back
// (the word list with its times, how long each request took). Nothing is played.
import fs from 'node:fs';
import path from 'node:path';

const [repo, outDir, reportFile] = process.argv.slice(2);
const key = fs.readFileSync(path.join(repo, '.inworld_key'), 'utf8').trim();
const RATE = 48000;

const plain = [
  "Here's the easiest version. You step on a scale three times and get seventy, seventy-two and seventy-one.",
  "You only have one weight, so these can't all be right: the scale is a bit off each time. What would you write down?",
  "Most people pick the middle. Let's see what makes that a good answer, and not just a comfortable one.",
  "So when it's one number, the best answer is the one with the smallest total miss, and that turns out to be the plain average.",
];
const steady = '[say in a warm, relaxed, conversational tone, like talking a friend through it] ';
const directed = [
  "[casual and light, at an easy pace] Here's the easiest version. You step on a scale three times and get seventy, seventy-two and seventy-one.",
  "[puzzled, thinking out loud] You only have one weight, so these CAN'T all be right: the scale is a bit off each time. <break time=\"300ms\" /> [curious and inviting] What would you write down?",
  "[matter of fact] Most people pick the middle. [with growing interest] Let's see what makes that a GOOD answer, and not just a comfortable one.",
  "[slower, with quiet satisfaction] So when it's one number, the best answer is the one with the smallest total miss, <break time=\"350ms\" /> and that turns out to be the plain average.",
];
const emphasis = [
  "Here's the easiest version. You step on a scale three times and get seventy, seventy-two and seventy-one.",
  "You only have ONE weight, so these can't all be right: the scale is a bit off each time. <break time=\"300ms\" /> What would you write down?",
  "Most people pick the middle. Let's see what makes that a GOOD answer, and not just a comfortable one.",
  "So when it's one number, the best answer is the one with the smallest total miss, <break time=\"350ms\" /> and that turns out to be the plain average.",
];
const ways = [
  { name: '1 as today', text: plain },
  { name: '2 one steady direction', text: plain.map((t) => steady + t) },
  { name: '3 directed sentence by sentence', text: directed },
  { name: '4 capitals and pauses only', text: emphasis },
  { name: '5 creative delivery', text: plain, extra: { deliveryMode: 'CREATIVE' } },
  { name: '6 Inworld directs itself', text: plain, reasoning: 'A patient tutor at a whiteboard, explaining an idea to one friend. Informal and warm, never a lecture.' },
];

async function ask(text, context, way) {
  const body = { text, voiceId: 'Tyler', modelId: 'inworld-tts-2',
    audioConfig: { audioEncoding: 'PCM', sampleRateHertz: RATE, speakingRate: 0.95 },
    timestampType: 'WORD', timestampTransportStrategy: 'SYNC', applyTextNormalization: 'ON', enhanceGeneration: true, ...(way.extra || {}) };
  const ctx = {};
  if (context.length) ctx.previousRequests = context.map((t) => ({ text: t }));
  if (way.reasoning) { ctx.reasoning = 'REASONING_ON'; ctx.reasoningContext = way.reasoning; }
  if (Object.keys(ctx).length) body.synthesisContext = ctx;
  const t0 = Date.now();
  const res = await fetch('https://api.inworld.ai/tts/v1/voice:stream', { method: 'POST',
    headers: { Authorization: 'Basic ' + key, 'Content-Type': 'application/json' }, body: JSON.stringify(body) });
  let first = 0, buf = '', error = '', instruction = '';
  const pcm = [], words = [], starts = [], ends = [];
  const line = (l) => {
    if (!l.trim()) return;
    let j; try { j = JSON.parse(l); } catch { return; }
    if (j.error) { error = j.error.message || JSON.stringify(j.error); return; }
    const r = j.result || j;
    if (r.audioContent) { if (!first) first = Date.now() - t0; pcm.push(Buffer.from(r.audioContent, 'base64')); }
    if (r.reasoningInstruction) instruction = r.reasoningInstruction;
    const wa = r.timestampInfo?.wordAlignment;
    if (wa) (wa.words || []).forEach((w, i) => { words.push(w); starts.push(wa.wordStartTimeSeconds?.[i]); ends.push(wa.wordEndTimeSeconds?.[i]); });
  };
  for await (const chunk of res.body) { buf += Buffer.from(chunk).toString('utf8'); let at; while ((at = buf.indexOf('\n')) >= 0) { line(buf.slice(0, at)); buf = buf.slice(at + 1); } }
  line(buf);
  if (!res.ok && !error) error = 'HTTP ' + res.status;
  const audio = Buffer.concat(pcm);
  return { text, error, firstMs: first, totalMs: Date.now() - t0, seconds: +(audio.length / 2 / RATE).toFixed(2), instruction, words, starts, ends, audio };
}

const wav = (pcm) => {
  const h = Buffer.alloc(44);
  h.write('RIFF', 0); h.writeUInt32LE(36 + pcm.length, 4); h.write('WAVEfmt ', 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(1, 22);
  h.writeUInt32LE(RATE, 24); h.writeUInt32LE(RATE * 2, 28); h.writeUInt16LE(2, 32); h.writeUInt16LE(16, 34); h.write('data', 36); h.writeUInt32LE(pcm.length, 40);
  return Buffer.concat([h, pcm]);
};

fs.mkdirSync(outDir, { recursive: true });
const report = [];
for (const way of ways) {
  const parts = [], rows = [];
  for (let i = 0; i < way.text.length; i++) {
    const r = await ask(way.text[i], plain.slice(Math.max(0, i - 2), i), way);
    parts.push(r.audio, Buffer.alloc(Math.round(RATE * 0.15) * 2)); // the engine's own 0.15 s between sentences
    const { audio, ...row } = r; rows.push(row);
    console.log(way.name, '|', i + 1, '|', r.error || `${r.seconds}s, first sound ${r.firstMs} ms, all ${r.totalMs} ms` + (r.instruction ? ` | directed: ${r.instruction}` : ''));
  }
  fs.writeFileSync(path.join(outDir, way.name + '.wav'), wav(Buffer.concat(parts)));
  report.push({ way: way.name, rows });
}
fs.writeFileSync(reportFile, JSON.stringify(report, null, 1));
