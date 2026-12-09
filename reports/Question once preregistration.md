# The question said once, and no count of steps: the bar, written before any run

2026-12-09. A trial of one prompt change, on the learner's yes. It follows the test of the same day
(`reports/Teaching constraints preregistration.md`), which found that taking the teaching method out whole is
not supported, and that two of its habits have nothing behind them and come back in the prompt's own words.

## What is tried

One habit of "The map" in `chat/prompt.md`, "Say the frame out loud, in the first breath", asks for four things:
the name the learner asked about, the one plain question it answers, how many steps the lesson will take, and
the question said again at the start of each later part. It carries two example sentences, and the worked
lesson (`chat/examples/lesson.dan`) opens with the first of them.

The trial keeps the first two and takes out the other two:

- the frame is said once, in the first breath: the name and the one plain question;
- no count of steps (the parts to come are on the learner's timeline);
- a later part starts where the last one stopped and does not say the question again (the question stands on
  the stage as the title, and each part already ends by saying what it did for the question);
- the habit's two example sentences are out of the prompt, and the worked lesson's first spoken line ends after
  its question.

Nothing else changes: not the other habits, not their examples, not the toolbox, not the engine.

## The before, counted before any run

**Kept lessons** (93 parts in 30 chats since the habits were written, the prompt's sentences looked for word
for word): "still the same question" in 16 parts, "everything from here" in 13, "small steps" in 14. Two more
of the prompt's example sentences come back too and are **not** part of this trial: "what we can't do yet" in
10 parts, "a guess:" in 7.

**The released prompt on the test's own questions** (Opus, long thinking, one run a question, the same day):

| | released (F0) |
|---|---|
| ten first parts: decodable / check clean | 10 / 8 |
| the count of steps announced | 3 of 10 ("Everything from here" in 2) |
| the title is a question | 10 of 10 |
| the first two sentences hold a question | 5 of 10 |
| a map of parts written | 4 of 10 |
| ends on a question | 9 of 10 |
| spoken words, median | 216 |
| the simulated student's exam | 53% |
| lost moments, a lesson | 1.7 |
| claims the stage does not show | 5% of 126 |
| sentences that read algebra aloud | 7% |
| six two-part lessons: both parts check clean | 5 of 6 |
| part two opens by saying the question again | 3 of 6 (2 in the example's words) |
| part two's spoken words, median | 196 |
| exam over both parts | 54% |
| lost moments over both parts | 2.2 |

## The run

The same ten questions as first parts and the same six continued by "Continue." into a second part, with the
changed prompt and the changed worked lesson: sixteen answers, Opus with long thinking, one run a question. The
same exam questions as the baseline (kept from the first test), the same judges, the same engine build.

## What I expect

- Part two opens by saying the question again in 0 of 6; the count of steps in 0 of 10.
- The exam the same within its noise: first parts 50 to 56%, two parts 50 to 62%.
- First parts a sentence shorter (about 205 words), second parts a little shorter.
- Lost moments the same.
- A side effect I expect and will report word for word: second parts open more often with the ladder's own
  words ("one thing changes"), and a first part may still say "step by step" with no number.
- Where I could be wrong: with the question no longer said at a part's start, the simulated student may be
  lost more often in part two.

## The bar

Adopted on trial only if every line holds.

**A. It does what it is for.** Part two opens by saying the question again in at most 1 of 6, and never in the
removed sentence's words. A count of steps is announced in at most 1 of 10 first parts; "Everything from here"
in none.

**B. The frame is still said.** The title is a question in at least 9 of 10. The first two sentences hold a
question in at least 4 of 10.

**C. Nothing breaks.** All sixteen decodable. Check clean in at least 7 of 10 first parts and in both parts of
at least 4 of 6 lessons.

**D. No harm the instruments can see.** Exam, first parts: at least 47%. Exam, two parts: at least 46% (six
lessons: the noisier of the two). Lost moments: at most 2.2 in first parts, at most 2.9 over two parts. Claims
the stage does not show: at most 9%. Sentences that read algebra aloud: at most 12%. Spoken words, median of
first parts: at most 270.

**E. The other habits stay.** Ends on a question in at least 7 of 10. A map of parts in at least 3 of 10.

If A fails the wording does not work and is dropped. If A holds and another line fails, the change is not
adopted and is kept as a patch beside the notes; the next step would then be a second run of the same wording
pooled with this one and held to the same bar, not a new wording tried until one passes.

## Limits, known beforehand

One run a question. Six second parts. The simulated student reads words and cannot see the picture; between
arms on the same questions it is fair to about six points at six lessons. The restatement shows most in parts
three to five of a real lesson, and this run has parts one and two. No learner is in any of it: whether a
lesson without the repeated question is easier to follow is theirs to say.
