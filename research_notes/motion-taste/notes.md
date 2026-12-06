# Motion, pace and "look here": an audit, 2026-12-05

The user, after the one-app build: are the foundations (the axioms) untouched; the stage's pace and flow feel
like Manim's, so what motion fits Dan itself; and the pointer is overdone: why does the tutor not zoom in and
out to show focus? Asked for: an audit and a plan, no code before it is discussed. **Nothing here is decided.**

## 1. The build against the axioms (19 commits, `origin/main..fde7879`)

Engine lines changed: where colours come from (a theme), three lines that draw nothing (`part`, `tool`,
`answer`), the player's controls (`place`, `seekSay`, `#!play` …), the window's own key hints off in the app,
`--cover`, a wash for surfaces on paper, small writing kept legible. Not changed: layout, placement, the placer
and checker, the parser of marks, links, morphs and focus, pacing, binding, the camera, fields, trails. The
golden layout baselines were not touched (97.3 over 53 scripts before and after); every suite passes as before
(`make append`'s four known differences are the stale lint comment).

- Identity, Structure, Bounded focus: no line changed.
- Zero: changed on purpose. The ten colours were found again so they stay apart for colour-blind eyes (a test
  fails a look that does not); "here, now" has its own colour (`accent`) where it used to share a script's
  yellow. Two things to know: the order hues are given to kinds changed (an old lesson's third kind is teal
  where it was green: one kind still has one hue), and on paper small writing in a pale colour is mixed toward
  the ink, so a yellow thing's name is a darker ochre than the thing.
- Continuity: no change to how a script's changes are drawn. Two things the learner does are cuts: a change of
  look, and a click on the timeline (the stage is rebuilt at that sentence, as lecture mode's seek did).
- Decodability: no change, and leaned on more: a part played again starts from the readback of the parts
  before it. `part`, `tool` and `answer` are not in the readback, as `Say` is not: they are not the picture.
- Nothing was added that places a thing, and nothing about motion was put into the prompt.

## 2. Why it feels like Manim: we set it to 3Blue1Brown's numbers

`docs/3b1b-habits.md` (October) measured his films and the engine took the table: an entrance fades and grows
in over 1 s (engine.cpp: "an entrance takes 1 s (3Blue1Brown's fades run 1 to 2 s)"), a `send` takes 1 s on an
arc, `indicate` 1.1 s, a stagger lags 0.15 s, a formula step rests 1 s, every position glides on one
exponential ease, the title starts large in the middle and goes to the corner in 0.6 s. The toolbox's moves were
mined from his code too. A thing cued on a word starts on the word and is fully there a second later. The one
place with a tempo of its own is `markup/pace.cpp`: a formula read aloud arrives term by term, each in 0.25 s,
on its word.

## 3. "Look here": what the stage has, and what the tutor uses

Counted over the user's 81 real answers (928 spoken lines); since the pointing habit of 2026-11-29: 33 answers,
345 lines.

| means | in the language | used |
|---|---|---|
| the pointer (`[id]`) | everywhere | 36% of sentences; 53% since the habit; the engine's guesses come on top |
| `focus` (the rest dims for a sentence: axiom 5) | everywhere | 0 lines in 81 answers; the prompt has no habit for it |
| `camera zoom= on=` | `axes` and `plane` only | 13 lines in 10 answers; in a `free` scene: "camera: needs an axes or plane scene" |

3Blue1Brown, from the same mining: emphasis effects are under 2 of 100 steps. He directs the eye by what
arrives and moves. Frames of the three on today's engine: `.tutor_cache/app/look-here-today.png`.

## 4. Sources (opened: no, unless said; search summaries)

- Jarodzka et al. 2013 (already in `research_notes/learner-interface/pointer.md`, from a review): first look at
  the relevant place after 1236 ms with a spotlight (the rest blurred), 1530 ms with a dot, 1632 ms with
  neither; interpretation 69%, 74%, 67%.
- Boucheix & Lowe 2010, Learning and Instruction: a cue inside the picture (colour spreading through the part)
  gave better comprehension than arrows or none; the gain depended on the cue coming with the event.
  https://espace.curtin.edu.au/handle/20.500.11937/12922
- Amadieu, Mariné & Laimay 2011, Computers in Human Behavior (abstract): a zoom on each step of a process, 36
  students; recall rose with and without it, understanding of how the parts cause each other only with it.
- de Koning et al. 2009, Educational Psychology Review: results for cues in animations are mixed.
  https://link.springer.com/article/10.1007/s10648-009-9098-7
- Cockburn, Karlson & Bederson 2008, ACM Computing Surveys (from a lecture's summary): zooming separates the
  detail from its context in time; an animated move between them helps and does not remove the cost.
- Heer & Robertson 2007, InfoVis: animated transitions between charts help people keep track of things and
  values; simple staging was preferred (the second from a summary). https://idl.uw.edu/papers/animated-transitions
- McNeill's rule of gesture and speech: the stroke of a gesture comes before or ends at the stressed syllable,
  never after it; Loehr 2012: gesture peaks and pitch accents about 17 ms apart on average.
  https://www.ncbi.nlm.nih.gov/pmc/articles/PMC11002957/
- Not found: any study of a zoom against a spotlight against a pointer on the same material; any study of
  motion timed to a narrator's words.

## 5. The view given to the user (proposed, not decided)

Dan differs from Manim in two ways that should set its taste. A script says what there is, not how it moves, so
motion is what a change of state looks like (the family of animated transitions in charts and interfaces, which
are quick, staged and asymmetric), and the engine has the voice's word times while it draws, which no film
rendered before its narration has.

1. **It lands on the word.** An arrival is a gesture's stroke: it ends on its word, takes about a quarter of a
   second, and then the stage is still until the next stroke. Room is made first, then the thing lands.
2. **Lean in, step back.** One picture for a lesson; the voice leans in to a part (the frame moves toward it,
   the rest recedes) for a sentence and steps back. Bounded like `focus`. It is a view, not a scale.
3. **The stage chooses how to say "look here".** `[id]` means "the voice is on this", and the engine picks the
   quietest means: nothing when the thing has just arrived, light when it is named, a lean-in when it is small
   in a crowd, and the pointer only where a finger has a shape to trace (along a curve, from this to that).

Axioms: 1 and 3 stay inside Continuity (eased, only quicker); 2 extends Bounded focus to the frame and needs the
camera's care with Structure (a view moves, a scale never does). Not known: whether text and formulas stay
sharp at 1.5 to 2 times (labels come from a 64 px atlas; formulas are pictures), and how quick is too quick.

First step proposed: one real lesson rendered with its voice three ways in a scratch copy (today; landing on
the word; that with light and lean-in and a rare pointer), for the user to watch side by side.

## 6. The study: one real lesson, four ways (2026-12-06)

The user said yes to the first step and to taking time over it. What was done, what the frames show, and what
they do not.

**The rig.** One part of one of the user's real lessons (14 spoken lines, 107 s, a `free` scene: a card of
code, two arrays of two cells, a formula that changes once, a label that is crossed out and later replaced),
recorded with its real voice from the cache (`--record`, Folio by night, nothing asked of Inworld), four times
from one scratch build. The build is the engine at commit 615b17b plus `study.patch` (beside this file: 364
lines over seven files, read from `TUTOR_MOTION`; it is a study, never merged, its own tests not written; a fifth
variant, `rest`, was added to it later the same day and is described in `research_notes/interaction/notes.md`,
section 7, which makes the patch 387 lines):

| variant | what it changes |
|---|---|
| today | nothing |
| `land` | an entrance takes 0.25 s where it took 1 s; a cue's lines start 0.2 s before their word, and a thing waiting for a pointed word 0.22 s before it, so both are there on the word; a re-mark, a morphed text and a `send` run 1.8 times as fast; a stagger lags 0.07 s where it lagged 0.15 s; the title settles in 0.35 s |
| `lean` | `land`, and "look here" by the quietest means. Nothing for a thing that arrived in the last 1.2 s. Otherwise light: the thing is lit and the rest recedes to 0.55 (an array's other cells to 0.6), softer than `focus` (0.2). The view leans in, up to 1.4 times, to what the sentence has pointed at so far, only while the whole picture (every body, name and line) still fits the stage, and never for one of the engine's guesses. The dot is drawn only where it traces a stroke or an outline |
| `zoom` | `lean`, but the view goes in (up to 1.35 times) whether or not the picture then fits: the far side may leave the frame |

The recordings are the user's lesson, so they are not in the repository: `.tutor_cache/app/motion-today.mp4`,
`-land.mp4`, `-lean.mp4`, `-zoom.mp4`, and a sheet of frames from all four, `.tutor_cache/app/motion-sheet.png`.

**What the frames show** (read by the engineer, about 120 frames; the user's eye and ear have not judged).

1. *Landing on the word is plainly better, and costs nothing in time.* On the word that names a new array,
   today the array is half faded in and the dot is still flying to it; with `land` it stands there. On the
   cued word that changes a cell, today the cell is empty on the word and for about half a second after; with
   `land` the number is in it. All four recordings are the same length to within 0.9 s (106.9 s today, 106.05 s
   the others): the lesson's pace is the voice's, and what goes is the lag, not time.
2. *Light can take the dot's place on boxes, with four guards that had to be found.* In `lean` no dot is drawn
   in this lesson at all (nothing in it is a stroke). A sentence that points at four things in four seconds
   still hops four times, but a hop of light is a change of brightness in place, where the dot crossed the
   stage each time. What made light wrong until it was guarded: (a) a thing that is changing must not recede
   (a formula morphed while dimmed); (b) a formula the sentence reads aloud must stay lit whatever the script
   points at, because the script points at the cells the numbers come from while the voice says the sum (the
   study reuses pace.cpp's test: two or more of its numbers and symbols said in order); (c) what has only just
   arrived needs nothing; (d) nothing for a thing that has been hidden. The engine's guesses light things too,
   and a wrong guess now costs a dimmed stage, not a stray dot: the bar for a guess goes up, not down.
3. *With one thing on the stage, light says nothing.* The lesson's first two pointers are at a line of code
   while it is alone on the stage: there is nothing to recede, so `lean` shows no cue where today's dot
   underlined the line. Tracing under a line of writing probably stays the pointer's.
4. *The lean-in is rare, because the engine already fits the picture to the stage.* Allowed only while the
   whole picture still fits, it happened once in fourteen sentences: two cells pointed at while the stage held
   three things (1.4 times). Once the formula stood, the picture had no room left. Where it happened it reads
   well: the cells are large and lit, the card still whole. It would matter more on a picture with many small
   things (a graph, a long array, a plot's detail), and none was tried.
5. *A zoom that may cut the picture is only as good as what the engine knows the sentence is about.* The first
   `zoom` build went in on a cell while the voice read the formula beside it, and cut the formula at the edge
   of the frame. With guards (a) and (b) joining what the view must keep, `zoom` no longer does that, and in
   this lesson it then differs from `lean` by a few percent of scale and nothing else. Its remaining freedom
   is exactly the case where it would hide something nobody told it about.
6. *At 1.4 times the writing stays clean*: read in one full-size frame (1280 wide), the cells' numbers, the
   card's code and the names under the cells have no blur or jagged edge.

**A fault found in today's engine on the way, fixed apart from the study**: a cued `hide` took the pointer to
the thing being hidden (docs/history.md, 2026-12-06). Also seen and left: a cued step's `with` lines are not
asked what they changed, so the one line of code that changed on a word got no pointer and no light.

**Not known.** Everything a still cannot show: whether 0.25 s feels crisp or abrupt for a large thing, whether
the light's hops are calm or a flicker, whether stepping back at 4.5 a second is felt as a wobble. One lesson,
a small `free` scene: no plot (the study does not move a plot's clip rectangle with the view), no 3D, no graph,
no long formula, no stagger of many things. A formula under the lean-in was never seen (the one lean-in came
before the formula), and formulas are pictures where labels are a 64 px atlas; nobody has looked on a Retina
window.

**The engineer's view after it** (for the user to overrule after watching):
- Build `land` properly: it is constants and the cue's lead, it is the clearest gain, and it keeps every
  axiom (Continuity: still eased, only quicker). It moves the golden samples, so it is a re-baseline on purpose.
- Replace the dot by light for anything that is its box, with the four guards, and keep the pointer for what a
  finger traces: a stroke, an outline, under a line of writing, and from this to that. `[id]` keeps its meaning;
  the script writes nothing new.
- Build the lean-in only as part of that, only while the whole picture fits. Do not build the zoom that cuts.
  This is the view of section 5 with its second point made smaller: on this stage the frame has little room
  to move, and the light does most of the work the user wanted from a zoom.
- Before any of it: the user watches the four, and a second lesson of another kind (a plot, a graph) is
  recorded the same way, because one small lesson chose these numbers.
