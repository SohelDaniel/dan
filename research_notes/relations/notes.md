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
