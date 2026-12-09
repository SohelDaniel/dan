# The board: what the stage wrote, kept beside it

2026-12-09. Research and a design, nothing built. It follows `research_notes/doing/notes.md`, section 7: an
explanation loses the learner where formulas arrive, and of 357 formula steps in the kept answers 216 replace
what stood. Keeping more on the stage would crowd the picture. The idea here: the stage introduces, and a board
beside it remembers.

Outside claims are search summaries unless marked.

## 1. What others found

- **What disappears costs memory.** The transient information effect (Sweller and colleagues): when a
  presentation replaces what it showed, the learner has to hold the old in mind, and a permanent form of the
  same content teaches better; animation beat still pictures for short stretches and not for long ones (Wong,
  Leahy, Marcus, Sweller 2012). What reduces it: pieces at the learner's pace, and the earlier material kept
  in view.
- **A board that is not erased.** Bansho, the board writing of Japanese mathematics lessons: the board is
  planned ahead, rarely erased, and at the lesson's end is a record of the whole lesson (Yoshida's case study,
  through a summary).
- **Notes made from a board-style video.** Visual Transcripts (Shin, Berthouzoz, Li, Durand 2015) turns such a
  video into a page of what was written, each figure a link to its moment and to its step-by-step build;
  people did best with it on tasks of finding something.
- **Help that waits to be asked for is often not used.** Aleven and others (2003): learners ignore on-demand
  help, and those with less prior knowledge use it worst. A tab nobody opens helps nobody.
- **Looking in two places has a price.** Split attention (Ginns 2006: d 0.85; later work mixed, strongest for
  hard material): a label far from its thing makes the learner search and hold.

**What follows for a design.** Keep what was written (the first three). Bring it to the learner at the moment
it is used, do not wait for a click (the fourth). Leave the explaining on the stage, where a symbol stands by
its thing; the board is memory, not a second place to look while something is explained (the fifth).

## 2. The design

The lesson's pane has two tabs, Parts and Transcript. A third between them: **Board**. Parts is what is
planned, Board what was written, Transcript what was said.

**Step 1: the engine keeps what the stage wrote. The tutor writes nothing new.**

- One card for each formula of the lesson (a `tex` mark), in the order written. A card has a row for each line
  the formula has held: a state is split where it is spaced apart (`\qquad`), and a row that only repeats the
  result of an earlier row with the same left side is left out. So a formula that was replaced three times is
  one card of its lines, the worked numbers above the general letters.
- A row that is on the stage now is lit. A row whose formula the pointer goes to is lit for that sentence.
- A click on a row plays the sentence that wrote it (the stage already knows where a thing was introduced).
- The learner removes a card, puts it back, or keeps one on top. That is theirs, kept with the chat.
- With the pane closed, the header's button says how many cards there are.
- It works for every lesson already made: nothing in a script changes.

*Who decides.* The engine. A run with no window prints the board of a script (each formula, its rows, the
spoken line each arrived at, the colour of each named part); the server keeps it with the parts; the page
draws a row with the stage's own typesetter and the look's colours. Live, the stage says when the pointer
goes to a formula.

*Free with it, possibly.* The engine holds the rule a curve is drawn from, also when the tutor never wrote it
as a formula. A card could say it.

**Step 2: the tutor learns one line, measured first.**

- `define "The normal distribution" tex="…" where="μ: the middle; σ: the spread"`: a line that draws nothing,
  like `tool`. It is a card under "This lesson leans on": a definition in a course's own letters, each letter
  said, costing the stage no room and the voice no time.
- A sentence that points at it (`[name]`) lights the card. With the pane closed, the card shows for that
  sentence in the row under the stage, which is there already and keeps its height.
- With it, two habits: a symbol wears the colour of its thing in the picture, and a plain word is joined once
  to the letter a course writes.
- Adopted only against a bar written first, on the formula lessons regenerated: the tutor uses the line
  where a lesson leans on a definition and not elsewhere, every scene checks clean, and the lessons are no
  longer.

## 3. Held against the axioms

| | |
|---|---|
| Pixels are the engine's | The model gives no place, size or colour. A card is what the engine says the stage wrote. |
| Identity | One card for a formula, by its id. A formula that changes gets a row, never a second card. A learner who removes a card removes nothing from the scene. |
| Structure | No scale is touched. Order is the order written. |
| Zero | Nothing new on the stage. A card shows only what the script wrote, in the stage's colours. Like the pointer and the hover it is not ink: not in the checker, a cover, a video, or the picture the model is sent. |
| Continuity | A row comes in eased; a light fades. |
| Bounded focus | A light lasts its sentence. |
| Decodability | The board is a function of the script: the same script, the same board. Step 2's line is printed by the readback as the other lines about a lesson are. |

**What would break them, and is not proposed.** A second stage the tutor draws on freely. A board that changes
the lesson or is sent to the model. A definition shown on the board only: a saved video has no board, so the
stage still introduces what the board then keeps.

## 4. What could go wrong

- *Nobody opens it.* The count on the button, the lights, and in step 2 the card that comes to the row under
  the stage.
- *Two places to look.* The link between a symbol and its thing stays on the stage. The board answers "what
  was that again", not "what does this mean".
- *Noise.* A caption written as a formula becomes a card. It can be removed; a long card folds its older rows.
- *Room.* The pane is 348 px and the stage is fitted to what is left: the pane is the learner's to open.

## 5. Before building

Tests that fail first: the rows of a formula that was replaced, re-marked and morphed; a row lit while on the
stage; the board of every kept answer with a formula made without a fault; every golden row the same (nothing
on the stage changes); the page and the server have it; the hidden app shows a card lit.

**Not known.** Whether a learner looks at it. How a card of a long derivation reads at 348 px. Whether the
tutor uses `define` with judgement.

## Sources

- Wong, Leahy, Marcus, Sweller. Cognitive load theory, the transient information effect and e-learning.
  Learning and Instruction 2012. https://doi.org/10.1007/s11251-015-9362-9 (related; summaries)
- The transient information principle in multimedia learning. Cambridge Handbook of Multimedia Learning.
  https://www.cambridge.org/core/services/aop-cambridge-core/content/view/670D96C3B9520320CE558AA855A49EE9
  (summary)
- Yoshida. Bansho (a slide deck summarising his 1999 case study).
  https://www.lessonstudygroup.net/lg/conference/677556476.pdf (summary)
- Shin, Berthouzoz, Li, Durand. Visual Transcripts: lecture notes from blackboard-style lecture videos. ACM
  TOG 2015. https://people.csail.mit.edu/hishin/projects/visual_transcripts/abstract.html (abstract)
- Aleven, Stahl, Schworm, Fischer, Wallace. Help seeking and help design in interactive learning
  environments. Review of Educational Research 2003.
  https://journals.sagepub.com/doi/abs/10.3102/00346543073003277 (abstract and later summaries)
- Beege and others. Spatial continuity effect vs. spatial contiguity failure. Frontiers in Education 2019.
  https://doi.org/10.3389/feduc.2019.00086 (summary; cites Ginns 2006)
