# Lesson shape: an A/B the user watches (pre-registration)

2026-11-16, written before any scene was generated. It follows `reports/Follow-along audit 2026-11-16.md` §4: the
engine changes are in, and what is left of "hard to follow" is in the script. The judge scores frames and cannot
see time, so the user's own watching decides; the numbers below can only veto.

## The variant

`tools/eval/variants/follow.md` is `chat/prompt.md` plus eleven lines, nothing removed:

- two plan lines: `why:` (the first sentence's reason to watch) and `idea:` (the one idea this answer teaches);
- a section "Following along" with three habits for why, how and interpret answers:
  1. **Say why first**: one sentence on the puzzle the answer resolves or what the thing is for (the Summer of
     Math Exposition criterion: the viewer knows within 30 seconds why to care);
  2. **One idea, and stay on it**: one more sentence on the picture that carries the idea, in other words or on a
     second case; what else is true becomes the offer at the end (re-framing helps where repeating does not, Chi
     2001; added material gained nothing in Muller's study);
  3. **The picture leads**: the picture before the algebra, and at most two formula lines while a plot is on
     stage (3Blue1Brown's axes take 50 to 75% of the frame);
- one sentence on the derivation rule: a growing derivation gets a stage of its own.

## The run

Four first-turn questions (`tools/eval/prompts-follow.json`): positive definite matrices as a bowl, multiplying by
i, the integral as area, a hash table. One scene each under the current prompt and under the variant, opus at
high effort (the chat's setting), on the engine of branch `followable-lessons`. Eight generations. Each pair is
rendered as two videos with the voice, named x and y in random order, the key kept aside.

## What is measured, and the bar

| | bar for the variant |
|---|---|
| first sentence gives a reason to watch before any mechanism (read by hand) | 4 of 4, and more than the control |
| formula lines while a plot is on stage (most at any moment) | at most 2 in every answer |
| words per answer | not more than 1.3 times the control's |
| scenes per answer | not more than the control's |
| `--check`: decodable, no axiom warnings | no answer fails that passes in the control |
| mean layout score | not lower than the control's by more than 1 |
| `binding:` lints per answer | not more than the control's by more than 2 |

**Adopt** only if the user prefers the variant in at least 3 of the 4 pairs, watched blind, and no row above
vetoes. Otherwise drop it, or keep the single habit the pairs show working and test that alone.

With four questions and one run each this cannot show a small difference: it can show a difference the user sees.

## Results (2026-11-16, same day; one run per arm)

| | control | variant | bar |
|---|---|---|---|
| first sentence gives a reason to watch (read by hand, not blind) | 0 of 4 | 4 of 4 | met |
| formula lines over a plot, most at any moment (pd / integral / complex) | 4 / 4 / 1 | 2 / 1 / 1 | met |
| words, four answers | 723 | 654 (0.90x) | met |
| Say lines | 46 | 35 | |
| scenes | 4 | 4 | met |
| `--check` passes | 4 of 4 | 4 of 4 | met |
| mean layout score | 99.3 | 99.8 | met |
| `binding:` lints | 10 | 14 (pd and integral +2 each) | met, at the limit |
| seconds to write, per answer | 37 to 100 | 43 to 76 | |

- The control opens on the mechanism every time ("Start with the number one…", "A hash table is a row of
  slots…"). The variant opens on the puzzle or the purpose, then starts the mechanism in the second sentence.
- The variant did not get longer: it dropped the second idea and offered it instead (the saddle after the bowl,
  the antiderivative after the sum of slices). On the integral it answered with slices that thin out (4, 8, 32)
  where the control derived dA/dx = f: a different, more visual reading of the same question.
- "Stay on it" showed as a second case (another arrow, more slices) rather than a sentence of pure re-reading.
- The two extra `binding:` lints each on pd and integral are spoken numbers and names not on the stage; worth a
  look if the variant is adopted.

No row vetoes. The decision is the user's, from the blind pairs: `.tutor_cache/followable/ab/<question>-x.mp4`
and `-y.mp4`, with `key.txt` beside them saying which prompt wrote which.
