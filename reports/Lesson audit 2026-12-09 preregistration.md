# A lesson that lost its learner: what is tested, and the bar, written before any test

2026-12-09. A learner watched a two-part lesson on a probability density in the released app (1.4.0), could not
follow it, and reported five things: the tutor said it had put something badly; nothing paused after a new idea;
a word the tutor coined for an axis was never unpacked; the wait before the first word; and a Board that held
worked instances and no definition. This file says what is believed about each **before** it is tested, how it is
tested, and what result would change the product. Results are added at the end, under the same numbers.

## 1. The tutor corrected itself

**Found before any test** (from the voice's own records of that lesson): the stage spoke "0" for the height of a
point riding a curve, where the picture showed 0.18, in six sentences. The tutor wrote `{p.y}`; the engine rounded
it. The tutor is sent a picture of its last frame, saw its own sentence with the wrong number, and opened the next
part by blaming itself.

- **H1a.** The cause is the engine: a value that a thing does not hold as a written number (a point's height on
  its curve) is shown whole whenever every *written* number of that property is whole. *Test*: the same script on
  the engine, a unit test, the fix. *Then count*: every spoken sentence of every kept answer, old engine against
  fixed. *Prediction*: more than this one lesson was hit; a few percent of answers at most.
- **H1b.** With the number said right, the tutor does not open a part with a correction. *Test*: the second
  part's exact request replayed (the same conversation up to there), four times with the frame as it was sent and
  four times with the frame the fixed engine draws. *Prediction*: a correction opens the part in at least half of
  the first four and in none of the second.
- **H1c.** The prompt's rule (put a wrong number right once, in a clause, never as a part's opening) was not
  followed. If H1b shows corrections at the opening, a wording is tried in the same replay: say the fact, never
  that it was said badly. *Bar*: none of four replays says it worded, said or put something badly, and the right
  number is still said.

## 2. Nothing paused

- **H2a.** Measured from the voice's word times: the lesson speaks at about 3Blue1Brown's pace (185 words a
  minute was counted for him here, 137 for a teacher who pauses every ten seconds), and no silence longer than
  about half a second follows the sentence that says what an axis means. The only longer rests are the ones
  written after a formula.
- **H2b.** The voice is sent plain text: no pause, no stress. (Read in the engine.)
- *What would change the product*: if H2a holds, a rest after a sentence that defines something is the engine's
  to give (as after a formula step) or the tutor's to write, and is tried as a prompt habit against a count
  (a rest of a second or more after the sentence that first says what an axis, a symbol or a new word means, in
  at least two thirds of such sentences, with the whole lesson at most 10% longer). Not judged by ear here:
  nobody listens in a test.

## 3. A coined word was never unpacked

- **H3.** The tutor names an axis with an everyday word and goes on, without showing what the word stands for on
  the stage in that part. *Test*: the same question asked three more times on the released prompt, and five
  other "what does this axis / this quantity mean" questions once each; read for: is the everyday word shown (a
  picture of what it is a count or a rate of) within two sentences of its first use. *Prediction*: in fewer than
  half. If so, a habit is written and tried on the same questions. *Bar*: shown within two sentences in at least
  six of eight, check clean no worse, at most 15% more words.

## 4. The wait before the first word

The first answer of that lesson thought for 68 s. Long against medium thinking was tried earlier today (26%
shorter, quality held, bar missed by four points). **Now**: a first part written fast, which is the real first
part and not a filler, while the long-thinking tutor writes what follows.

Fifteen questions (the same as the earlier trial, whose long-thinking answers are the baseline), one run each:
Opus with quick thinking, Sonnet with quick thinking, Haiku with quick thinking.

| | the bar, against long thinking |
|---|---|
| first written text, median | under 15 s (long: about 39 s in the app) |
| answers that play | at most one fewer |
| check clean | at most two fewer |
| layout, median worst moment | at most 3 lower |
| the simulated student's exam | within 6 points |
| moments it was lost, a lesson | at most 0.5 more |
| said by the time it stands (formula symbols), where an answer has formulas | at most 8 points lower |

- **H4a.** Opus with quick thinking meets every line. (Belief from one earlier look: whole clean answers in 12 to
  14 s.)
- **H4b.** Haiku misses at least two quality lines. Sonnet is between.
- **H4c.** A model that runs on the learner's laptop cannot be the fast writer today: the tutor's instructions
  are about 46,000 tokens, and a small model has not been taught the language. Not testable here without a
  download; checked against what is published about small models on ordinary laptops.
- *What would change the product*: an arm that meets the bar is worth designing in (fast first part, long
  thinking for the part made ahead). An arm that misses is not shipped as "fast mode".

## 5. The Board held instances, not the definition

- **H5a.** Counted over the kept lessons: most boards end with worked instances and no general statement.
- **H5b.** What is published says: a concrete instance first, then the general statement, and the general one is
  what should stay (concreteness fading; a definition after its example). If so, the Board's unbuilt second step
  (a definition the lesson leans on, kept as its own card) is the right next thing, and the lesson should write
  the general line once.

## What this cannot show

No test here hears the voice or watches a lesson at its pace. The simulated student reads words and cannot see
the picture. One run a question; a difference under five points on the exam is noise.

## Added before the second arm was run: how 2, 3 and 5 are tested together

The instrument is not a change to the tutor's prompt but **three lines in a learner's note** (the note every
learner can write in Settings, which the tutor reads with every question): a beat after being told what
something means; an everyday word for a quantity shown on the stage, with something to see or count, before it
is used again; the definition written once in general letters and kept. If the lines work, a learner has them
today with no release, and they say what a habit for everyone would have to do.

Eight questions that ask what a quantity or an axis means (the density question three times, five others
once), first answers, long thinking, each asked with the note as it is and with the three lines added. A model
that does not know which arm it reads marks, for each lesson: the sentences that first say what an axis, a
symbol or a new word means; every everyday word used for a technical quantity and whether the stage shows what
it means within two sentences; whether the stage ever states the general rule in letters. Whether a rest of a
second or more follows a defining sentence is counted from the script.

| | predicted with the note as it is | the bar with the three lines |
|---|---|---|
| defining sentences followed by a rest of 1 s or more | under a quarter | at least two thirds |
| everyday words shown within two sentences | under half | at least three quarters |
| lessons whose stage states the general rule in letters | under half | at least seven of eight |
| check clean | | at most one fewer |
| spoken words, median | | at most 15% more |

One run a question, one judge: a difference of one lesson is noise.

## Added before the two-part test was read: a quick first part, then long thinking

A first part that holds its bar alone is not yet a lesson. Six of the fifteen questions: the quick first answer
is continued in its own conversation with "Continue." at long thinking (as the app asks for the part it makes
ahead), and the long first answer is continued the same way as the control.

| | the bar, against the long-then-long control |
|---|---|
| both parts check clean | at most one lesson fewer |
| the second part corrects, redoes or contradicts the first | in none of six |
| the simulated student's exam on the two parts together | within 6 points |

## Added after the two-part test showed a quick first part with a wrong picture, before the next test was run

One of six quick first parts drew a thing in the wrong place while saying the right one, and its long-thinking
second part said so aloud. A whole part written with quick thinking carries too many facts. **The narrower
design**: the quick call writes only the lesson's *opening* (the question as title, the one picture's first
things, the short whole answer in two or three sentences) and long thinking writes everything after it. The
same six questions; the quick call is told so in a note with the question, and long thinking continues its
conversation.

| | the bar |
|---|---|
| first written text, median | under 15 s |
| the opening | at most four sentences, and all six play and check clean |
| a claim of the opening that the stage does not show (the sentence judge's "no") | none |
| the long part corrects, redoes or contradicts the opening | in none of six |

Not measured: whether a learner likes an opening followed by a short wait better than one long wait.

## Added after the opening-only test, before its stricter form was run

One of six quick openings named a particular place for a thing before any rule had been worked out, and long
thinking took it back aloud. **One more form, the same bar**: the opening commits to nothing it has not worked
out (no numbers, no positions of particular things, no examples filled in), only the frame of the picture and
the short answer in plain words. If one of six is corrected again, a quick opening is not proposed.

# Results

One run a question throughout. Everything below was read against the bars above, which were written first.

## 1. The tutor corrected itself

- **H1a: held.** The engine was the cause, and it is fixed with a test that fails before. Counted with
  `tutor F --says` on the engine before and after, over the 82 kept chats (1,875 sentences): 7 sentences in 2
  chats differ. The prediction ("more than this one lesson; a few percent at most") held: 2 of 82.
- **H1b: held, and stronger than predicted.** With the frame as it was sent, 4 of 4 replays put the zero right
  aloud (1 at the part's opening, 1 in its second sentence, 2 further in; the prediction said the opening in at
  least half, which was wrong about *where*). With the frame the fixed engine draws, 0 of 4 correct anything.
- **H1c: the wording backfired.** With one more sentence in the rule, all four replays still corrected, and the
  correction moved to the first or second sentence in all four. No replay blamed its own wording; the bar as
  written was met and the result is worse. **Not adopted.** The prompt is unchanged.

**Found on the way, in the same lesson**: a shaded area had no place of its own. A value written `at=` an area
stood cut off in the stage's corner, and a pointer sent to "this shaded area" left for the corner. Fixed with a
test that fails before (`regionShape`). A label at an area: 0 of the 82 kept chats and 6 of 16 fresh lessons on
"what does this quantity mean"; a sentence that points at an area: 2 of 82.

## 2. Nothing paused

- **H2a: held.** 175 words a minute while talking, 162 with the gaps. About half a second after every sentence
  but the two formula sentences (2.4 s, 1.6 s). Rests of a second or more: 1.2 a minute.
- **H2b: held.** Plain text is sent.
- **The habit, tried as a line of the learner's note: bar not met.** A rest of a second or more follows 18 of 42
  defining sentences (43%) where it followed 11 of 36 (31%); the bar was two thirds. No stage rule isolates a
  definition: "a rest after a sentence that brought something new" covers 61% of the defining sentences and
  fires after 45% of all sentences.
- **Two recordings for the learner's ear** (the first part of that lesson, the fixed engine, the real voice):
  as it plays, 101.6 s, 2 rests of 0.9 s or more, median gap 0.6 s; with 0.6 s more after every sentence,
  108.8 s (7% longer), 11 such rests, median gap 1.2 s. Nothing changed in the engine.

## 3. A coined word was never unpacked

- **H3: held, narrowly.** With the note as it is, an everyday word was shown within two sentences in 14 of 27
  uses (52%; the prediction was "fewer than half"). In the three density lessons the word for the height was
  shown in none.
- **The habit, as a line of the note: bar met.** 27 of 32 (84%; the bar was three quarters), check clean 8 of 8
  in both arms. Words 16% more where 15% was allowed: missed by a point.

## 4. The wait before the first word

- **H4a: held by its bar.** Opus with quick thinking: first text 12.6 s, 15 play, 15 check clean, layout 100,
  the exam 58 against 58, lost 1.9 against 1.6. Formula symbols were too few to count.
- **H4b: half held.** Haiku missed one quality line, the exam (47 against 58), and one answer did not play.
  Sonnet met every quality line; its first text, 15.6 s, is half a second over the bar.
- **Outside the bar, and against the quick arm**: a judge with the frame at each sentence's end found the stage
  did not show what was said in 13% of the quick answers' claims and 4% of the long ones'.
- **The two-part test: bar missed.** Both parts check clean in 5 of 6 for the quick-then-long lessons and 5 of 6
  for the control; the exam 64 against 54; but one quick first part drew a thing in the wrong place and its
  long second part took it back aloud. The bar was none of six.
- **A quick opening only: bar missed.** First text 4.4 s, three sentences, all six clean; but 6 of 17 of its
  claims are not shown on the stage (the bar was none), and one of six was taken back by the long part.
- **The stricter opening: bar missed.** First text 4.4 s; none of six taken back; but 8 of 16 claims are not
  shown: an opening that commits to nothing talks over an empty frame. **Outside the bar**: the exam on an
  opening plus one long part was 39 and 43, where one long part alone scores 53 on the same six questions.
- **H4c**: supported by what is published (sources, B4); nothing was downloaded.

**So**: no fast arm is proposed as the product's default. Quick thinking is a real trade (a third of the wait,
the same exam, more small errors on the stage, one of which a later part has to take back); a quick opening is
talk without a picture.

## 5. The Board

- **H5a: wrong.** 68 of 82 chats have formulas; 41 hold at least one general statement, 11 only worked
  instances, 16 mixed.
- **H5b**: the published case for a general statement beside its instances is theoretical and consistent
  (sources, A5); no experiment shows a panel of instances alone does harm. With the note's line the general
  statement was on the stage in 8 of 8 lessons (7 of 8 without).
