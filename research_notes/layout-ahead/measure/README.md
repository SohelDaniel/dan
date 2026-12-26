# Layout ahead: the baseline

How often things on the stage collide, and how often the layout moves a thing the script did not touch.
Measured before anything is built, so that a layout that looks ahead can be held against it.

## How

1. A scratch copy of the repository (`tools/scratch-copy.sh DIR`), `measure.patch` applied to its `main.cpp`,
   built. With `TUTOR_MEASURE=FILE` the layout report then writes down, ten times a second, what changed: the
   checker's score and messages, where each body and each view's frame is, and the lines of the scene's own
   readback. Without the variable the engine is as it was. Held on three scripts: the report's own samples
   and its timeline are the same with and without measuring.
2. `collect.sh ENGINE_DIR LESSONS_DIR OUT_DIR` plays every lesson (a chat's turns joined in order, one file
   a lesson, named `group-name.dan`).
3. `count.py OUT_DIR [--events N]` counts. Its head says what each word means.

Silent replays: the voice's word times are estimates and there is no pause between sentences. The verdict
is the checker's, not an eye's: three flagged moments were looked at in frames and each was what it said.

## The baseline (2026-12-26, the engine of release 1.5.1)

105 lessons, 358 minutes of stage time: 15 kept in the installed app, the 16 examples that come with it, 74
older kept lessons.

| | in the app (15) | examples (16) | older (74) | all |
|---|---|---|---|---|
| moments with an overlap | 22.9% | 15.3% | 9.1% | 13.3% |
| of them two bodies on each other | 1.6% | 0.2% | 0.8% | 1.0% |
| only a name, a pointer's label or the axis numbers | 21.3% | 15.1% | 8.3% | 12.4% |
| collisions under a second, a minute | 1.31 | 1.38 | 1.37 | 1.35 |
| of them as something arrives, changes or is moved | 93% | 94% | 88% | 90% |
| their mean length | 0.27 s | 0.27 s | 0.25 s | 0.26 s |
| lessons with a collision of a second or more | 11 of 15 | 3 of 16 | 21 of 74 | 35 of 105 |
| shuffles (moves without need), a minute | 1.25 | 1.30 | 1.58 | 1.46 |
| set off by an arrival | 53 of 98 | 16 of 33 | 139 of 256 | 208 of 387 |
| moments something arrives that push what is there | 30% | 28% | 37% | 34% |
| things moved in one, median; farthest travel, median | 2; 55 px | 3; 44 px | 3; 60 px | 3; 52 px |
| the whole picture resized | 8 | 5 | 22 | 35 |
| made in one step, not eased | 13 | 1 | 30 | 44 |

Shuffles are counted on the 97 lessons with no 3D view (a turning camera moves everything on purpose).

## What it says

- **Two different faults.** Brief collisions and shuffles happen at transitions: nine in ten brief collisions
  begin as something arrives, changes or is moved, and a third of the moments something arrives push what
  is already there. That is what looking ahead is for. Most of the time an overlap is on the stage, though,
  it is a name that stands on or under something and stays (in the app's lessons: a shape on a name 6.9% of
  all moments, a name on the axis numbers 5.3%, a curve through a name 5.0%, a dot on a name 3.9%). Looking
  ahead does not move a name; that is the label placer's.
- **The half-second report misses most brief collisions.** 410 of the 484 are shorter than half a second.
  `scripts/derivative.dan` reads a worst moment of 97.7 sampled every half second and 56.6 sampled every
  tenth.
- **The count of moves is careful, so low.** A thing is left out for a second after its own line, or any line
  it names, changed, and for three seconds after a camera, schema or scene line changed.
