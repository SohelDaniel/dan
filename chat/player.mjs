// The lesson as a player shows it (the bar under the stage): its parts, one for each answer, and where the stage
// is among their spoken lines.
//
// The stage holds only some of the parts at a time: the answer being given, or one played again. (All of them at
// once would have every sentence of the lesson's voice asked for each time a chat is opened.) The engine says
// where it is among the spoken lines it holds ("@ev place"); here that becomes "line 3 of part 2", and back.

// a spoken line, as the engine's parser takes one (markup/script.cpp): it begins "Say:" or "Say "
export const sayCount = (text) => text.split('\n').filter((l) => /^\s*say[: ]/i.test(l)).length;
// The text a line gives after its verb, as the engine's parser takes it: what is in the quotes, else the rest of
// the line.
const lineText = (line, verb) => {
  const m = new RegExp(`^\\s*${verb}\\s+(?:"([^"]*)".*|(.*))$`, 'i').exec(line);
  return m ? (m[1] ?? m[2].replace(/\s+#.*$/, '')).trim() : '';
};
const firstLine = (text, verb) => text.split('\n').map((l) => lineText(l, verb)).find(Boolean) || '';
// the short name of a part: its `part "…"` line, else the `scene "…"` it opens with ("" when it has neither)
export const partName = (text) => firstLine(text, 'part') || firstLine(text, 'scene');
// the lesson's question as the tutor wrote it on the stage: a scene's `title "…"` line ("" when it has none)
export const titleOf = (text) => firstLine(text, 'title');
// The tools a part leans on (`tool "…"` lines): each with the spoken line it was written after, which is when its
// card comes up (-1: before the first). A tool named twice in a part is one tool, at its first place.
export function partTools(text) {
  const tools = [];
  let say = -1;
  for (const l of text.split('\n')) {
    if (/^\s*say[: ]/i.test(l)) say++;
    const name = lineText(l, 'tool');
    if (name && !tools.some((t) => t.name.toLowerCase() === name.toLowerCase())) tools.push({ name, say });
  }
  return tools;
}
// The answers a learner may tap when a part ends on a question (`answer "…"` lines): only those written after the
// part's last spoken line, where the question is. Each one once.
export function partAnswers(text) {
  const lines = text.split('\n'), last = lines.findLastIndex((l) => /^\s*say[: ]/i.test(l));
  return [...new Set(lines.slice(last + 1).map((l) => lineText(l, 'answer')).filter(Boolean))];
}
// a spoken line's words, as the learner hears them: its quotes, cue marks (|cue|) and pointers ([id] glued to a
// word) are the stage's business
export const spokenText = (line) => line.trim().replace(/^say[: ]\s*/i, '').replace(/^"|"$/g, '').replace(/\|[^|\s]*\|/g, '')
  .replace(/\[(?:[^\[\]\s]|\[[^\[\]\s]*\])*\](?=[\w{(])/g, '');
// every part made so far, from each answer's scene: turn counts from 1. lines: what each spoken line says
export const lessonParts = (turns) => turns.map((t, i) => ({ turn: i + 1, name: partName(t), says: sayCount(t),
  lines: t.split('\n').filter((l) => /^\s*say[: ]/i.test(l)).map(spokenText), tools: partTools(t), answers: partAnswers(t) }));
// the lesson's title: the question on the stage where the lesson began (the first part that has one)
export const lessonTitle = (turns) => turns.map(titleOf).find(Boolean) || '';

// The engine is at spoken line `at` (from 0; -1 before its first) of the parts on the stage: which part, which
// line of it. null when no part is on the stage (a chat just opened shows the lesson as it was left).
export function placeOf(parts, onStage, at) {
  const on = onStage.map((t) => parts.find((p) => p.turn === t)).filter(Boolean);
  if (!on.length) return null;
  if (at < 0) return { turn: on[0].turn, say: -1 };
  for (const p of on) {
    if (at < p.says) return { turn: p.turn, say: at };
    at -= p.says;
  }
  const last = on[on.length - 1]; // more lines on the stage than the parts account for: its last one
  return { turn: last.turn, say: Math.max(0, last.says - 1) };
}

// The engine's number for a spoken line of a part, or -1 when that part is not on the stage.
export function lineOn(parts, onStage, turn, say) {
  let n = 0;
  for (const t of onStage) {
    const p = parts.find((x) => x.turn === t);
    if (!p) continue;
    if (t === turn) return n + Math.min(Math.max(0, say), Math.max(0, p.says - 1));
    n += p.says;
  }
  return -1;
}

// What a press of the bar means, given where the lesson is. Pure: the server carries it out.
//   { line: '#!…' }           a line for the stage as it is
//   { show: turn, say }       that spoken line of that part (put on the stage first if it is not there)
//   {}                        nothing to do
export function press(what, { parts, here, state }, to = {}) {
  const last = parts.length;
  if (!last) return {};
  const ended = state === 'ended' || !here;
  if (what === 'pause') return { line: '#!pause' };
  if (what === 'play') {
    if (!ended) return { line: '#!play' };
    // at the end of a part: the next one that has been made, or this one again
    if (here && here.turn < last) return { show: here.turn + 1, say: 0 };
    return { show: here ? here.turn : last, say: 0 };
  }
  if (what === 'back') return here ? { line: '#!back' } : { show: last, say: Math.max(0, parts[last - 1].says - 1) };
  if (what === 'forward') {
    if (!ended) return { line: '#!forward' };
    return here && here.turn < last ? { show: here.turn + 1, say: 0 } : {};
  }
  if (what === 'to') {
    const p = parts.find((x) => x.turn === Number(to.turn));
    if (!p || !p.says) return {};
    return { show: p.turn, say: Math.min(Math.max(0, Number(to.say) || 0), p.says - 1) };
  }
  return {};
}
