# Relations: saying how a thing stands, not where it is

2026-12-09. What was asked: make Dan less like code and more like language (fewer "a circle at x = 3.5,
y = 6"), by adding relationships, within the axioms; see what can be done about the wait before an answer;
give the learner more to do; and two research questions: a renderer of our own, perhaps with a neural network
in it, and what "real colours and sounds" would mean.

Outside claims below are search summaries unless marked *opened*. Every measurement on the tutor is one run a
question (Opus, long thinking, first answers), read by the person who built the thing measured.

## 1. Where the typed numbers were

The morning's test (`research_notes/reach/notes.md`) asked 26 questions whose textbook picture Dan has no schema
for. 19 answers drew on a blank plane by typed coordinates. Counted in those scenes: no link in any of them;
kinds used: dot 226, line 152, circle 45, label 38, rect 27, polygon 17, path 12, vector 11, angle 6. The
numbers were of three sorts:

1. **A place that follows from other places**: the midpoint of a side, where two lines cross, a circle through
   a point. The tutor worked each out in its head and typed the result. Nothing held the result to its cause:
   move a corner and the "midpoint" stays where it was.
2. **A structure with no flow**: a ring of atoms, a loop of wire, five points all joined. `schema graph` laid
   everything out as a flow, so a ring came out as a row with an arc back, and the tutor typed a hexagon.
3. **A layout that is the subject**: the chambers of a heart, a lens in front of a retina, a mountain by a sea.
   Where things are is what is being taught.

The first two are structure the script could state. The third is not (section 5).

## 2. What was built

**Places built from other things** (`markup/relate.cpp`, `markup/place/construct.*`).

```
mark M dot between=[A,B]            # halfway; t=0.25 a quarter of the way from A
mark X dot meet=[s,t]               # where two strokes cross (side=top|bottom|left|right when they cross twice)
mark F dot foot=[P,s]               # the point of s nearest P
mark c circle at=O through=A        # a circle by its centre and a point on it
mark r line from=O through=P        # a ray: from O, through P, on to the edge of the view
mark t polygon pts=[A,B,C]          # a shape by its corners' names
link s line A -- B                  # a side between two named points is a link
```

A built thing's coordinates are asked of the engine the way a rider's on a curve are, so everything that reads a
place (layout, the checker, the hover, a learner's drag, the readback, `{M.x}` in a sentence) works unchanged.
A line is infinite for crossing; a curve or a polygon is as drawn. A relation with no answer (two circles that
do not cross, a name that is not on the stage, a circle of relations) is said in a `relation:` lint and the
thing has no place.

**Links with no direction to flow in** (`markup/place/net.*`). When every link of a graph is a plain connection,
or the arrows make one loop through everything they join, things stand by how they are joined: stress
majorization (Gansner, Koren and North 2004, the method behind Graphviz's neato), started from a circle in the
order the links are walked, the first thing declared at the top. A plain chain is a row. A flow with a first
step, and anything in lanes, is laid out as before.

**With them.** A line or an arrow is named only by its label (of 32 strokes real lessons left unlabelled, 25
had a handle for an id, and each was written on the stage). A thing placed in terms of another
(`x={B.x + s*(M.x - B.x)}`) is related to it, so the two may meet. `circle at=O` used to be drawn at the origin
whatever O was; it is now at O.

**Taught**: a paragraph and a block in the language reference, two toolbox moves (a figure built from its own
points; joined with no first step), two example scripts (`scripts/bisect-angle.dan`,
`scripts/benzene-ring.dan`).

## 3. The axioms

- *Pixels are the engine's.* A relation gives no number at all; the engine works the place out.
- *Position comes from structure.* This is that rule reaching the blank plane, where it did not apply.
- *Identity.* A built point is a mark like any other: re-marked in place, never deleted.
- *Structure.* Scales are still fixed by the prescan, which reads a built place as it reads any other.
- *Zero.* A built thing may touch what it is built from, and only that: the checker's allowance is the
  relation the script wrote. A ring's links run straight between the two they join, through nothing.
- *Continuity.* Move a starting point and everything built from it follows in the same eased frame.
- *Decodability.* The readback prints the relation as written, with the place it gave as a comment; `--check`
  re-reads it to the same scene.

What bends: nothing. What is new to keep in mind: a thing's place can now hang on another's, so a circle of
relations is possible; it is bounded (24 deep, 20,000 steps an asking) and linted.

## 4. Does the tutor use them, and use them right?

The bar, written before the answers were read: every scene decodable; relation words in at least 5 of the 7
geometry answers; no `relation:` lint in at least 6 of 7; numbers typed down by a third or more on the three
questions asked both mornings (halving an angle, a straw in water, the eye); the two controls (a beat between
two notes, a proof in algebra) not pushed into relations; each figure right by eye.

| question | numbers typed, before | after | relation words | links | check |
|---|---|---|---|---|---|
| halve an angle | 98 | 17 | meet 3, through 1, named corners 4, at 3 | 6 | clean |
| a straw in water | 60 | 34 | none | 0 | clean |
| the eye | 70 | 109 | none | 0 | 1 warning |
| the medians | | 23 | between 4, named corners | 3 | clean |
| circle through three points | | 25 | between 2, meet 1, through 1, at 1 | 4 | clean |
| the angle in a half-circle | | 27 | named corners 7 | 8 | clean |
| a mirror | | 38 | named corners 2 | 2 | clean |
| two notes (control) | 20 | 21 | none | 0 | clean |
| root 2 (control) | 105 | 95 | one square by its corners | 1 | clean |

Met: all nine decodable, relation words in 5 of 7, no `relation:` lint in any, both controls left alone, the
figures right by eye. **Not met on one**: the eye typed more numbers than before, not fewer.

After the ring layout was taught, six more:

| question | numbers typed, before | after | how it was drawn | seconds, before | after |
|---|---|---|---|---|---|
| five points all joined | 97 | 14 | plane, 13 links between named dots, one `meet` | 112 | 61 |
| benzene | 90 | 15 | graph, 17 links, no coordinates | 71 | 67 |
| the heart | 82 | 76 | plane, typed boxes | 96 | 75 |
| a circuit two ways | 180 | 279 | plane, typed wires | 89 | 89 |
| the water cycle | | 69 | plane, a landscape | | 64 |
| the medians, again | | 33 | `between` 5, a corner on a learner's slider | | 101 |

The second medians answer first failed its check: three weights were placed in terms of the corners they start
on and were linted as coinciding with them. That led to the rule above (placed in terms of a thing is related to
it); with it the answer checks clean.

**What this says.** For constructions and for molecules the tutor took the words up at once and used them
correctly: no fault in fifteen answers. For optics, anatomy and circuit diagrams it still types.

## 5. What is still typed, and what would help

- **A ray at an angle.** Refraction and reflection need "from here, at this angle to that line". There is no
  word for it; the tutor computes the far end.
- **A thing travelling round a shape.** Current in a circuit was eight dots each placed by a nested `if` over
  the four sides of a rectangle. A rider on a closed shape (`on=loop t=…`, as on a curve today) would be one
  line.
- **A part on a wire.** `between=[P,Q]` already seats a bulb on its wire; the tutor did not think of it for a
  circuit. An example would teach it.
- **A layout that is the subject** (a heart, an eye, a landscape) stays typed. A relation there would be a
  placement word ("left of", "below"), which the axioms retired on purpose: such words say nothing about the
  thing. The honest lever is a small set of named figures, not more words.
- Seen and left: a label written `label="{-you.x} m"` shows its braces (only a formula's `\val{}` and a
  sentence's `{expr}` are worked out); a circle is always filled, so a compass arc is a faint disc; link labels
  on a ring can sit on a box.

## 6. The wait before an answer

Read from the usage log (58 calls): the first text of an answer arrives a median 38.9 s after the question
(9.0 to 99.7), the whole call 56.1 s. It is thinking: a median 3,746 thinking tokens at about 94 a second.
A prompt not in the cache costs about 16 s more (median 52.2 s against 36.4 s). A part made ahead is ready in
33 s; "Explain again", which asks for quick thinking, in 6.6 s.

One experiment: eight of the hard questions asked again with medium thinking instead of long. Median whole
call 86.0 s to 47.2 s (in all 682 s to 409 s). By eye the pictures are of the same kind. Two were worse: one
went from no axiom warning to three, one from a worst layout moment of 100 to 52.5. Eight questions, one run:
enough to say it is worth a proper trial, not enough to switch on. Every habit in the prompt was measured with
long thinking.

Relations help a little by themselves: a scene with fewer numbers is shorter to write (five points all joined:
112 s to 61 s; a straw in water 92 s to 59 s), though not always (the eye 83 s to 94 s).

Research (summaries): Nielsen's limits (0.1 s feels instant, 1 s keeps the thought, 10 s keeps attention)
put any answer of 40 s outside what a reader waits through without something to watch; filler talk shortens a
felt wait past about four seconds and can make the speaker seem less able.

## 7. More for the learner to do

**Built**: a starting point of a figure given a learner's number is theirs to drag, and everything built from
it follows (the engine already let a hand move a thing drawn from a learner's number; relations make a whole
construction such a thing). The tutor used it unprompted in its second medians answer. Tried through the
test's hand in a hidden window; not under a real hand.

**Designed, not built: a goal the stage checks.** One line, `goal "Make the line pass through the point"
when={abs(m*2 + b - 3) < 0.05}`, that draws nothing. The stage shows the sentence by the slider and a tick
when the learner's own move makes it true; the tutor hears of it with the next message. The lesson never
waits for it. At most one a part. It is checked by the engine, on the learner's own numbers, in the moment.

Research (summaries): PhET's "implicit scaffolding" (Podolefsky, Moore and Perkins 2013): guidance built into
what a simulation lets you move, and a prediction made before it is tested, do more than instructions beside
it; watching feels like learning and is the weakest way (Deslauriers et al. 2019).

## 8. A renderer of our own, and a neural one

Dan is already real time: the stage is drawn sixty times a second from the scene, live. A video file exists
only when Save video is pressed.

**A renderer written for Dan.** raylib gives a window, input, sound and a way to draw triangles. What a
renderer of our own would add is quality in the marks themselves: every shape drawn from its mathematical
description in a shader (signed distance fields), so edges are smooth at any size; text drawn from its outlines
on the graphics card (Slug: its patent was given to the public domain on 2026-03-17, with reference shaders;
or multi-channel distance fields, which round corners when enlarged). That is a drawing layer, and it can be
written on top of raylib's own shader support, kind by kind, with the layout baselines unchanged at each step.

Replacing raylib whole (sokol, bgfx, SDL3's GPU layer, Dawn or wgpu, Skia Graphite, Rive's renderer, Vello,
ThorVG) means writing all drawing again, on both systems, for the same picture. The one reason that would
force it is OpenGL leaving the Mac: Apple deprecated it in 2018 and the macOS 26 release notes say it "still
remains in the SDK" (*opened*). No removal is announced.

**A neural network as the renderer.** The systems that draw frames with a network (GameNGen: a game at about
20 frames a second on one accelerator, with visible faults in small details; Oasis: 20 frames on a data-centre
card; Genie 3: 24 frames, consistent for minutes, text legible only when prompted) cannot promise that the
picture is the script. Small writing blurs, a number can change between frames, and what left the view is
forgotten. Each is the opposite of an axiom here: decodability, identity, nothing without a meaning.
Learned graph layout (DeepGD, CoRe-GD) does not beat the classical methods Dan now uses.

Where a small learned model could fit without breaking anything: as a judge, never as the hand. Scoring which
of several legal layouts reads best, or where a label is least in the way, with the engine still drawing and
the checker still deciding what is allowed. That needs examples of good and bad that do not exist yet.

## 9. Real colours and sounds

**Colour as a value.** Today a colour is a name from a list of ten, used to tell kinds apart. "Real" colour
would be a colour worked out: `color={mix(red, green, t)}`, a wavelength, a temperature. Two things have to be
right for that to teach rather than mislead. Mixing light must be done on light: the numbers in a screen
colour are not proportional to light, and averaging them gives a dark brown between red and green where the
light gives yellow. And a gradient that should look even has to be stepped in a space built on perception
(OKLab, Ottosson 2020). Found on the way: an unknown colour written today is taken for a category, silently.

**Sound as a value.** The stage has a sound device and plays only the voice. "Real" sound would be a tone the
engine makes from the scene's numbers: `tone f=440`, two together, a slider on one. Then the question "why do
some notes sound good together" is heard: two tones close in pitch beat, and the roughness is what the ear
calls dissonance (Plomp and Levelt 1965: it follows how close the partials are, measured against the ear's
critical band, more than the ratio of the numbers). The morning's answer to that question drew the beat as a
curve; the learner heard nothing.

Both are values the engine works out from what the script states, which is the rule the value kernel already
set. Neither is built.

## 10. Beside the answers from before: do they look as good?

The same three questions, the answer from before relations beside the answer after, last frames
(the sheet is not in the repository; the scenes are one run each).

- *Halving an angle.* Before: short compass arcs drawn as typed curves, and eight handles written on the stage
  ("RB", "SA", "Arc1", "R1"). After: no stray names, the reason written as a formula on top; but each compass
  circle was a filled disc, three of them over one another. **Fixed**: a circle built on a point (`at=O` with
  `r=` or `through=`) is a compass's line and is drawn as its outline. What is still different: whole circles
  where there were short arcs. An arc is not a relation yet.
- *Five points all joined.* Before: a pentagon with twelve handles on it and two loops. After: a nested
  triangle, the one crossing in red, five letters. Cleaner.
- *Benzene.* Before: a typed hexagon with a circle in it beside a bar chart. After: a graph of twelve boxes with
  labelled bonds. Correct, and busier: large two-line boxes, link labels on top of boxes. The ring was also an
  oval, because a network drawn smaller to fit was always widened. **Fixed**: it keeps its shape unless two
  things would stand too near to see the link between them (these twelve boxes still do, so this answer is
  still an oval). Not better than before.

Nothing was taken away: typed coordinates, curves and arcs are all still there, and the tutor chooses. One
sentence of the teaching did cut into that (the move said never to place a ring by hand) and was reworded:
when the look itself is the lesson, the tutor draws it as it would have. None of the 181 real answers on this
machine has a graph the ring layout takes, so no lesson of before is laid out differently. One thing does
change in old lessons: a line or an arrow with no label no longer shows its id.

What is new and was not possible before: a figure that holds together when one of its points moves.

## 11. A piece inside the engine, trained for Dan, that pushes the tutor

The question, as read here: not a network that draws, but a learned piece inside Dan's own engine, trained
only for Dan, that takes on part of the job so the big model can do more with the markup, faster and better
than a general library allows.

**What a general library costs a model is well measured, by others.** Systems that have a model write code
for Manim find the same wall: the code runs and the picture is wrong. TheoremExplainAgent (ACL 2025): most
videos have misaligned text, overlapping shapes, uneven sizes. OmniManim (2026): spatial layout failure is
"a fundamental bottleneck", also with several agents. PRISM (2026) names it the gap between executing and
rendering well. Their cures are a layout plan before the code, or checks fed back: MoVer (SIGGRAPH 2025), a
verification language whose failures go back to the model, takes correct animations from 58.8% to 93.6%; SGA
(2026) finds exact bounding-box checks improve layout where a vision model's critique is coarse and not
repeatable. All summaries.

Dan already stands on the far side of that wall: the model places nothing, the engine lays out and checks.
And that layer is not raylib. Counted: about 240 calls to raylib in 21,400 lines of engine. The model never
speaks to raylib; it speaks to the language. So what pushes the model is the language's level, and that is
measured here (section 4: 97 numbers to 14, 112 s to 61 s). Others see the same in small: a grammar reshaped
for models (SimPy, ISSTA 2024) cuts 10 to 35% of the tokens for the same program.

**Where a learned piece could sit, by what it would give.**

1. *Something that answers at once while the tutor thinks.* The Talker-Reasoner split (DeepMind, 2024): a
   fast part keeps the exchange going, a slow part reasons, a shared memory between them. For Dan: an opening
   (the question said back, the thing put on the stage) from a call with quick thinking, measured here at 6.6
   s for "Explain again", while the long-thinking call prepares the lesson and is told what the opening
   showed. The felt wait goes from about 39 s to about 7. It needs no trained network to try; a small trained
   one could take the fast seat later. The risk is the seam: the lesson must continue from an opening it did
   not write (parts made ahead solved the same seam with a fork).
2. *A judge of taste.* UIClip (UIST 2024): CLIP trained on ranked screenshots scores an interface's design, and
   agrees with designers better than a general model asked to judge. A Dan judge would score a frame for what
   geometry cannot see (is it busy, is it plain where to look) and let the engine choose among layouts the
   checker allows, or warn the tutor before it speaks. It needs some thousands of ranked frames: the eval
   judge's scores are a start, the user's own verdicts the real thing. For overlap and overflow the
   deterministic checker stays the authority (SGA's finding, and this project's own).
3. *A model of where the eye goes.* Visual importance models for designs and charts exist (Bylinskii et al.
   2017; UMSI 2020; a saliency model for data visualizations, Matzen et al.). One could say, sentence by
   sentence, whether the thing the voice is on is the thing the eye is drawn to. Weak on busy layouts by
   their authors' own account: advisory at most.
4. *A maker of figures.* Text to vector drawing (StarVector, CVPR 2025; OmniSVG, 2025): the look of a real
   thing, a heart or a neuron, which section 5 leaves typed. These are models of one to eight billion
   parameters and not every output is valid: not for the moment of a lesson. Their use is beforehand, to
   draw a library of named figures with named parts that a person checks once.
5. *A small model that writes Dan.* Distilled from the big one; the usual target is about ten thousand
   made examples a task. The largest gain in speed on paper. It runs into what this project found in
   October and wrote down on 2026-12-05: valid markup is not the hard part, teaching judgement is; the
   language still changes weekly; every example is paid for from the same weekly limit.

Not worth it: a learned layout in place of the solver (no better than classical, section 8), anything learned
in the drawing itself.

**A view.** The custom thing that complements the markup is the engine and the language, and raising their
level is still the strongest push (a ray at an angle, a rider on a shape, a goal). Of the learned pieces only
the first changes what a learner feels this month, and it can be tried with no training at all. The judge is
the first real network worth having, when there are verdicts to train it on. A drawing layer of our own is
for sharpness, and does nothing for the model.

## Sources

- Gansner, Koren, North. Graph drawing by stress majorization. 2004. (The method; known, not re-read.)
- Podolefsky, Moore, Perkins. Implicit scaffolding in interactive simulations. arXiv 1306.6544. (summary)
- Deslauriers et al. Measuring actual learning versus feeling of learning. PNAS 2019. (summary)
- Nielsen. Response times: the three important limits. 1993. (summary)
- Plomp, Levelt. Tonal consonance and critical bandwidth. JASA 38, 1965. (summary)
- Ottosson. A perceptual color space for image processing (OKLab). 2020. (summary)
- Apple. macOS 26 release notes. (*opened*: OpenGL remains in the SDK; AGL removed)
- Lengyel. Slug: reference shaders, and the patent's dedication to the public domain, 2026-03-17. (summary)
- Valevski et al. GameNGen. arXiv 2408.14837. Decart, Oasis. DeepMind, Genie 3. (summaries)
- CoRe-GD, arXiv 2402.06706 (learned graph layout against neato). (summary)
- Red Blob Games, signed distance field fonts; Coherent Labs on distance fields for large text. (summaries)
- Skia Graphite in Chrome; SDL3 GPU; Rive renderer; Vello; ThorVG. (summaries)
- Ku et al. TheoremExplainAgent. ACL 2025. https://arxiv.org/abs/2502.19400 (summary)
- See Before You Code (OmniManim). 2026. https://arxiv.org/pdf/2605.15585 ; PRISM benchmark,
  https://arxiv.org/pdf/2605.19382 (summaries)
- Ma, Agrawala. MoVer: motion verification for motion graphics animations. SIGGRAPH 2025.
  https://arxiv.org/abs/2502.13372 (summary)
- Lopez, Hinojosa, Ghanem. SGA: plug and play geometric verification for educational video synthesis. 2026.
  https://arxiv.org/pdf/2607.18116 (summary)
- Sun et al. AI coders are among us (SimPy). ISSTA 2024. https://arxiv.org/abs/2404.16333 (summary)
- Christakopoulou, Mourad, Matarić. Agents thinking fast and slow: a Talker-Reasoner architecture. 2024.
  https://arxiv.org/abs/2410.08328 (summary; no independent measurement of the latency gain was found)
- Wu et al. UIClip. UIST 2024. https://arxiv.org/abs/2404.12500 (summary)
- Bylinskii et al. Learning visual importance for graphic designs and data visualizations. 2017.
  https://arxiv.org/abs/1708.02660 ; Fosco et al. UMSI. 2020. https://arxiv.org/abs/2008.02912 (summaries)
- Rodriguez et al. StarVector. CVPR 2025. https://arxiv.org/abs/2312.11556 ; OmniSVG.
  https://arxiv.org/abs/2504.06263 (summaries)
