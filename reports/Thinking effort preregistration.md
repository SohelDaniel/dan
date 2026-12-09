# Faster thinking for an answer somebody waits for: the bar, written first

Date: 2026-12-09. Written before the answers below were generated.

## The question

Dan's tutor thinks long (`high`) on every answer. The learner waits for the first word of an answer for that
thinking: a median 39 s in the usage log, and the whole call 56 s (86 s on a set of hard-to-draw questions). One
earlier run of eight such questions at `medium` took 47 s for the whole call, and its pictures looked of the same
kind, with two of eight worse by the checker. That run was one arm made on a different day's prompt, so it decides
nothing.

The proposal: an answer somebody is waiting for is thought about at `medium`; a part made ahead while the part
before is being spoken, which nobody waits for, keeps `high`.

## The trial

- 15 questions: every third of `tools/eval/prompts-broad.json` in file order, starting from the second
  (`pythagoras,bayes,fourier,quadratic,falling,entropy,ph,dna,neuron,hashtable,bigo,attention,supply,clt,chords`). They were not chosen by looking at any answer.
- Each asked twice as a chat's first question, with today's prompt, Opus: once at `high`, once at `medium`. One run
  each (`tools/eval/run.mjs`).
- Read by the engine (`--check`, the layout report) and by the simulated student (`tools/eval/student.mjs`: an
  exam written without seeing any lesson, answered closed-book by a model that watched the lesson, graded blind).

## The bar: medium is adopted only if all six hold

1. **Plays**: answers that parse and play: medium has at most one fewer than high.
2. **Checks clean**: medium has at most two fewer than high.
3. **Layout**: the median of each answer's worst moment is at most 3 points lower, and at most two more answers
   fall under 80.
4. **The student's exam**: the mean score is lower by no more than 6 points of 100, or by no more than the
   test-retest difference of this measure (the same lessons examined twice), whichever is larger.
5. **Lost**: the moments at which the student says it was lost, a lesson: at most 0.5 more.
6. **The wait**: the median time of the whole call is at least 30% shorter.

If any fails, the tutor keeps `high` and the result is written down as it is.

## What this cannot say

One run a question; first answers only (a lesson's later parts were not run); the student is a model under a rule,
not a learner: it says whether a careful newcomer could answer from the lesson alone, not what a person learns.
Nobody watched the lessons at the voice's pace.
