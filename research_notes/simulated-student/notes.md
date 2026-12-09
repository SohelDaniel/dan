# A simulated student: what it can and cannot tell about a lesson

2026-12-09. The tools: `tools/eval/student.mjs`, `tools/eval/symbols.mjs`, `tools/eval/lesson.mjs`.
Outside sources: `sources.md` beside this file (an agent's reading notes, each claim marked).

## Why

A lesson is judged here by the checker (layout, decodability), by a judge that scores frames, and by the
developer's eye. None of them asks the question a learner would: after this, could I answer? There is no
learner to test on, so a model sits in for one, under a rule a model can keep.

## What others found (sources.md)

- The nearest precedent is for text: simulated readers answer before and after reading, with an "I don't know"
  option, and the articles the simulator ranked higher did raise human scores in a second study. It was
  calibrated on its own human data. Nothing found shows that a model student's score on a narrated visual lesson
  predicts what people learn from it.
- The known failure is leakage: a model answers from what it already knows, is too sure, and is too cooperative.
  A strong model cannot play a weak student, and hard questions look easy to it.
- So: ask it only what the lesson said, give it a way to say "the lesson did not say", and hold the measure
  against controls that must come out low.

## The design

Three roles, three calls (`student.mjs`):

1. **An examiner that never sees a lesson** writes six questions for the learner's question: two recall, two
   why, two apply. Each has to hold for any correct explanation: no method, formula or name a good lesson could
   have done without. Written once for a question and kept, so every variant of a lesson sits the same exam.
2. **A student that watched the lesson**: its sentences in order, and a frame of the stage as each sentence ends.
   It answers closed-book, says "the lesson did not say" when it did not, and lists where it was lost (a
   technical term, a symbol or a step leaned on before it was explained).
3. **A grader** scores each answer 0, 1 or 2 against the examiner's reference, blind to the variant.

The first exam asked for the textbook's method (for five points all joined: the edge-count formula), and marked
down a lesson that proved the same thing another way. The examiner is now told that several correct explanations
exist. The first "lost" lists had everyday words in them ("crossing", "triangle"); the student is now told what
is not such a moment.

`symbols.mjs` asks one narrower thing, the moment a formula arrives. The engine says which symbols stood in
which formula and during which sentence (`tutor F --board`); the student says, for each, whether the lesson had
said what it stands for by the end of that sentence, only later, or never, and whether the lesson tied it to
something drawn.

## Is the measure fooling us? The controls

Eight hard-to-draw questions, first answers at long thinking, one run unless said. Share of the points to be had.

| what the student was shown | all | recall | why | apply | "did not say" |
|---|---|---|---|---|---|
| the lesson | 65 | 81 | 53 | 59 | 35% |
| no lesson | 0 | 0 | 0 | 0 | 100% |
| another question's lesson | 0 | 0 | 0 | 0 | 100% |
| the first half of the lesson | 30 | 56 | 16 | 19 | 69% |
| the sentences, no pictures | 66 | 84 | 53 | 59 | 33% |
| the sentences shuffled | 61 | 81 | 50 | 53 | 35% |

- It does not leak: with nothing to go on the student answers nothing.
- It sees missing content: half a lesson is worth half.
- **It does not see the picture.** The words alone score the same. A person is helped by a picture in ways a
  model reading sentences is not, so this measure says nothing about what the stage adds.
- **It hardly sees order.** A shuffled lesson loses four points, which is the noise.
- The same lessons examined twice differ by about four points on a mean of eight (63 and 66 against 65 and 64).

The symbol reader on two made-up lessons about one formula: where each letter is said as it arrives, four of
four "said by then"; where the formula is dropped in with "this is the formula everybody uses", two of four,
one later, one never. It is lenient: a marker that happens to carry the letter as its name counts as tied.

## What it is good for

- Comparing two versions of the same lessons on what their words cover: a prompt habit, a thinking level.
  Differences under five points on eight lessons are noise.
- Finding where a lesson leans on something unexplained. Read by hand, the "lost" lists of the eight lessons
  named real things: raw handles drawn as names on a sketch, a theorem used as known ("three lengths fix a
  triangle"), a part named and never drawn, a step used one sentence before it was shown.
- Counting, at the moment a formula arrives, what has been said about its letters.

## What it is not

Not a measure of learning, of pace, of whether the picture helps, or of how a lesson feels at the voice's speed.
A lesson's first part is examined on the whole question, so "did not say" is partly "not yet". One run a
question. The student is a small model; a larger one was not tried.

## First readings of Dan's own lessons

- Recall is high and "why" and "apply" are near half: first answers state the fact and its picture more
  reliably than they give a reason a newcomer can reuse.
- In first answers a symbol is nearly always said by the time it stands on the stage (7 of 7 over eight
  lessons; 4 of 4 in a two-part lesson read the same way), and is tied to something drawn about one time in
  four.
