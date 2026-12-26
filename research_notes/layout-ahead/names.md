# Why names are stood on: the diagnosis

2026-12-26. Step 1.1 of the plan for names that stand clear: no engine change, only the cause of each kind of
overlap, with its share of the time on the stage. The method and the tools: `measure/README.md`.

## What was asked of the engine

For every overlap the checker finds with a name on one side, at every tenth of a second of every lesson: was
that name the label placer's to move at all; if it was, did the placer have the thing it lies on in its
world; and if it did, was there a spot free of everything it knows near (the three rings it tries), far (the
two rings it tries only when the best near spot costs 500 or more), wider than its candidates, or nowhere.

## What came back

Shares of all moments. A moment can hold several overlaps, so the classes add up to a little more than the
first line.

| | in the app (15 lessons) | examples (16) | older (74) |
|---|---|---|---|
| a name stood on, both things drawn in full | 16.4% | 15.2% | 7.0% |
| **fixed**: the name is not the placer's to move | 11.3% | 13.5% | 4.1% |
| **far**: the placer moved it, and a free spot stood in the rings it did not try | 3.3% | 0.0% | 0.4% |
| **wide**: a free spot only beyond its candidates (62 px) | 2.7% | 0.1% | 1.0% |
| **near**: a free spot among the rings it tried (it stays on purpose for a moment) | 0.3% | 0.3% | 0.9% |
| **nowhere**: nothing free for this name alone, others would have to move | 0.1% | 0.9% | 0.9% |
| **gliding**: the placer has chosen another spot and the name is on its way | 0.4% | 0.5% | 0.3% |
| **blind**: the thing it lies on is not in the placer's world | 0.0% | 0.0% | 0.0% |
| *apart*: an overlap with a hidden thing's ghost and nothing else | 6.3% | 0.0% | 1.3% |

The instrument reads the placer's own answer a frame later than the tool reads the trace, hence 16.4 and 7.0
here where the baseline says 16.5 and 7.2.

## The causes, in the order of time on the stage (the app's lessons)

| share | what is seen | cause | what would mend it |
|---|---|---|---|
| 6.3% | a curve through, or a shape over, the faint name of a hidden thing | the checker leaves a ghost's body out of its picture and keeps its name and stroke; the placer gives a ghost's name the same rank as a shown one | a ghost's name and stroke are no ink to stand on, and a ghost's name gives way to a shown one. Counted apart until then |
| 3.9% | a filled shape's own name, written inside it, lies over the axis numbers that run through the shape, over another shape's edge or under dots dropped into it | an inside name is fixed at the shape's middle (`movableLabel`: role `inside` is never moved) | inside where there is room clear of what is drawn there, else outside, as other shapes' names are placed |
| 3.4% | two dots stacked on one value of a number line: the upper dot stands on the lower one's name | a number line's names keep their schema's place, above their own dot; a stack is not looked at | one name for a stack, or each above the whole stack |
| 3.3% | a curve or a shape's edge through a name, a name on a name, with clear room a little further out | crossing a line costs 120 and "nothing clean nearby" begins at 500, so a crossed name never looks at the far rings | try the far rings whenever the best near spot has any overlap |
| 2.7% | a name over the axis numbers, an arrow through a name, with clear room only further away | eight sides at five distances is all there is; near an axis every one of them lies on the numbers' band, a line or the stage's edge | more candidates for a thing on an axis (along the axis, across it), and a leader line when the name has to stand off |
| 2.6% | the name of a shaded area, in the area's middle, crossed by the area's own curve or by slices drawn on it | a region's name is fixed at its middle | placed inside the area at a spot clear of what is drawn on it, else beside it |
| 2.2% | a pointer's label (a label placed at a thing) over the axis numbers or under a curve | a pointer's label is placed by a rule of its own (`layoutPointers`: four sides, the first free one), which looks at neither curves nor the axis numbers | hand pointers to the placer, keeping their side order, or teach that rule the two things it does not see |
| 1.0% | an annotation's name (a brace's, a frame's) crossed by a shape | an annotation draws its own name at a fixed place | hand it to the placer with the annotation's side as first choice |
| 0.4% | a name crossed for a few tenths of a second while it moves | the placer has decided, the glide takes its time | belongs to the transitions (the stage that looks ahead) |

Eight frames were looked at, one or two for each of the six larger causes: each was what the instrument
said. Pointers' labels and annotations' names were not looked at. Two of the causes would hardly trouble an
eye: the ghosts, and a small name under a stacked dot.

## What it changes in the plan

- **The placer is not blind.** The plan guessed that the placer's world, built apart from the checker's
  picture, lacked things the checker judges. No overlap of things drawn in full comes from that: 0.0% in all
  three groups. Making the two one world is tidiness, not a fix, and moves to the end.
- **Most of the time is names the placer never moves** (11.3 of 16.4 points in the app's lessons, 13.5 of
  15.2 in the examples). The first work is to hand them over, kind by kind, in the order above.
- **A second, joint pass buys little today.** Names that find nothing free alone are 0.1% of moments in the
  app's lessons and 0.9% in the other two groups. Once the fixed names are the placer's too there will be
  more names competing: measure again then, before building it.
- **One small rule is worth a fifth of it**: the far rings.
- **The ghosts are a decision, not a placement problem**: whether a hidden thing's faint name is ink.

## Not known

- How much an eye minds each kind. The checker counts a small name under a dot the same as a curve through a
  word.
- A name on a name is charged to one of the two names (the first that is the placer's to move); which of the
  two should have given way is not told apart. 1.5% of moments in the app's lessons.
- Why the lessons of December draw so many more fixed names than the older ones (11.3% against 4.1%): they
  use more filled shapes with inside names, shaded areas and pointers; counted by class here, not by what
  the lessons were about.

## What building it found (2026-12-26, the same day)

The change is in the engine behind the switch `names` (`reports/Layout ahead preregistration.md` has its bar
and the result: one guard line missed, the switch off). What the diagnosis above had wrong or did not see:

- **"A free spot only further out than the placer looks" was mostly the placer's own stage.** Its bounds ended
  96 px above the stage's foot: the room the subtitles took before they had a band of their own under the
  frame. Every spot near a plot's x-axis was "off the stage" (a cost of 10,000 each), so a name down there
  went to whichever barred spot was least bad, often the axis numbers. With the stage to its foot that cause
  fell from 5.4% of moments to 0.4% in the app's lessons.
- **Looking further out the moment a line crosses a name makes names hop.** Round arrows that swing about one
  point a name stepped out, was crossed out there, and came back. It steps out only for a line that has come
  to rest across it (the part of the line inside the name's box unchanged for 0.3 s).
- **A rest after every move was tried and taken out.** "A name that has just moved stays a second" cut side
  changes by 40%, and left names standing crossed for up to a second in short lessons (seven lessons more
  than a point worse). Without it side changes are down a tenth in the app's lessons and level elsewhere.
- **An arrow's name past its tip is in the way of the next arrow.** Twice the arrow, drawn along it, runs
  through a name that stands past the first one's tip. Beside the tip, on either hand, turns with the arrow as
  well and is off its line.
- **A ghost was pushing shown names about.** As an obstacle for the placer a hidden thing's faint stroke kept
  names off good spots. With ghosts standing aside, names are stood on less; the checker counts a name on a
  ghost's stroke more often (ghost-only overlap 6.2% to 8.9% in the app's lessons), which is ink at an eighth
  of its strength under a name at full strength.
- **What a moving name costs.** Every move of a name is a few tenths of a second on its way, sometimes through
  something. Collisions under a second rose (129 to 133, 35 to 46, 321 to 340) while those of a second or more
  fell (30 to 22, 6 to 1, 34 to 24). Placing a name where nothing is about to arrive needs the stage to look
  ahead: the second change.

Still stood on with the switch on, in the app's lessons: a brace's name (0.8% of moments), a pointer's label
with no clear side of its four (0.8%), an enclosing box's name (0.2%).
