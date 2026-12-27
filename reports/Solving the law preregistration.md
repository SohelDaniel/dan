# The engine solves the law: the bar, written first

2026-12-26. The value kernel (2026-12-08) gave the stage numbers it works out by itself: draws, chance, bits,
sums, roots, counts over what is on the stage. The tutor states the rule and the engine works the number out.
This is the next reach of that rule, in three slices. Each is built whole (the function, its tests, a line of
the language reference, a toolbox move, an example script) and each is held to the same bar with the real
tutor before its teaching goes in.

## Why these three

Counted on the 105 lessons kept on the developer's machine: 21 have marks that a python block made. 19 of
them are random samples, which the kernel's draws now make live. The other two are a least-squares picture
(measurements and their misses) and steps walked downhill on a surface. In the kernel's own trial two of eight
answers still went to python: a running average (since then a `sum` up to k) and bisection, whose state is two
numbers. So what is left for python is small and is named here: a fit, and a step that carries more than one
number. The third slice is the linear algebra a first course draws and the kernel cannot work out yet.

## What is built

1. **A fit.** `slope(x, y)`, `intercept(x, y)`, `corr(x, y)` and `fit(x, y, at)`: the least-squares line
   through the dots on the stage, by two of their properties, and its height at a place. Read as a count is
   read: live, from values the stage worked out too; a dot whose own number asks the fit is not one of its
   points. The line, each point's miss and the squares on the misses are drawn from those values, so a point
   the learner drags pulls the line.
2. **A step with memory.** `iter` carrying two or three numbers from step to step, each by its own rule, all
   from the values before the step: bisection's two ends, Euler's point in a field, descent on a surface.
3. **Small linear algebra.** A system of two or three equations solved; the eigenvectors of a 2 by 2 matrix
   (the kernel has its eigenvalues); the ellipse a matrix makes of the unit circle (its axes: the singular
   values and directions).

## The engine's side (held by tests, no model in the loop)

- Each function against a second computation of the same thing, and by the properties that define it: a fit of
  points on a line is that line; the misses add up to nothing and are at right angles to the data; `A v = λ v`;
  a solved system put back into its equations.
- The edges have no value, and the stage says so (a lint), never a number that is not one: fewer than two
  points, every point at one x, a singular system, a matrix with no real eigenvector.
- The same digits and the same count of assertions on Windows (`tests/test_calc.cpp` needs no window).
- Inside the run budget a bound form has; a scene from before is byte for byte the same (every golden row,
  every row of `make transitions`); a new form reads back as written.

## The tutor's side: the bar, for each slice

`tools/eval/prompts-law.json`: for each slice eight first answers, one run each, the tutor's own model and
thinking (Opus, high), the working tree's prompt and engine. Six questions the slice was built for and two
controls it is not for.

1. **It plays.** At least 7 of 8 scenes are decodable with no `parse:` line and no value that is no number.
2. **It is used where it fits.** In at least 4 of the 6, the numbers the slice is about are stated as the rule
   and worked out by the stage, not typed in from the tutor's own arithmetic and not made by a python block.
3. **What is said is read off the stage.** A sentence that says such a number says it with `{…}`. At most one
   answer of the six says one from its own arithmetic.
4. **It is not forced.** Both controls check clean and use none of it.

Met on all four: the slice's teaching goes in (the reference's line, the move, the example). If 1 or 2 fails:
the engine's side may stay (it only adds, and no scene from before changes), and the teaching is reworded and
run once more against the same bar. Missed twice: the teaching stays out, and the result is written here with
its numbers. The bar is not reworded after a result.

## What this cannot say

One run a question, read by whoever wrote the teaching. First answers only. Whether a lesson with a line the
learner can pull teaches better than one without is theirs to judge on the stage.

# Measured (2026-12-26 and 27): the fit and the linear algebra are taught; the step with memory is not

Forty first answers of the real tutor (Opus, long thinking, one run a question), and two more of the released
prompt for a control. About fifteen dollars at list price. The engine's side of all three slices is in and held
by tests; what follows is only about what the tutor is told.

## The first try: 24 answers

Every one decodable, no `parse:` line, no value that is no number, no python block.

| slice | 1 plays | 2 used where it fits | 3 said off the stage | 4 not forced | |
|---|---|---|---|---|---|
| a fit | 8 of 8 | 4 of 6 | one answer says a number of its own | both clean, none use it | **met** |
| a step with memory | 8 of 8 | 2 of 6 carry two numbers | three answers say numbers of their own | one control fails its check | missed |
| small linear algebra | 8 of 8 | 2 of 6 | met | both clean, none use it | missed |

*The fit.* Four answers draw the line with `fit` and read its slope, its misses and its correlation off the
stage (2 to 27 calls each). The other two score a line of the learner's own against the points, with the
squares worked out by the stage as the reference teaches, and type the best tilt (0.8, which is right).

*The step.* Bisection and predator and prey carry two numbers, both rightly. The other four state their rule
another way the stage works out (Euler's steps in closed form, a ratio of Fibonacci numbers by an `iter` of
one number, two separate descents, the secant's rounds written out), and three of them say a number worked out
in the head ("0.382", "two fifths"). The control that fails is a limit lesson with three points on one spot,
linted `zero:`.

*The linear algebra.* The ellipse and the singular values use the new functions rightly (12 and 14 calls).
The crossing of two lines was typed, and so were the eigenvectors, with only the eigenvalue asked of the stage.

By the bar's rule the two that missed were reworded and run once more: a move for a system of two equations and
one for the directions a matrix keeps; in the reference "an eigenvector, a crossing point or a half-axis is
never typed from your own arithmetic"; in the prompt one sentence, that a number worked out in the head on the
way is written as `{…}` too.

## The second try: 16 answers

| slice | 1 plays | 2 used where it fits | 3 said off the stage | 4 not forced | |
|---|---|---|---|---|---|
| a step with memory | 8 of 8 | 2 of 6 carry two numbers (4 of 6 state a rule the stage works out) | one answer | one control fails its check | **missed** |
| small linear algebra | 7 of 8 | 4 of 6 | one answer | both clean, none use it | **met** |

*The step*: missed twice, so its teaching stays out. Read plainly: the two questions that need two numbers of
state (bisection, predator and prey) used the new form, rightly, both times, and no answer used it wrongly. The
lines it misses are not about it. Line 4 is missed by one control, the limit lesson, which fails its check with
the same `zero:` lint on the released prompt too (asked once more to see: two such lines). Line 2 is 2 of 6 if
"it" is the new form and 4 of 6 by the line's own words (a rule stated and worked out by the stage, by whatever
means): I wrote it, and I take the reading that misses. The descent answer typed its six steps.
The teaching is kept as a patch that applies, `research_notes/law/step-with-memory.patch` (the reference's
sentence and the move). The decision is the user's.

*The linear algebra*: met. Four answers use the new functions: the crossing of two lines as a line tilts,
a symmetric matrix's two directions, the ellipse, the singular values (2 to 20 calls). The one scene that does
not play by line 1 is the question about no solution: its crossing is `solvex(…)`, and while the lines are
parallel that has no value, which is the lesson, and which the check reports as a value that is no number.
Two answers still typed (a crossing, an eigenvector of a fixed matrix).

## What is taught now

The reference's lines for the fit and the linear algebra, with their two example lines; the toolbox's moves "A
line through points, and how far each one misses", "Two equations, one answer", "The directions a matrix
keeps"; the prompt's list of what the stage works out, and its sentence about numbers worked out on the way. A
fit no longer sends the tutor to python. The step with memory works in the engine and is in no prompt.

## Found on the way

The predator and prey answer, both times, drew its two populations as points with their whole path
(`trail=all`), each placed by a method of a hundred steps. A trail was worked out afresh at every frame, all of
its 1,500 points: the first third of that scene took 123 seconds to play where it now takes 2. Mended in the
engine (a trail's past is kept; `markup/trails.cpp`), with tests, and held against a fresh working on every
lesson and script that draws a trail (28 files, no point differs). The same cost was there before for a method
of one number with a trail.

A crossing that does not exist is reported to the tutor as a value that is no number. In a lesson about no
solution that is the picture meant; the tutor may still "correct" it in its next part. Left as it is.
