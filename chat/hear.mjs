// The learner speaks a question. One recording goes to Inworld's speech-to-text, on the key the voice already
// uses, with the lesson's own words as key terms; what was heard goes into the question box, to be read before it
// is sent. Nothing listens until the button is pressed, and nothing is kept: the recording is in memory only.
import { titleOf, partName, partTools, spokenText } from './player.mjs';
import { COMPUTER } from './system.mjs';

export const STT_URL = 'https://api.inworld.ai/stt/v1/transcribe';
export const MODEL = 'inworld/inworld-stt-1';
export const MAX_BYTES = 11 * 1024 * 1024; // a request holds 16 MiB and base64 adds a third
export const MAX_TERMS = 80;               // Inworld takes 100

// A key term as Inworld accepts one: letters, digits, spaces and . , ' ( ) : ! ? ; - only. One other character
// in one term and the whole request is refused, so everything else is taken out here.
export function clean(term) {
  const t = String(term ?? '').replace(/[‘’]/g, "'").replace(/[‐-―]/g, '-')
    .replace(/[^\p{L}\p{N} .,'():!?;-]/gu, ' ').replace(/\s+/g, ' ').trim().slice(0, 60).trim();
  return /[\p{L}\p{N}]{2}/u.test(t) ? t : ''; // a lone letter biases every "you" toward "u"
}

// The words this lesson is in: its question, its parts' names, the tools it leans on, the names drawn on the
// stage, and from what is said the names of people and the long words (the ones a recogniser gets wrong:
// "Poisson", "eigenvector"). The newest part first, since that is what a question is most likely about.
export function termsOf(parts, extra = []) {
  const seen = new Set(), out = [];
  const add = (t) => { const c = clean(t), k = c.toLowerCase(); if (c && !seen.has(k)) { seen.add(k); out.push(c); } };
  extra.forEach(add);
  for (const text of [...parts].reverse()) {
    add(titleOf(text));
    add(partName(text));
    for (const t of partTools(text)) add(t.name);
    for (const m of text.matchAll(/\blabel="([^"{}\\]{2,40})"/g)) if (m[1].trim().split(/\s+/).length <= 4) add(m[1].replace(/\s*[=:].*$/, ''));
    for (const line of text.split('\n').filter((l) => /^\s*say[: ]/i.test(l))) {
      const words = spokenText(line).replace(/\[[^\]]*\]|\{[^}]*\}/g, ' ').split(/\s+/);
      words.forEach((w, i) => {
        const bare = w.replace(/^[^\p{L}]+|[^\p{L}]+$/gu, '');
        const starts = i === 0 || /[.?!]["')]*$/.test(words[i - 1]); // a capital there is only a sentence starting
        if (bare.length >= 9 || (bare.length >= 4 && !starts && /^\p{Lu}\p{Ll}/u.test(bare))) add(bare);
      });
    }
  }
  return out.slice(0, MAX_TERMS);
}

// What a recording is, from its first bytes (the page's own claim is not needed: a browser records WebM or MP4,
// the app a WAV). Inworld reads the rest from the file's header.
export function encodingOf(audio) {
  const head = Buffer.from(audio.subarray(0, 12)).toString('latin1');
  if (head.startsWith('RIFF') || head.startsWith('OggS') || head.startsWith('fLaC') || head.slice(4, 8) === 'ftyp' || audio[0] === 0x1a) return 'AUTO_DETECT';
  return '';
}

export const request = (audio, terms = []) => ({
  transcribeConfig: { modelId: MODEL, audioEncoding: 'AUTO_DETECT', language: 'en', ...(terms.length ? { prompts: terms } : {}) },
  audioData: { content: Buffer.from(audio).toString('base64') },
});

// -> { text } or { error }. `ask` is fetch, or a stand-in for it in tests.
export async function hear(audio, { key, terms = [], ask = fetch } = {}) {
  if (!key) return { error: 'Speaking needs the voice key: paste it in Settings.', why: 'no-key' };
  if (!audio?.length) return { text: '' };
  if (audio.length > MAX_BYTES) return { error: 'That was too long to hear in one go. Say it in under a couple of minutes.' };
  if (!encodingOf(audio)) return { error: 'The recording could not be read.' };
  let res;
  try {
    res = await ask(STT_URL, { method: 'POST', headers: { Authorization: 'Basic ' + key, 'Content-Type': 'application/json' },
      body: JSON.stringify(request(audio, terms)), signal: AbortSignal.timeout(45000) });
  } catch { return { error: `Inworld could not be reached. Is this ${COMPUTER} online?` }; }
  if (res.status === 401 || res.status === 403) return { error: 'Inworld did not accept the voice key. Paste it again in Settings.' };
  if (!res.ok) return { error: `Inworld could not hear that (it answered ${res.status}). Try once more.` };
  let data;
  try { data = await res.json(); } catch { return { error: 'Inworld answered with something that could not be read.' }; }
  return { text: String(data?.transcription?.transcript ?? '').replace(/\s+/g, ' ').trim() };
}
