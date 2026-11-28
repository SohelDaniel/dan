// How a lesson talks, counted: is it said to a person, in words, or read out like a textbook?
//
//   node tools/eval/talk.mjs FILE...     a chat's messages.jsonl, or a scene (.dan / .txt): one row each
//                                        (a scene also shows how much it points as it talks: pointStats)
//
// The counts are crude on purpose (regular expressions over the spoken sentences), and the same crude count is
// applied to everything compared. Measured 2026-11-28: a tutor lesson read symbols or equations aloud in 36% of its
// sentences, the first in sentence 2; the narration of 3Blue1Brown's Bayes lesson in 1%, the first in sentence 77.
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

// the Say lines of a scene, or the spoken lines of a chat's transcript, as plain sentences
export function spokenOf(file) {
  const text = fs.readFileSync(file, 'utf8');
  if (file.endsWith('.jsonl')) return text.split('\n').filter(Boolean).flatMap((l) => { try { const m = JSON.parse(l); return m.role === 'assistant' ? m.spoken || [] : []; } catch { return []; } });
  return text.split('\n').filter((l) => l.trim().startsWith('Say:')).map((l) => l.trim().slice(4).trim().replace(/^"|"$/g, ''));
}
const clean = (l) => l.replace(/\|[^|\s]*\|/g, '').replace(/\[(?:[^\[\]\s]|\[[^\[\]\s]*\])*\](?=[\w{(])/g, '');
export const sentences = (lines) => lines.flatMap((l) => clean(l).split(/(?<=[.?!])\s+(?=[A-Z"'])/)).map((s) => s.trim()).filter(Boolean);

// a sentence that reads a symbol or an equation aloud: "c plus d equals zero", "x squared", "A transpose", a letter beside an operation
const ALGEBRA = /\b(equals|squared|cubed|transpose)\b|\b[a-zA-Z] (plus|minus|times|over) |(plus|minus|times|over) [a-zA-Z]\b(?! [a-z]{3})|\b[A-Z] [a-z]\b(?= (equals|is|plus|minus))/;
const PERSON = /\b(you|your|we|let's|our|us|my|me)\b/gi, I = /\bI\b/g; // "I" only as a capital: "i" is a letter in algebra
const CONTRACTION = /\b\w+'(s|re|ve|d|ll|t|m)\b/g;

export function talkStats(lines) {
  const S = sentences(lines), words = S.join(' ').split(/\s+/).filter(Boolean).length || 1; // (|| 1: nothing said divides by one)
  const algebra = S.map((s, i) => (ALGEBRA.test(s) ? i : -1)).filter((i) => i >= 0);
  const text = S.join(' '), count = (re) => (text.match(re) || []).length, per100 = (n) => +(100 * n / words).toFixed(1);
  return { sentences: S.length, words, wordsPerSentence: +(words / (S.length || 1)).toFixed(1),
    algebraShare: +(100 * algebra.length / (S.length || 1)).toFixed(0), firstAlgebra: algebra.length ? algebra[0] + 1 : null,
    person: per100(count(PERSON) + count(I)), contractions: per100(count(CONTRACTION)), questions: +(100 * S.filter((s) => s.endsWith('?')).length / (S.length || 1)).toFixed(0) };
}

// Does it point as it talks? Counted per sentence of a scene (a chat's transcript has no pointers left in it). A
// pointer is `[id]` glued to a word, or a value read off the stage (`{expr}`); a pointing word ("this", "here") is
// one that only means something with a finger on the thing. Pointing done by a cued line is not seen here.
const POINTER = /\[(?:[^\[\]\s]|\[[^\[\]\s]*\])*\](?=[\w{("'])|\{[^}\s][^}]*\}/, PART = /\[[^\[\]\s]+(?:\[[^\[\]\s]*\])+\](?=[\w{("'])/;
const THIS = /\b(this|these|those)\b|\bhere\b(?!'s| is| are| we)/i; // not "here's the game": that points at nothing
const rawSentences = (lines) => lines.flatMap((l) => l.replace(/\|[^|\s]*\|/g, '').split(/(?<=[.?!])\s+(?=[A-Z"'\[{])/)).map((s) => s.trim()).filter(Boolean);
export function pointStats(lines) {
  const S = rawSentences(lines), pointed = S.filter((s) => POINTER.test(s)), said = S.filter((s) => THIS.test(clean(s)));
  const share = (n, of) => +(100 * n / (of || 1)).toFixed(0);
  return { sentences: S.length, pointShare: share(pointed.length, S.length), partShare: share(pointed.filter((s) => PART.test(s)).length, pointed.length),
    thisSaid: said.length, thisBare: said.filter((s) => !POINTER.test(s)).length };
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const pad = (v, n) => String(v ?? '-').padEnd(n);
  console.log(pad('', 34), pad('sent.', 6), pad('words', 6), pad('reads algebra', 14), pad('first at', 9), pad('you/we/I', 9), pad("it's/don't", 11), pad('questions', 10), pad('points', 7), pad('at a part', 10), '"this" unpointed');
  for (const f of process.argv.slice(2)) {
    const t = talkStats(spokenOf(f)), pt = f.endsWith('.jsonl') ? null : pointStats(spokenOf(f));
    console.log(pad(f.split('/').slice(-3).join('/').slice(-33), 34), pad(t.sentences, 6), pad(t.words, 6), pad(t.algebraShare + '%', 14), pad(t.firstAlgebra ? 'sent. ' + t.firstAlgebra : 'never', 9),
      pad(t.person + ' /100', 9), pad(t.contractions + ' /100', 11), pad(t.questions + '%', 10),
      pad(pt ? pt.pointShare + '%' : '-', 7), pad(pt ? pt.partShare + '%' : '-', 10), pt ? `${pt.thisBare} of ${pt.thisSaid}` : '-');
  }
}
