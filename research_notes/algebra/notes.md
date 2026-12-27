# The algebra a lesson writes: how much can be read, and how often is it false?

The count the plan asks for before any engine code on algebra: a formula is a picture of algebra today (glyphs
paired by character when it changes), and nothing checks that a step is true. Two questions decide what is
worth building: how much of what real lessons write a small grammar can read at all, and how often a step that
can be checked is false.

Counted 2026-12-26 over the 105 lessons kept on the developer's machine (the same three groups the layout
measurements use; none is in this repository). Nothing in the engine was changed.

## How

`./tutor LESSON.dan --board` plays a lesson with no window and prints every state each formula held, its
`\val{}` values worked out. `measure/steps.mjs` reads those:

```
./tutor LESSON.dan --board > BOARD.json
node research_notes/algebra/measure/steps.mjs BOARD.json… [--declined] [--list]
node research_notes/algebra/measure/steps.mjs --self-test
```

A state is cut into statements (at `\qquad`, an arrow, the lines of an aligned block, a comma or a colon
outside brackets); a statement is a chain of sides joined by relations. The grammar is small on purpose:
numbers, letters with indices, Greek, fractions, roots, powers, brackets, products written side by side, the
common functions, factorials, binomials, percent, words in `\text{}`, `f(x)`, and `P(…)`, `E[…]`, `Var(…)` as
the name of one quantity. It reads; it does not simplify. Two sides are compared by their values at random
points. The script's own test holds 35 cases whose answer is known.

## What was found

| | |
|---|---|
| lessons | 105, 89 with a formula |
| formulas, and the different states they held | 252, 873 |
| states read on every side | 566 (65%) |
| not read: a matrix, a transpose, cases | 142 |
| not read: a vector, a point or a list in a bracket | 44 |
| not read: a sum, a product, an integral or a limit | 40 |
| not read: anything else (dots, sets and arrows, assembly, a stray sign) | 81 |

In the 566 states read there are 638 relations between two sides:

| | |
|---|---|
| a definition or a condition (letters that differ on the two sides): nothing to judge alone | 470 |
| both sides numbers | 158 |
| the same letters on both sides, equal at three random points (an identity) | 10 |

And of the 158 that are numbers on both sides:

| | |
|---|---|
| true | 149 |
| true to the digits shown (1/3 = 0.33) | 6 |
| false as written, true behind the digits | 1 |
| a line still being written when it was read | 2 |
| false | **0** |

Solving steps (two equations in the same single letter that follow each other): 4, the root kept in all 4.

## What the three that are not plainly true are

- **True behind the digits**: `height = fraction / width = 0.29 / 0.2 = 1.43`. Each of the three numbers is a
  value the stage worked out and wrote rounded by itself: 0.2866 / 0.2 is 1.433. Whoever checks the line by hand
  gets 1.45. Not the tutor's slip: the stage's, and small. A formula could round what it shows so that the line
  holds as written; not built.
- **Still being written** (twice, one lesson): `1/2 + 1/3 = 3/6`, which the next state carries on with
  `+ 2/6`. A checker that spoke at that moment would have been wrong. Any checker has to wait for a line to be
  finished, and a line's end is not marked.

Seen on the way: a value near zero is written `3.67e-06` in a formula on the stage.

## What it means for the plan

The plan's own rule for this count: if steps are hardly ever false, checking is for trust and the animation is
the reason to go on.

- **A checker would have caught nothing here.** 158 relations that can be judged, none false. The tutor's
  arithmetic on the stage is right, and most of what it writes (470 of 638) is a definition, which nothing can
  call false. A checker that tells the tutor is not worth its risk (one false alarm makes the tutor take a true
  line back aloud). A silent log costs little once formulas are read, and is the only form worth having.
- **Two thirds of states are read.** Enough for motion by term to reach most steps, with today's matching
  where a formula is not read.
- **Matrices are the largest thing not read** (142 of 307). A grammar that reads a matrix as a grid of its
  entries would take reading to about four in five.

## What this count cannot say

- It is the lessons of one learner and of the tool's own development: probability, calculus, linear algebra
  and some computer organisation. Other subjects may write other algebra.
- "Read" is by this script's grammar, which works on the formula's source. The engine's reader would work on
  the typesetter's own tree and may read more or less.
- Three random points tell an identity from a slip with chance next to one; they do not prove it.
- A wrong definition is not seen: nothing on the stage says what a letter should be.
