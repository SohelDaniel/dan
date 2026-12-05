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
