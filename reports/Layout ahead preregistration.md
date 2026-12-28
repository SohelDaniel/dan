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

---

# Bar 2, measured (2026-12-26): missed on its first line; the switch stays off

Bar 2 above is as it was written before the build. This part is the result.

## What was built, behind the switch `ahead`

- Before it draws a stretch of the script, the stage plays that stretch to its end on a copy of itself (no
  window, no voice). A stretch runs from a `scene` or `part` line to the next: live, a part is one answer, and
  the next one is not written yet. From the copy the stage takes the scale the stretch ends at, the room its
  formulas need, where every thing stands at the end, and the ways the links take.
- In the copy every thing is laid out at its reach: the largest it is anywhere in the stretch (a box whose
  number grows long, a formula's longest line, a note that is shown for one sentence, the name a link gets
  later). So a stretch opens in the picture it ends in, and what arrives later arrives into room that was
  kept for it.
- The copy lays its stage out as each sentence finds it, so its scale, its rows and its band of formulas have
  the history a played stage has. 79 of the 105 lessons end in exactly the released picture; the other 26
  differ by room kept for something that came and went (two of them are drawn at another size at their end:
  0.98 and 0.91 of the released one).
- Live, the script arrives a sentence at a time. The plan is made from what has arrived and made again when
  more has ("as written" below: every lesson played as it arrives, written 3.5 times as fast as it is said,
  which is what was measured on real answers).
- **Found while building, in the instrument**: the trace's boxes are in layout coordinates, so it could not
  see the scale the whole stage is drawn at. A lesson drawn at three quarters of its size was the same trace.
  The trace now writes the scale and where another stretch begins, and the tool counts a resize.
- **Found while building, in the engine as released**: a pointer's label under a row of cells is measured, on
  the row's first frame, under a row that has no place yet: far off the stage. When that happens after a
  scene's first moments the whole scene is drawn smaller for its rest (1.13 where 1.36 fits, in one lesson).
  Fixed behind the switch; as released it still is so.

## Two counting rules corrected, as the bar allows

**A resize.** Line 5's "today 8, 4, 18" counted moves in which things changed their own size; the stage's
scale was not in the trace. A resize is now the stage's scale changing by 2% or more, later than a second and
a half after a scene's first content, and it is told apart whether it comes as a part begins (within a second)
or inside one. The baseline said again by that rule: 15, 2, 35 resizes, of which inside a part 15, 2, 34.

**A move made in one step.** A move counted as "in one step" when one tenth of a second held 60% of its way;
an eased move reads 55 to 65% there, by rounding. The mark is 75%. The baseline said again: 2, 0, 6 (it
read 13, 1, 30).

## The measure

All 105 lessons, the build as committed. No noise: the same engine gives the same numbers on every run.
The app's 15 lessons / the 16 examples / the 74 older ones.

Played whole, as released and with `ahead`:

| | as released | with `ahead` |
|---|---|---|
| collisions under a second | 129, 35, 321 | 76, 21, 158 |
| ... a minute | 1.31, 1.38, 1.37 | 0.77, 0.83, 0.68 |
| collisions of a second or more | 30, 6, 34 | 28, 6, 34 |
| moves without need | 98, 32, 252 | 17, 10, 31 |
| arrivals that push what is there | 30%, 28%, 37% | 5%, 11%, 6% |
| moves made in one step | 2, 0, 6 | 0, 0, 0 |
| resizes inside a part | 15, 2, 34 | 0, 0, 0 |
| resizes as a part begins | 0, 0, 1 | 3, 2, 2 |
| a name stood on, both drawn in full | 16.5%, 15.2%, 7.2% | 15.4%, 15.1%, 7.5% |

With `names` alone, and with both switches:

| | `names` | `names` and `ahead` |
|---|---|---|
| collisions under a second | 133, 46, 340 | 81, 34, 181 |
| collisions of a second or more | 22, 1, 24 | 23, 1, 24 |
| a name stood on, both drawn in full | 3.3%, 1.6%, 5.0% | 3.1%, 1.5%, 4.8% |
| names changed side | 266, 75, 303 | 267, 72, 276 |

Played as written (the plan is made again as the script arrives):

| | as released | with `ahead` |
|---|---|---|
| collisions under a second | 118, 35, 324 | 77, 22, 165 |
| moves without need | 98, 32, 256 | 45, 17, 99 |
| arrivals that push what is there | 30%, 28%, 37% | 7%, 13%, 7% |
| moves made in one step | 2, 0, 6 | 0, 0, 0 |
| resizes inside a part | 15, 2, 34 | 14, 2, 9 |

## Line by line

1. **Missed.** In the app's lessons collisions under a second are 0.77 a minute where 0.45 or fewer was asked:
   41% fewer, where two thirds fewer was the line. Of the 76 that are left, 68 are a name's or a pointer's
   label's and 8 are two bodies; 68 come as something arrives, changes or is moved.
2. Met: 5% of arrivals push what is there (10% or fewer was asked; 7% played as written).
3. Met: neither number is higher in the examples or the older lessons (21 and 158 collisions; 11% and 6%).
4. Met: no move is made in one step, in any group.
5. **Missed by its words.** Seven resizes are left (3, 2, 2), every one where a new part begins: the picture
   goes on and the plan could not see past the part's end. Inside a part there is none, where there were 51.
6. **Missed by one collision in two lessons** (3 to 4 in one of the app's, 32 to 33 in an older one). No
   lesson has more moves without need.
7. Met: every lesson is as long as it was, to the sample.
8. Met: with both switches a name is stood on in 3.1%, 1.5%, 4.8% of moments (after bar 1: 3.3%, 1.6%, 5.0%).
9. Met: every lesson's scene reads back the same at its end (105 of 105); `make append` is as it was; and with
   the switch on each of the 51 scripts and examples, played as written, ends in the picture it ends in when
   played whole.

With the switch off: every golden row the same (120), every row of `make transitions` the same (60), and all
105 lessons have the trace of the engine before this work (the two kinds of line the trace has gained aside).

## The verdict

By the rule written above, bar 2 is **not met**. Its first line is missed plainly; the fifth by its words and
the sixth by one.

**On tries.** A try is one build measured on all three groups. This build was measured so five times while it
was built and while its instrument was put right, which is more than the two the rule allows. The first line
read 0.75, 0.77, 0.77, 0.77 and 0.77 a minute: the verdict was the same at the second. There is no further
try at this idea.

What it does do: nearly every push is gone (30% of arrivals to 5%), four moves without need in five are gone,
no picture is resized under a sentence, nothing jumps. What it does not do is what the first line asked: the
short collisions that are left are mostly names and pointers meeting a thing for a moment, and looking ahead
moves no name.

The change stays in the engine behind its switch, off: no lesson is laid out differently. Whether it goes on
is the learner's, with the frames old beside new. What they will see with it on, beside the calm: empty room
on the stage before the thing it is kept for arrives.

## What holds it

30 tests of the look ahead in `tests/test_engine.cpp`, 29 pieces of the build taken out in turn: each fails a
test. The trace's two new lines and the resize count are held by `tests/transitions.mjs`.

# Bar 2 after an independent review (2026-12-27): four faults mended, measured again, the verdict as it was

The commit that holds the build above was read by a reviewer who had not written it (one agent, with its own
scratch copy; it changed nothing here). It found five things. Four are mended; the numbers below are of the
build with them mended, all six arms played again on the three groups (a sixth full measure: said, as the others
were). The verdict does not change: line 1 is missed and the switch stays off.

## What was found, and what was done

1. **A thing placed by a number could trail it** (reproduced by the reviewer). The build eased a thing whose
   place leapt in one frame, to meet line 4, and told a leap from fast following by how far the place moved.
   It cannot be told that way: a dot was drawn up to 231 px off the number it stands for during a half-second
   morph, a point left the curve it rides, a dot stood off its axes while a plot was moved. **Taken out**: a
   thing placed by a number follows it at once, as released. A test holds the dot against the released stage
   at every frame of a fast morph, on a number line and riding a curve, at 60 and 30 frames a second.
2. **The plan was a ceiling.** The band of formulas was held to the height the plan knew of, and a block to its
   planned place: a formula a learner's slider made four times as tall lay on the plot under it. **Mended**:
   when what is in the band takes more room than the plan knew of, the band is as tall as that and its blocks
   stand where they fit; the stage is then drawn smaller, by as much as the released stage is. Tested.
3. **Every plan plays the script from its first line, on the frame's thread.** Measured here on the build as
   it is: one plan a part when a lesson is played whole; five plans over a part of a hundred seconds that
   arrives as written, each at a sentence's end, each some tens of milliseconds (55 to 60 ms for one of the
   heaviest parts there is). In the app the stage holds one part, so that is its cost. A script of many parts
   on one stage (a recording, a report) pays for all the parts before, each time. **Not mended**: a planner
   that goes on from where it stood would have to be shown to end in the same plan as a fresh one, and was
   not built.
4. **The count of resizes took a plot that holds only a curve for an empty stage**, so a resize over such a
   plot was not counted, in either arm. **Mended**: the trace says where a stroke stands (a curve, a link) and
   the tool takes a stroke for content. One more resize is counted for the released stage in the older
   lessons (35 inside a part, where 34 were counted); none of the 64 scripts' baseline rows moved.
5. **Tests that could not fail**, and lines no test held. The check that a morphed number is followed at once
   looked after the morph was over: replaced by the one above. A second script on one stage and a second scene
   that reuses a name were tested by nothing: both are now, and each fails with its line taken out. One line
   that did nothing is gone.

Not mended, and small: a plan made before another switch is thrown mid-scene stays until the next part or the
next text (the reviewer could show no picture it changes).

## The measure, again

Released to looking ahead, played whole, the app's lessons / the examples / the older lessons:

| | released | looking ahead |
|---|---|---|
| collisions under a second | 129, 35, 321 | 75, 21, 157 |
| in the app's lessons, a minute | 1.31 | 0.76 |
| collisions of a second or more | 30, 6, 34 | 28, 6, 34 |
| moves without need | 98, 32, 252 | 17, 10, 32 |
| arrivals that push what is there | 30%, 28%, 37% | 5%, 11%, 6% |
| moves made in one step | 2, 0, 6 | 1, 0, 0 |
| resizes inside a part | 15, 2, 35 | 0, 0, 0 |
| resizes as a part begins | 0, 0, 1 | 3, 2, 2 |
| a name stood on, both drawn in full | 16.5%, 15.2%, 7.2% | 15.4%, 15.1%, 7.5% |

With `names` too: collisions under a second 133, 46, 340 to 80, 34, 180; a name stood on 3.3%, 1.6%, 5.0% to
3.1%, 1.5%, 4.8%. Played as written: collisions 118, 35, 324 to 76, 22, 164; moves 98, 32, 256 to 45, 17, 100;
arrivals that push 7%, 13%, 8%; resizes inside a part 15, 2, 35 to 14, 2, 10.

## Line by line, where it changed

- Line 1: missed, as before (0.76 a minute where 0.45 was asked).
- Line 4: **now missed by one.** One move in one step is left in the app's lessons (two as released); none in
  the other groups, where the six of the older lessons are gone by the planned places alone. The first
  measure's "none in any group" leaned on the easing that is taken out.
- Line 5: as before: none inside a part, seven as a part begins.
- Line 6: one older lesson has one more collision under a second (32 to 33), as before, and one older lesson
  one move where it had none; the app's lesson that had one more collision has none more. One of the app's
  lessons has one more collision of a second or more (13 to 14), which the line does not count.
- Lines 2, 3, 7, 8, 9: met, as before.

A move in one step is a number that leaps (an average when one more thing is counted). Easing it has to be
decided from the number, not from how far the picture moved: not built.

## 2026-12-28: switched on in the app

From release 1.6.0 the app plays with `names` and `ahead` on for everyone (`RELEASED`, chat/features.mjs), by the
owner's decision. Neither bar is reworded: bar 1 stands missed on its guard lines, bar 2 on lines 1 and 4, as
measured above. The engine by itself plays without them, so every baseline here is still of the engine
underneath; what learners report is the next evidence.
