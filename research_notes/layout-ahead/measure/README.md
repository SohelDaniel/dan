# Layout ahead: the baseline

How often things on the stage collide, how often a name is stood on, and how often the layout moves a thing
the script did not touch. Measured before anything is built, so that names that stand clear and a layout
that looks ahead can each be held against it. The bars written from it: `reports/Layout ahead
preregistration.md`. Why names are stood on: `../names.md`.

## How

The engine writes a trace of a played script and a tool counts it. Both are in the tree and under test.

```sh
./tutor F.dan --layout-report R.json --trace T     # ten samples a second: the checker's verdict, every body's box, the scene's own lines
node tools/transitions.mjs scripts/                # play and count every script of a folder
node tools/transitions.mjs --sessions DIR --name kept --kinds --events 10   # a folder of chats: a chat's turns joined in order are one lesson
make transitions                                   # every script against tests/golden/transitions.json
```

The head of `tools/transitions.mjs` says what each word means (an arrival, a collision, a move without need,
a shuffle, a jump, a ghost). `tests/transitions.mjs` holds the count on made-up traces with known answers:
each rule of the count, taken out, fails a test.

A trace changes nothing: the layout report is byte for byte the same with it. The same script gives the same
numbers every run, also the first time its formulas are typeset (that was not so before this work: off real
time a formula met for the first time was sized some frames late, so a first run moved things a second run
did not; the engine now waits for the typesetter there, and a test holds it).

Silent replays: the voice's word times are estimates and there is no pause between sentences. The verdict is
the checker's, not an eye's: eleven flagged moments were looked at in frames, and each was what it said. One
kind an eye would not mind is counted apart: an overlap with a hidden thing's ghost (below).

## The baseline (2026-12-26, the engine of release 1.5.1 with the typesetting fix)

105 lessons, 358 minutes of stage time: 15 kept in the installed app, the 16 examples that come with it, 74
older kept lessons.

| | in the app (15) | examples (16) | older (74) | all |
|---|---|---|---|---|
| moments with an overlap | 22.9% | 15.3% | 9.1% | 13.3% |
| of them two bodies on each other | 1.6% | 0.2% | 0.8% | 1.0% |
| only a name, a pointer's label or the axis numbers | 21.3% | 15.1% | 8.3% | 12.4% |
| **a name stood on, both things drawn in full** | **16.5%** | **15.2%** | **7.2%** | **10.3%** |
| an overlap with a hidden thing's ghost and nothing else | 6.1% | 0.0% | 1.3% | 2.5% |
| collisions under a second, a minute | 1.31 | 1.38 | 1.37 | 1.36 |
| of them as something arrives, changes or is moved | 93% | 94% | 88% | 90% |
| their mean length | 0.27 s | 0.27 s | 0.25 s | 0.26 s |
| lessons with a collision of a second or more | 11 of 15 | 3 of 16 | 21 of 74 | 35 of 105 |
| shuffles (moves without need), a minute | 1.25 | 1.26 | 1.55 | 1.44 |
| set off by an arrival | 53 of 98 | 16 of 32 | 139 of 252 | 208 of 382 |
| moments something arrives that push what is there | 30% | 28% | 37% | 34% |
| things moved in one, median; farthest travel, median | 2; 55 px | 3; 44 px | 3; 61 px | 3; 52 px |
| the whole picture resized | 8 | 4 | 18 | 30 |
| made in one step, not eased | 13 | 1 | 30 | 44 |

Shuffles are counted on the 97 lessons with no 3D view (a turning camera moves everything on purpose).

## What it says

- **Two different faults.** Brief collisions and shuffles happen at transitions: nine in ten brief collisions
  begin as something arrives, changes or is moved, and a third of the moments something arrives push what
  is already there. That is what looking ahead is for. Most of the time an overlap is on the stage, though,
  it is a name that stands on or under something and stays. Looking ahead does not move a name; that is the
  label placer's, and `../names.md` says which part of it.
- **A quarter of the name overlaps in the app's lessons are with a ghost.** A hidden thing stays as a faint
  ghost. The checker leaves a ghost's body out of the picture and still counts its name and its stroke, so a
  curve through a hidden point's faint name reads as an overlap for as long as the scene lasts. Counted apart
  from here on.
- **The half-second report misses most brief collisions.** A brief collision lasts 0.26 s on average: most
  are over before the report's next look. `scripts/derivative.dan` reads a worst moment of 97.7 sampled every half second and 56.6 sampled every
  tenth.
- **The count of moves is careful, so low.** A thing is left out for a second after its own line, or any line
  it names, changed, and for three seconds after a camera, schema or scene line changed.

## The diagnosis instrument

`names.patch` is a measuring build's change, never merged: with `TUTOR_NAMES=FILE` set, every overlap the
checker finds that has a name on one side is written down with what the label placer knew of it (the head of
`Engine::explainNames` in the patch says what each class means). `names.mjs DIR` sums the lines.

```sh
tools/scratch-copy.sh BOX && git -C BOX apply research_notes/layout-ahead/measure/names.patch && make -C BOX tutor
(cd BOX && TUTOR_NAMES=out/a.names ./tutor a.dan --layout-report out/a.json --trace out/a.trace)
node research_notes/layout-ahead/measure/names.mjs out --longest
```

Held: with the patch applied, a lesson's trace is the same with the variable set, unset, and on the plain
engine.
