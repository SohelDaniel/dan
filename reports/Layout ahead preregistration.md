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

---

# Bar 1, measured (2026-12-26): missed on one guard line; the switch stays off

Everything above was written before the build and is as it was. This part is the result.

## What was built, behind the switch `names`

- The names the placer did not move are its to place, their old spot first: a name inside a shape (then a
  half, a quarter of the shape, then outside), a shaded area's (then just over its curve), a dot's on a number
  line (over it, then beside it).
- A name looks at the far rings when its best near spot has any overlap, but only for a line that has come to
  rest across it; and such a line is no longer ridden out.
- A hidden thing's ghost is nothing for a name to keep off, and its own name is placed after every shown one.
- A pointer's label counts the curves and the axis numbers when it picks its side.
- An arrow's name stands beside its tip, on either hand, and turns with the arrow.
- **Found while building, not in the diagnosis**: the placer's stage ended 96 px above the stage's foot, the
  room the subtitles took before they had a band of their own. Every spot down there, by a plot's x-axis, was
  "off the stage". Most of what the diagnosis called "a free spot only further out than the placer looks" was
  this. With the switch on the placer's stage is the stage.

## A counting rule corrected, as the last line above allows

The tool counted a line through a body ("passes through") as two bodies on each other only in a moment that
also held another overlap: the checker says such a line and does not count it an overlap. It is counted apart
now, in every moment it stands, and makes no collision. Said again with that rule, the baseline's "two bodies
on each other" is 0.2%, 0.1%, 0.8% (it read 1.6%, 0.2%, 0.8%), and a line through a thing stands in 3.0%,
2.4%, 0.8% of moments, the same with the switch off and on. No other number of the baseline moved.

## The first try

Its build also had "a name that has just moved rests a second", and put an arrow's name past its tip.

| | in the app | examples | older |
|---|---|---|---|
| a name stood on, both drawn in full | 16.5% → 3.6% | 15.2% → 2.2% | 7.2% → 5.3% |
| names changed side | 294 → 175 | 77 → 41 | 301 → 222 |
| collisions under a second | 129 → 127 | 35 → 36 | 321 → 312 |

Missed: line 3 (seven lessons more than a point higher, by 1.1 to 3.9 points: short lessons in which a
resting name stood crossed for up to a second, or a longer arrow along the same line ran through a name past
the first one's tip), and line 6 in the examples by one. The rest after a move bought the fewer side changes
at that price, so it was taken out; the arrow's name went beside the tip.

## The second try: the build as committed

| line | | in the app | examples | older | |
|---|---|---|---|---|---|
| 1, 2 | a name stood on, both drawn in full | 16.5% → **3.3%** | 15.2% → **1.6%** | 7.2% → **5.0%** | met |
| 3 | lessons whose own share is more than a point higher | none | none | none | met |
| 4 | any overlap, ghosts included | 22.9% → 12.3% | 15.3% → 1.7% | 9.1% → 7.2% | met |
| 5 | names changed side | 294 → 266 | 77 → 75 | 301 → **303** | missed by two, in one group |
| 6 | shuffles | 98 → 98 | 32 → 32 | 252 → 252 | met |
| 6 | arrivals that push what is there | 53 → 53 | 17 → 17 | 140 → 140 | met |
| 6 | moments with two bodies on each other | 0.2% → 0.2% | 0.1% → 0.1% | 0.8% → 0.8% | met |
| 6 | **collisions under a second** | 129 → **133** | 35 → **46** | 321 → **340** | **missed in all three** |
| 7 | the scene reads back the same at its end | 15 of 15 | 16 of 16 | 74 of 74 | met |

With the switch off: every lesson's trace is the trace of the engine before this work, but for the new lines
that say why a name is stood on (105 of 105), and so is its layout report.

What stands behind the missed line:

| | in the app | examples | older |
|---|---|---|---|
| collisions of a second or more | 30 → 22 | 6 → 1 | 34 → 24 |
| collisions of any length | 159 → 155 | 41 → 47 | 355 → 364 |
| seconds spent in a collision | 1356 → 729 | 232 → 26 | 1272 → 1016 |

So part of the rise is long collisions that became short ones, and part is new: a name that moves more often
is, for a few tenths of a second, on its way through something or under a thing that has just arrived (six
more collisions in the examples, nine in the older lessons; four fewer in the app's). Nothing looks ahead yet:
that is the second change planned here.

## The verdict

By the rule written above, bar 1 is **not met**: line 6's count of collisions under a second is higher in
every group, and line 5 is missed by two side changes in one group. Two tries are spent and there is no third
at the same idea. The change stays in the engine behind its switch, off: no lesson is laid out differently.

What the line was for is met (a name pushes nothing: shuffles, arrivals that push and two bodies on each
other are the same to the digit). What it counted went the wrong way. Whether a short overlap of a name, more
often, is a fair price for a name stood on a fifth as long is not a thing this file may decide after the
fact. It is the learner's, with the frames old beside new.

What is still stood on in the app's lessons with the switch on, by cause: a brace's name 0.8% of moments, a
pointer's label 0.8% (no side of four is clear), an enclosing box's name 0.2%; a name on its way 0.4%; a free
spot only further out 0.4%; a line just arrived 0.4%; nothing free for the name alone 0.2%.
