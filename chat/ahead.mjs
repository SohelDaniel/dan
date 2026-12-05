// The next part, made ahead. The wait between "Continue" and the first word was a median 46 seconds, nearly all of
// it the tutor thinking. So while the learner listens to a part, a fork of the chat's conversation (claude.mjs)
// is asked for the next one; when they go on, it plays at once and the chat carries on in the fork's
// conversation. If they say something else instead, it is thrown away and the question is asked as before.
//
// It is paid for whether or not it is played, so a guard holds it back: when the week's meter is high, and when
// too much of what was made lately was thrown away. `tutor usage` and Settings show both numbers.
//
// Pure: the server starts the fork and plays what it wrote (`makeAhead`, `runTurn` in server.mjs).

import { outcomes, windowName } from './usage.mjs';

export const GO_ON = 'Continue.';
export const METER_HIGH = 0.8; // of any of the meter's windows: above it nothing is made ahead
const WASTE = { days: 7, least: 6, share: 0.6 }; // of the parts made in these days, when this many are known, this share thrown away stops it

// Is a next part coming? The same rule as the page's Continue: a lesson with a part begun and a part still to do.
export const nextWanted = (parts) => parts.some((p) => p.state !== 'done') && parts.some((p) => p.state === 'done' || p.state === 'now');

// What the fork is told after the context a "Continue." would carry. With answers to tap, the part has to be
// right whichever the learner picks.
export const aheadNote = (answers = []) => (answers.length
  ? `(This part is written ahead, while the learner is still listening to the last one, so that it starts the moment they go on. They may tap one of your answers (${answers.map((a) => `"${a}"`).join(', ')}) or just continue, and you cannot know which. Take the question up yourself and settle it so that the part is right whichever they chose: no "you said", no "as you guessed".)`
  : '');

// Does what the learner said have the part made ahead for its answer? Going on, or one of the answers it was
// written for.
export const fits = (text, made) => !!made && (text === GO_ON || made.answers.includes(text));

// What the tutor is told with the next message, once a part it wrote ahead has been played: what happened before
// it was played and so could not be in it (`since`: an interruption, a side explanation), and the answer tapped.
export const tappedNote = (text) => (text === GO_ON ? '' : `(Before the part above was played, the learner tapped "${text}" as their answer to your question.)`);
export const playedNote = (since, text) => [since && `(The part above was written ahead. This happened before it was played:)\n${since}`, tappedNote(text)].filter(Boolean).join('\n');

// The guard: '' to go ahead, or why not. The meter is the last one Claude Code reported; a window that has
// started again since no longer counts.
export function guard(lines, now = Date.now()) {
  const meter = lines.findLast((l) => l.meter)?.meter;
  if (meter && meter.status && meter.status !== 'allowed') return 'the plan\'s limit is reached';
  for (const [name, w] of Object.entries(meter?.windows || {}))
    if (w.used >= METER_HIGH && (!w.resets || w.resets * 1000 > now)) return `${Math.round(w.used * 100)}% of the plan's limit is used ${windowName(name)}`;
  const o = outcomes(lines, now - WASTE.days * 864e5), known = o.played + o.dropped;
  if (known >= WASTE.least && o.dropped / known > WASTE.share) return `${o.dropped} of the last ${known} parts made ahead were not played`;
  return '';
}
