# Preregistration: "say what the thing is" (2026-12-07)

Written before the second arm was run.

## What prompted it

A learner asked what positive definite matrices are and why they would care. The lesson framed the topic by
what it is for (finding the lowest point of a landscape), started its ladder in one dimension (a number times
a position squared), brought the first matrix in part five and the bowl as a 3D surface in part fourteen, and
only because the learner asked. A six-minute video then got it across in two: the bowl first, the matrix as a
machine from a direction to a height, the definition as "above zero whichever way you go".

The prompt's map habits ask for the question a thing answers and for a ladder from "the simplest whole case".
Neither says: when the learner asks what a thing **is**, part one has to leave them able to say what it is.

## The change

One habit in "The map" (say what it is, show the thing itself small and whole in the picture the lesson keeps,
shrink the numbers and not the thing), and one sentence where scene issues are mentioned (fix them silently;
no spoken bookkeeping).

## The test

`tools/eval/prompts-whatis.json`: four "what is X" questions and one "how" question as a control. First
answers only (part one), Opus with long thinking as the app runs it, no learner note, one run each arm.
Arm A is the prompt before the change, arm B after.

Read from each part one's spoken lines and its frames, by the engineer, yes or no:

1. **Says what it is.** Some sentence of part one states what X is or does, in plain words, such that a
   learner could repeat it.
2. **The thing is on the stage.** Part one shows an instance of X itself (a matrix for a matrix question, a
   signal and its frequencies for a transform), not only a smaller stand-in.
3. **Drawn as what it is** (the positive definite question only): the surface is a surface (`schema space`).

And counted: the scene checks clean; the share of sentences that read algebra aloud and the number of words
(`tools/eval/talk.mjs`).

## The bar, set beforehand

Adopt if all of these hold:

- B has 1 and 2 on at least three of the four "what is" questions, and on at least two more than A (or A
  already has them on three or more, in which case the habit is not needed and is dropped).
- B draws the positive definite question as a surface in part one.
- Every B scene checks clean.
- B's part ones are not more than a quarter longer than A's in words, and read no more algebra aloud than A's
  plus ten points.
- The control keeps its shape: still a "how" answer, nothing of a definition lesson bolted on.

Four questions, one run each: this can show a direction and not a size. The learner's eye on a real lesson
decides whether it stays.

## Arm B: what came back, and why it is dropped as written

One run each (Opus, long thinking, no learner note). "Says" and "shows" are criteria 1 and 2 above.

| question | A: says / shows | A: sentences, words, check | B: says / shows | B: sentences, words, check |
|---|---|---|---|---|
| positive definite (and why care) | no / no | 16, 330, fails (binding, zero) | yes / yes | 11, 264, ok |
| eigenvector | yes / yes | 5, 96, ok | yes / yes | 14, 259, ok |
| determinant | yes / yes | 10, 195, ok | yes / yes | 9, 180, ok |
| Fourier transform | yes / yes | 11, 239, ok | yes / yes | 9, 238, ok |
| binary search (control) | a "how" answer | 10, 181, fails (a TeX slip) | a "how" answer | 10, 194, ok |

- **The present prompt already says and shows the thing on three of the four.** "An eigenvector is an arrow
  that a matrix doesn't turn" is arm A's first sentence. By the bar's own clause the habit as written is not
  needed, and it is dropped.
- **It did harm where nothing was wrong.** Under B the eigenvector answer stopped being a fact answered in its
  first sentence (5 sentences) and became part one of a five-part lesson (14 sentences, the definition in
  sentence 11): the habit named that very question as its example, inside the section about lessons.
- **It did fix the one case that fails.** A's positive definite answer starts from one direction, never puts a
  matrix on the stage and never says what the thing is. B's has the matrix in its second sentence, "hand it a
  direction on the floor, and it hands back a height", and "that's what positive definite means: whichever way
  you point, the height comes out above zero", on a surface in space. But the habit's own example was that
  matrix and that bowl, so this shows the model can follow an example, not that the habit carries over.

So the fault is narrower than the habit: a lesson-sized "what is X, and why would I care" question, where the
frame (the question X answers) and the ladder (the simplest whole case) take over and X itself never arrives.

## Arm B2, registered before it is run

The habit rewritten for that one case: it is about lessons only, says so, names no question from this set and
takes its example from elsewhere (a Markov chain), so that the positive definite question tests whether it
carries over. The sentence about spoken bookkeeping is unchanged; first answers cannot measure it.

Adopt B2 if all of these hold, against arm A:

- The positive definite answer has criteria 1, 2 and 3.
- The eigenvector, determinant and Fourier answers keep A's shape: still saying and showing the thing, the
  eigenvector answer still a fact answered in its first sentence, none more than a quarter longer in words.
- Every B2 scene checks clean, or fails only for something the habit has no part in (named here if so).
- The control keeps its shape.

If it fails, the habit is dropped and the prompt goes back to arm A with the bookkeeping sentence alone.

## Arm B2: what came back

One run each, as before. Words and sentences are of the spoken lines.

| question | A: sentences, words, check | B2: sentences, words, check | B2 against the bar |
|---|---|---|---|
| positive definite (and why care) | 16, 330, fails | 11, 229, ok | says it, shows it, a surface in space |
| eigenvector | 5, 96, ok | 5, 109, ok | still a fact, the definition its first sentence; 14% longer |
| determinant | 10, 195, ok | 10, 182, ok | as A |
| Fourier transform | 11, 239, ok | 11, 258, ok | as A (a lesson in parts in both); 8% longer |
| binary search (control) | 10, 181, fails (a TeX slip) | 13, 215, ok | still a worked "how" answer |

- **The positive definite answer**, with no matrix or bowl anywhere in the prompt: the matrix is on the stage in
  its second sentence ("the smallest kind there is: a matrix, just four numbers in a square"), then "give it a
  step … and it hands back one number. Draw that number as a height above the step, and you get this", a dot
  taken round every direction, "it never once goes below zero. That's all positive definite means: every
  direction climbs, so the picture is a bowl", the numbers changed so the bowl bends into a saddle, and a guess
  to end on (a matrix whose numbers are all positive: is it a bowl?). Its plan says "part 1 shows the thing
  itself". The title is still the question it answers ("Does every step away from here go uphill?").
- **The others kept their shape.** "An eigenvector is an arrow that a matrix doesn't turn" is again the first
  sentence of a five-sentence answer.
- Algebra read aloud (`tools/eval/talk.mjs`): none in either arm except one sentence each, the determinant
  under A and the eigenvector under B2 ("So A times v is just three times v").
- Seen in the frames and not the habit's doing: with the matrix above it, the 3D view takes about half the
  stage's height (an old weakness: formulas and arrays stack above a space).

**B2 meets its bar and is adopted, on trial.** What this does not show: one run a question, first answers
only, read by the person who wrote the habit. A chat keeps the prompt it began with, so it reaches new chats
only; the learner's eye on a real lesson decides whether it stays. The control answer was a fifth longer
under B2 (13 sentences against 10); one run cannot say whether that is the habit or chance.
