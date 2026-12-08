# The computing kernel: does the tutor use it, and use it right? The bar, written first

2026-12-08. The branch `values` gives the engine values it works out by itself (draws, chance, bits, bound forms
such as `sum`, `root`, `iter`, counts over what is on the stage, and `each k in A..B:`), and teaches them in the
language reference, the prompt ("Numbers the stage works out") and four toolbox moves. The engine's side is held by
tests. This note is about the other half: what the tutor writes once it is told.

## What is run

`tools/eval/prompts-values.json`: eight first answers, one run each, the tutor's own model and thinking (Opus,
high), the branch's prompt and engine. Six questions whose numbers come from a process, two from each of the
subjects the kernel was built for (probability, numerical methods, computer organization), and two controls: one
with no such numbers (an eigenvector), one whose process carries state from step to step (bubble sort), which the
kernel is not for.

## The bar

1. **It plays.** At least 7 of 8 scenes are decodable with no `parse:` line. A taught form that does not parse is
   a fault of the teaching, whatever else the answer does.
2. **It is used where it fits.** In at least 4 of the 6 process answers, a number that comes from a rule is stated
   as the rule and worked out by the stage (a draw, a chance, a bit function, a bound form, a count, an `each`),
   not typed in from the tutor's own arithmetic and not made by a python block.
3. **What is said is read off the stage.** In those answers, a sentence that says a number about worked-out or
   random data says it with `{…}`. At most one answer says such a number from its own arithmetic.
4. **It is not forced.** The two controls check clean, the eigenvector answer needs none of it, and bubble sort is
   not bent into bound forms (a python block or arrays written out are both right).

Met on all four: the teaching goes in with the engine. If 1 or 2 fails: the engine's side may still go in (it
changes no existing scene: every golden row is the same), and the prompt, the reference's section and the moves
stay on the branch until they are reworded and run again.

## What this cannot say

One run a question, read by whoever wrote the teaching. First answers only. Whether such a lesson teaches better
is the learner's to judge on the stage.

## What came back (2026-12-08)

Eight answers, one run each, written by Opus with long thinking on the branch's prompt and replayed on the
branch's engine.

| bar | result |
|---|---|
| 1. It plays | **met**: 8 of 8 decodable, no `parse:` line in any |
| 2. Used where it fits | **met, at the bar**: 4 of the 6 process answers state the rule and let the stage work it out |
| 3. Said numbers are read off the stage | **met**: one answer says one such number from belief |
| 4. Not forced | **met**: both controls check clean; neither uses a bound form or a draw |

By question:

- **binom** (ten coin flips, how many heads): `each` over the games, `coin(p, i, g)` for each flip, the pile's
  counts and its `mode` read with `{…}`, `choose` and `binompmf` beside it, and a slider for the coin's bias that
  reruns every game. One sentence says "the pile at five is the tallest" as a belief, where `{mode(heads)}` was
  at hand: the one miss on bar 3.
- **newton** (Newton's method on a root): every step is `iter(x, x0, k, …)`, each tangent is drawn from the step
  before it, the start is slid to three places and every spoken number is read off the stage.
- **overflow** (adding two bytes): `bit(unsigned(a+b, 8), k)` for each bit, `\val{bin(…)}` in the formula, the
  wrapped sum said through `{signed(…)}`.
- **pow2** (is a number a power of two): `bin`, `bit` and `band(p, p-1)`.
- **lln** (the average of many rolls) and **bisect** (bisection): a python block. Both carry state from step to
  step (a running total; a bracket of two ends), which the prompt itself sends to python. Right by the teaching
  as written, and the two places the kernel does not reach yet.
- **eigen** and **bubble** (controls): as before the kernel; nothing bent.

Found by reading the answers and their frames, each fixed or written down:

- **A label that stood at a value was counted.** One answer wrote a `label` mark at the height it named, and the
  count over that property took it for a game ("161 games" where there were 160). Counts now leave out labels,
  sliders and annotations; a test holds it. Fixed after the run: the eight answers were replayed on the
  corrected engine and all still check as above.
- **A running average is a sum up to k.** After reading the `lln` answer, the reference got one more line
  (`y={sum(i, 1, k, randint(1,6,i))/k}`). Added after the run and not measured: whether the tutor now reaches
  for it instead of python is not known.
- **Bits drawn as separate boxes read as a stack of cards**, not as a byte (`pow2`, `overflow`). An `array` whose
  items are worked out is the missing picture for computer organization. Not built.
- **`lln`'s last frame is a smear, and the fault is the engine's, not the kernel's**: a cued line written under
  one named view is made in whichever view was selected last. Written down as its own fix.
- **Bisection has no one-line form**: its state is two numbers. Not built.

So the teaching goes in with the engine. What that does not say is in the section above, unchanged.
