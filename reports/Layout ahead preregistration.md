# Names that stand clear, and a stage that looks ahead: the bars, written before anything is built

2026-12-26. Two changes to the engine are planned, each behind a named switch that is off until it has met its
bar. This file says, in numbers, what better means for each and what would make it be dropped. It is written
from the baseline and the diagnosis (`research_notes/layout-ahead/measure/README.md`,
`research_notes/layout-ahead/names.md`) and before a line of either change exists.

## How it is measured

`node tools/transitions.mjs` over three groups of lessons, 105 in all: the 15 kept in the installed app, the 16
examples that come with it, 74 older kept lessons. Each lesson's parts joined and played silently, ten samples
a second. The same engine gives the same numbers on every run (held by a test), so there is no noise to allow
for: a difference is a difference.

What the measure cannot see: how much an eye minds an overlap, and anything at the real voice's pace. So each
bar has a last line that is not a number.

## The baseline

| | in the app (15) | examples (16) | older (74) |
|---|---|---|---|
| a name stood on, both things drawn in full (share of moments) | 16.5% | 15.2% | 7.2% |
| any overlap, ghosts included | 22.9% | 15.3% | 9.1% |
| two bodies on each other | 1.6% | 0.2% | 0.8% |
| names changed side | 294 | 77 | 301 |
| collisions under a second, a minute | 1.31 | 1.38 | 1.37 |
| moments something arrives that push what is there | 30% (53 of 174) | 28% (17 of 61) | 37% (140 of 378) |
| shuffles, a minute | 1.25 | 1.26 | 1.55 |
| the whole picture resized | 8 | 4 | 18 |
| a move made in one step | 13 | 1 | 30 |

## Bar 1: names stand clear

The change: the names the label placer does not move today become its to place (inside names, a shaded area's
name, stacked dots on a number line, pointers' labels, annotations' names), the far rings are tried whenever
the best near spot has an overlap, and a hidden thing's ghost is no ink to stand on.

Adopted only if all of these hold with the switch on:

1. **In the app's lessons a name is stood on, both things drawn in full, in at most half the moments it is
   today: 8.2% or less** (from 16.5%).
2. In the examples and in the older lessons that share is not higher than today (15.2%, 7.2%).
3. No lesson's own share is more than one point higher than today.
4. Any overlap, ghosts included, is not higher in any group.
5. Names change side no more often than today in any group (294, 77, 301). The aim is a third fewer; the bar
   is no more.
6. A name does not push a thing: shuffles, collisions under a second and moments with two bodies on each
   other are not higher than today in any group.
7. Every lesson's scene reads back the same at its end, byte for byte.

And with the switch off: every golden row the same, every row of `make transitions` the same, every lesson's
trace byte for byte today's.

Last, not a number: frames of the cases named in the diagnosis, old beside new, and the learner's eye on their
own lessons. Their no overrules a met bar.

## Bar 2: the stage looks ahead

The change: a scene takes from its first content the size it will need, what is on the stage starts for its
next place before the arrival's word, and a thing arrives where it will end when that is known.

Adopted only if all of these hold with the switch on:

1. **In the app's lessons collisions under a second fall to a third: 0.45 a minute or fewer** (from 1.31).
2. **In the app's lessons the moments something arrives that push what is there fall to a third: 10% or
   fewer** (from 30%).
3. In the examples and in the older lessons neither number is higher than today.
4. No move is made in one step, in any group (today 13, 1, 30): a thing that has to move is eased.
5. The whole picture is not resized after a scene's first content in a lesson played whole (today 8, 4, 18).
6. No lesson has more brief collisions or more shuffles than today.
7. A lesson is as long as it is today, within one percent.
8. The share of moments with a name stood on is not higher than after bar 1.
9. Every lesson's scene reads back the same at its end, byte for byte, and streamed playback still ends as
   whole playback does (`make append`).

And with the switch off: every golden row the same, every row of `make transitions` the same, every lesson's
trace byte for byte today's.

Last, not a number: recordings of the learner's own lessons with the voice, old beside new. Their no overrules
a met bar.

## What would make either be dropped

A bar missed after two honest tries (a try is one build measured on all three groups). What has met its lines
stays behind its switch, off; what was missed is reported with its numbers; there is no third try at the same
idea. A change that needs an axiom bent is shown locally and not adopted without the learner's word.

## Decided here, so that it is not decided by the result

- "Drawn in full" is the engine's own notion: a hidden thing's ghost is opacity under 0.3. An overlap with a
  ghost is counted apart (the fourth line of bar 1 holds it) and is not what bar 1's first line is about.
- The three groups are fixed as they stand today. A lesson kept later is not added to them.
- The counting rules are those of `tools/transitions.mjs` at this commit. If a rule turns out to be wrong it
  is corrected for the baseline and the result alike, and the baseline is said again.
