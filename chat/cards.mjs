// A card: a lesson of its own on a tool the lesson leans on. The tool is still taught inside the lesson, in the
// sentence that needs it; the card is the deeper dive, for whoever wants it. It comes up in the bar at the
// sentence the tutor wrote its `tool "…"` line after, opens a side lesson (a chat of its own, which remembers
// where it was opened), and that chat's way back returns to the same sentence.
//
// Pure: the server opens and leaves the chats (`openCard`, `leaveCard` in server.mjs).

// The card of that name in that part: its tool, and the sentence the lesson comes back to.
export function cardOf(parts, turn, name) {
  const part = parts.find((p) => p.turn === Number(turn));
  const tool = part?.tools.find((t) => t.name.toLowerCase() === String(name || '').trim().toLowerCase());
  if (!tool || !part.says) return null;
  const say = Math.max(0, tool.say);
  return { name: tool.name, turn: part.turn, say, line: part.lines[say] || '' };
}

// The side lesson a card already has: one for each tool of each lesson, however often the card is clicked.
export const cardLesson = (list, { chat, name }) =>
  list.find((c) => c.from?.chat === chat && c.from.tool.toLowerCase() === name.toLowerCase()) || null;

// The side lesson's first message, as if the learner had asked.
export const cardAsk = (name) => `Teach me this properly: ${name}.`;

// What the side lesson's tutor is told with it.
export const cardNote = ({ title, line, name }) =>
  `(This chat is a side lesson, opened from a card. The learner was in the lesson "${title}" and, at the sentence "${line}", chose to go deeper into "${name}". That lesson said only what it needed of it; here it gets a lesson of its own, from the ground up. They go back to that lesson afterwards, so this one is about the tool, not about that lesson's question.)`;

// What the lesson's tutor is told when the learner comes back.
export const backNote = ({ tool }) => `(The learner left for a side lesson on "${tool}" and has come back to this sentence.)`;
