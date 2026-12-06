// Explain again: the learner did not follow the sentence the lesson is on, and says so with one button. The lesson
// stops there, a short side explanation of that step is played on the same stage, from the picture as it stands,
// and the lesson goes back to the sentence it was cut at.
//
// The side explanation is written by a fork of the lesson's conversation (claude.mjs): it knows the whole lesson
// so far, and the lesson's own conversation never sees it; the lesson's tutor is told of it with the learner's
// next message. It is written with quick thinking: a repair that takes as long as the answer did is no repair.
//
// Here: the parts that are pure (where a lesson is cut, what is asked, what a press of the bar means meanwhile)
// and the one call. The server carries it out on the stage (`explainAgain` in server.mjs).
import fs from 'node:fs';
import path from 'node:path';
import { expandReply } from './compute.mjs';
import { ask, chatHome } from './claude.mjs';
import { partName, sayCount, spokenText } from './player.mjs';

export const EFFORT = 'low';

// Where the lesson is cut, and comes back to: the sentence the stage is on, or with nothing playing the last
// sentence of the last part. `ended`: that part had been heard to its end. null when nothing has been said yet.
export function cutAt({ parts, here, state }) {
  const spoken = parts.filter((p) => p.says);
  if (!spoken.length) return null;
  const p = (here && spoken.find((x) => x.turn === here.turn)) || spoken[spoken.length - 1];
  const ended = !here || p.turn !== here.turn || state === 'ended';
  return { turn: p.turn, say: ended ? p.says - 1 : Math.min(Math.max(0, here.say), p.says - 1), ended };
}

// A thing the learner clicked on the stage, as the tutor is told of it: its id in the markup, and what the stage
// calls it. { ref: 'u', name: 'u', what: 'a vector' } -> `u` (shown as "u", a vector)
export const thingText = ({ ref, name = '', what = '' }) => `\`${ref}\`` + (name || what ? ` (${[name && `shown as "${name}"`, what].filter(Boolean).join(', ')})` : '');

// ...and as the learner is told of it (the question box, the transcript): its name on the stage, with which cell;
// a thing with no name by what it is ("this formula")
export const aboutOf = ({ name = '', what = '' }) => !name ? what.replace(/^an? /, 'this ') : name + (/^(cell|row) /.test(what) ? ', ' + what : '');

// What the fork is asked. line: the sentence the lesson was cut at; before: the one before it; tried: what earlier
// side explanations of this same sentence said; thing: what the learner clicked on the stage to ask about.
export function askText({ line, before = '', ended = false, question = '', tried = [], thing = null, stage }) {
  const how = thing ? 'clicked a thing on the stage to ask about it' : 'pressed "Explain again"';
  const moment = ended
    ? `The learner heard this part to its end and ${how}. Its last sentence was: "${line}"`
    : `The learner stopped the lesson at this sentence and ${how}: "${line}"`;
  const about = thing
    ? `The thing is ${thingText(thing)}. ` + (question ? `They ask about it: "${question}"`
      : 'They did not say what was unclear about it: say what it is and what it is doing in this step.')
    : question ? `They ask: "${question}"`
      : ended ? 'They did not say what was unclear: take it that the one hard step of this part did not land.'
        : 'They did not say what was unclear: take it that the step this sentence makes did not land.';
  return `<again>
${moment}
${!ended && before ? `The sentence before it was: "${before}"\n` : ''}${about}
${tried.length ? `You have already explained it another way, and that was not enough: "${tried.join(' ')}"\n` : ''}The stage as it stands is the attached image and this markup (it is already drawn):
</again>
<stage_now>
${stage.trim()}
</stage_now>

${thing ? `Answer about that thing, on this picture, and point at it as you speak (\`[${thing.ref}]\` in a Say).` : 'Explain that one step another way.'} When you are done the lesson goes back to that sentence by itself. Reply in the usual format, a plan block and then one scene block; no memory, map or course block.
- Another way, never the same words said slower: a smaller case with real numbers, the same thing from another side of this picture, or the tempting wrong idea shown going wrong.
- The scene continues from this stage: use its things by their ids; no \`scene\` and no \`title\` line, nothing drawn again.
- Its first line is \`part "…"\`: three or four words that name this way of seeing it.
- At most five Say lines. End on the point itself: no question, no offer, no handing back.`;
}

// The file the stage plays: the picture as it stood, then the side explanation. `line`: where the explanation
// starts in it, counted from 1 (what is before it is on the stage already).
export function asideFile(atPause, scene) {
  const head = atPause.trim() + '\n# --- explained again ---\n';
  return { text: head + scene.trim() + '\n', line: head.split('\n').length };
}

// Ask for the side explanation and write what the stage is to play. dir holds what the stage wrote at the cut
// (stage.txt, frame.png). -> { file, line, name, spoken } or { error }.
export async function writeAside({ chat, dir, system, model, text }) {
  const atPause = fs.readFileSync(path.join(dir, 'stage.txt'), 'utf8');
  const content = [];
  try { content.push({ type: 'image', source: { type: 'base64', media_type: 'image/png', data: fs.readFileSync(path.join(dir, 'frame.png')).toString('base64') } }); } catch {}
  content.push({ type: 'text', text: text(atPause) });
  const r = await ask({ system, content, model, effort: EFFORT, cwd: chatHome(chat), resume: chat.sid || undefined, fork: !!chat.sid, why: 'again', chat: chat.id });
  fs.writeFileSync(path.join(dir, 'reply.txt'), r.text || r.error || '');
  const { scene } = await expandReply(r.text || '');
  if (!sayCount(scene)) return { error: r.error || 'no explanation came back' };
  const { text: script, line } = asideFile(atPause, scene);
  const file = path.join(dir, 'aside.dan');
  fs.writeFileSync(file, script);
  return { file, line, name: partName(scene).replace(/^again:\s*/i, ''), spoken: scene.split('\n').filter((l) => /^\s*say[: ]/i.test(l)).map(spokenText) };
}

// What a press of the bar means while a side explanation is asked for or playing. at: the spoken line of it the
// stage is on.
//   { line: '#!…' }   a line for the stage, which holds the side explanation
//   { leave: 'back' } it is over: the lesson goes on from the sentence it was cut at
//   { leave: 'to' }   it is over, and the press is the lesson's (a line of the timeline was chosen)
//   {}                nothing to do
export function asidePress(what, { state }, at = 0) {
  if (state === 'leaving') return {}; // the lesson is being put back on the stage
  if (what === 'to') return { leave: 'to' };
  if (what === 'leave') return { leave: 'back' };
  if (state !== 'playing') return what === 'play' ? { leave: 'back' } : {}; // still being written: Play gives up on it
  if (what === 'pause' || what === 'play' || what === 'forward') return { line: '#!' + what };
  if (what === 'back') return { line: at <= 0 ? '#!say 0' : '#!back' }; // (before its first sentence is the lesson's picture, not a sentence)
  return {};
}

// What the lesson's tutor is told with the learner's next message.
export const asideNote = ({ line, question, spoken }) =>
  `(At "${line}" the learner pressed "Explain again"${question ? ` and asked "${question}"` : ''}. A side explanation was played on the stage and then the lesson went back to that sentence; it said: "${spoken.join(' ')}". That step was hard for them, and this is the way of seeing it they have now.)`;
