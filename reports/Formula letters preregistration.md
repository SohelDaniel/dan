# Every letter of a formula said as it arrives: the bar, written first

Date: 2026-12-09. Written after the baseline below was read and before any answer with the new habit was made.

## What was found

`tools/eval/symbols.mjs` over eight questions that ask for a formula (`tools/eval/prompts-formula.json`: a
z-score, the normal distribution's formula, standard deviation, the binomial formula, Bayes' formula, the chain
rule, the variance of a sum, expected value), first answers, today's prompt, long thinking, one run:

- 23 symbols stood in formulas on the stage. For **48%** the lesson had said what the symbol stands for by the
  end of the sentence it arrived in; for 26% it said so only later; for **26% never**. 39% were tied to
  something drawn.
- On answers to questions that do not ask for a formula the same count is 7 of 7 said by then (few symbols
  arrive at all), so the fault is in how a textbook's formula is brought, not everywhere.

The prompt already says that a symbol is a nickname for something already said, and that a symbol wears the
colour of its thing. The tutor does it for the formulas it builds from its own picture and not for the ones it
brings whole.

## The change to be tried

A habit in the prompt and one checked move in the toolbox: a formula from a textbook arrives one letter at a
time; each letter is said as the thing it stands for, in that thing's colour, as it arrives; nothing in it is
left unsaid.

## The bar: the habit is adopted only if all of these hold

On the same eight questions, one run:

1. **Said by then**: at least 75% of symbols (from 48%), and at most 10% never said (from 26%).
2. **Tied to the picture**: at least 60% (from 39%).
3. **Plays and layout**: at most one fewer answer checks clean; the median worst moment at most 3 points lower;
   at most one more answer under 80.
4. **Length**: the median of spoken words at most 25% more.
5. **The simulated student's exam** on these eight: not lower by more than 6 points.

On six questions that ask for no formula (`dna`, `neuron`, `hashtable`, `supply`, `chords`, `pythagoras` of
`prompts-broad.json`, whose answers under today's prompt exist):

6. **No more formulas than before**: the formula lines over the six rise by at most a fifth, and the median of
   spoken words by at most 15%.

If any fails, the prompt stays as it is and the result is written down.

## What this cannot say

One run a question; first answers; the reader is a model and is lenient (a marker that happens to carry the
letter as its name counts as tied). Whether a lesson that says each letter is easier to follow at the voice's
pace is for a person to say.

## Result (the same day, after the bar): not adopted

One run a question, Opus with long thinking, first answers.

| | today's prompt | with the habit | the bar | |
|---|---|---|---|---|
| symbols said by the time they stand | 48% of 23 | 74% of 19 | at least 75% | missed by one symbol |
| never said | 26% | 0% | at most 10% | met |
| tied to the picture | 39% | 53% | at least 60% | missed |
| answers that check clean | 7 of 8 | 8 of 8 | at most one fewer | met |
| layout's worst moment, median | 97.0 | 97.0 | at most 3 lower | met |
| answers under 80 | 3 | 3 | at most one more | met |
| spoken words, median | 306 | 258 | at most 25% more | met |
| the simulated student's exam | 53 | 58 | not more than 6 lower | met |
| control six: formula lines | 16 | 16 | at most a fifth more | met |
| control six: spoken words, median | 207 | 246 | at most 15% more | missed (19%) |

Three criteria missed, two of them narrowly, so by the rule written above the prompt stays as it is. The
direction is plain on every row that is about formulas: nothing is left unsaid, the exam is not lower, the
answers are not longer. What is still missing is "later": a formula that arrives whole on one sentence and has
its letters named in the next ones (Bayes' P, the variance's X and Y, an expectation's x and P). The control's
longer answers are six answers, one run: probably noise, and the bar does not get to say "probably".

The change as it was tried is kept beside the measure, to be applied and tried again with a second wording
(`git apply research_notes/simulated-student/formula-letters.patch`): the habit in the prompt's "Take nothing
for granted" and the toolbox move "A textbook's formula, one letter at a time".

**What does meet the need today, with no release**: four lines in the learner's own note. Tried on the same
eight questions against the same baseline: said by then 48% to 62%, never said 26% to 10%, tied to the picture
39% to 66%, the course's letters written 22 times where 5, all eight check clean, 277 spoken words against 306.
The note is the learner's own to write, so it carries no bar of the prompt's; it is how "per student" was asked
for.
