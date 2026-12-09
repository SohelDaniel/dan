# What Dan cannot show, and what it would teach badly

2026-12-09, after release 1.2.1. The question: what can the tutor not visualize, what would it teach badly,
and how could that be made better while keeping the axioms. Research, an audit and tests: nothing in the engine,
the prompt or the language was changed for this note.

## 1. The test, written before any answer was read

**Question.** Dan's rule is that the tutor never gives pixels: a picture's places come from structure (a graph's
links, a plot's numbers, an array's order). That rule is what makes the stage reliable. It also means a thing
whose picture is not a structure Dan has a schema for cannot be drawn as itself. How often does that bite, on
which kinds of question, and what does the tutor do when it does?

**Set.** `tools/eval/prompts-reach.json`: 26 questions a learner would really ask, chosen because the picture a
textbook would use is one Dan has no schema for. Eight are from `prompts-broad.json`. By what the picture needs:

| kind | what the textbook picture is | questions |
|---|---|---|
| notation | a field's own drawn notation, where shape and place are the meaning | circuits, adder, staff, benzene, bonds, fsm |
| iconic | the look of a real thing, its parts where they really are | heart, neuron, cell, engine, eye, dna |
| map | places on the Earth | plates, ww1 |
| spatial | a body in space whose form is the point | seasons, water, mobius, knot |
| geometry | a construction: points, lines, circles, angles in exact relation | refraction, bisect, k5 |
| sense | the thing is seen or heard itself: a colour, a sound, a photo | colour, chords, blur |
| doing | the learner has to do something, and be checked | practice, sqrt2 |

**Run.** One first answer each, the tutor's own model and thinking (Opus, high), today's prompt and engine
(`c2bf16f`), an empty stage, no learner note. Each scene is checked (`--check`), played for its layout score and
drawn at three moments. The frames are read by eye, by whoever wrote this note.

**Verdict for each answer, decided before reading any:**

- **A, the thing itself**: the stage shows what the textbook figure shows; the relations in space that carry
  the meaning are there and right.
- **B, an honest other picture**: not the thing's own form, but a picture whose places still mean something
  (a flow, a plot, a table, a count) and that carries the idea asked about.
- **C, words in boxes**: names of parts placed on the stage where position carries nothing; a list drawn as a
  diagram, or the voice describing a picture the stage does not show.
- **D, wrong or broken**: the picture contradicts the thing, does not parse, or cannot be read.

Also written down for each: does it check clean; did the tutor type coordinates to draw a shape (pixels by
another name); does the voice say "imagine" or "picture" for what is not drawn; what Dan lacked.

**What I expect, written first:** of the 21 answers that are not "sense" or "doing", at most 5 are A; notation
and iconic are mostly B or C; the tutor rarely says that it cannot draw something. "Doing": it explains and
does not check anything.

**What this cannot say.** One run a question, one reader, first answers only, questions picked to be hard: it
measures where the edge is, not how often a real learner meets it. Whether a B teaches worse than an A is a
question about learners, and no learner is in this test.

## 2. Where a place on the stage can come from today

Read from the language reference (`README.md`, "The language") at `c2bf16f`. Every place on the stage has one
of five sources, and a thing whose picture has none of them cannot be drawn as itself.

| a place comes from | schemas and kinds | what that draws well |
|---|---|---|
| numbers that mean something | `axes`, `plane`, `numberline`, `timeline`, `space`; curves, vectors, fields, surfaces, world shapes | functions, motion by a clock, distributions, 3D |
| links | `graph` (one layered flow, or a tree), `sequence` | causes, pipelines, call trees, protocols |
| order | `array`, `table`, `area`, rows of blocks | lists, matrices, a whole split in parts |
| typesetting | `tex` | formulas and derivations |
| a relation to another thing | `at=`, `on=`, `in=`, `over=`, `of=` | pointers, riders, braces, notes |

What has no source:

1. **Structure that is not a flow.** There is one graph layout. A ring, a network with no direction, a molecule's
   skeleton, a planar drawing: all are laid out as cause on the left and effect on the right (section 3).
2. **A field's own glyphs.** A resistor, a logic gate's outline, a clef, a note with a stem, a chess piece. A dot has
   seven shapes and a `rect` two; nothing else is a symbol.
3. **The look of a real thing.** No picture is carried and none can be named.
4. **The Earth.** No map.
5. **A colour or a sound as the subject.** Colour is a category, twelve names. The stage makes no sound but the voice.
6. **A photograph, or pixels past a small grid.**
7. **A geometric relation.** A world shape takes numbers. "The midpoint", "the circle through A about O", "where
   these two meet" are the tutor's arithmetic to do (it can write `{(a.x + b.x)/2}`; an intersection it must solve).
8. **A state of several numbers that a rule moves on.** Past what `iter` and `each` reach, a python block (Mac only).
9. **A page of prose with places in it.** A card holds about twelve words; code has one lit line.
10. **The learner's own work.** A slider the tutor offers, a tap on an offered answer, a click to ask about a thing.
    Nothing the learner writes, draws or solves reaches the stage, and nothing is checked.

**What real lessons use** (181 kept answers, counted by kind; the learner so far studies mathematics and computer
science): a formula in 133, a plot's schemas in 113, an array in 47, a flow of boxes in 27. A blank plane
(`schema plane grid=false axes=false`) in 8, and four or more shapes typed by coordinates in 2. A slider for the
learner in 32, answers to tap in 19, a closing question in 92. So in real use the edge has hardly been met.

## 3. Five scenes written by hand at the edge

No model call: the language used as well as it can be, to tell "the tutor did not think of it" from "Dan cannot".
All five check clean with a layout score of 100, which is itself a finding: the checker measures overlap, not sense.

| scene | what came out |
|---|---|
| six things linked in a ring (`line` links) | a row of six with one long arc from the last back to the first: not a ring |
| five points, every pair joined | a left-to-right pipeline of curved lines: nothing of K5's symmetry, no way to see a crossing as forced |
| a state machine with two self-loops and three back edges | a row with loops and arcs: readable, the usual textbook form |
| a Mobius strip as a parametric surface | drawn right, and it can spin |
| a red and a green circle overlapping; a circle given `color=#ffe600` and one `color=rgb(255,230,0)` | outlines with a faint wash: the overlap is no mixture. The two colours asked for by number came out lilac and orange, **with no lint**: an unknown colour is taken for a category in silence |

## 4. What the tutor did with the 26 questions

One run each (Opus, high; 24 to 175 s an answer). All 26 parse and play; 22 check clean. The four that do not:
two subscript letters the stage has no glyph for (below), a `stress` on a thing never made, two things on one
spot, a formula part named for pointing (a known false lint).

**The prediction was wrong.** I expected at most 5 of 21 to show the thing itself. I read 17.

| kind | A, the thing itself | B, an honest other picture | C, words or a picture that does not show it |
|---|---|---|---|
| notation (6) | circuits, adder, staff, benzene, bonds, fsm | | |
| iconic (6) | neuron, cell, engine, eye | heart (four rooms, lungs, body, arrows), dna (two flat ladders) | |
| map (2) | plates (a world map typed as polygons) | ww1 (countries as boxes, roughly where they lie) | |
| spatial (4) | seasons, water (3D, 104.5 degrees), mobius | | knot (a loop and a trunk; no over and under, nobody could tie from it) |
| geometry (3) | refraction, bisect, k5 | | |
| sense (3) | | colour (cone curves and two bars), chords (two waves and their sum, a slider), blur (a row of numbers and a window) | |
| doing (2) | sqrt2 (the proof as a growing derivation) | practice: three problems set, "type your three answers and I'll check each one" | |

Read at half size from each answer's last frame, by the one who wrote the test: a lenient reading, and of one run.

**How it got there: 19 of the 26 answers draw on a blank plane** (`schema plane grid=false axes=false`, two of
them in `space`), placing lines, circles, rectangles and polygons by typed coordinates. The world map is 103
typed shapes. In the 181 real answers that happens 8 times. So Dan's reach past its schemas is the tutor doing
layout by hand, in world units: the thing the first rule exists to prevent, in other clothes. The values kernel
is used inside these (charges that run round a circuit by `each`, a piston on a clock, an eye with a slider).

**What that costs, as seen:**

- **Nothing was wrong in the geometry, in this run.** Snell's angle (30 and 22 degrees), the bisected angle
  (30 and 30), water's 104.5 degrees, which hemisphere leans from the Sun, rays meeting short of the retina, the
  three heats for benzene: all right. Simple schematic figures, a strong model, long thinking. The published
  work says errors come with harder figures (section 5); this set does not reach them.
- **Raw ids on the stage.** A shape with no label is shown under its id: "Sw1", "Arc2", "E51", "Pv2". Ten of
  the 19 scenes have three or more such shapes (16 in the angle bisector, 13 in the circuits). The openings
  avoid it with `label=""`; the tutor did so in two scenes of 19. Ink with no meaning: axiom 3.
- **Names crossed.** In ww1 four country names lie under arrows; in refraction four labels lie on the water's
  fill, hardly readable. The placer keeps names clear of what it knows; a hand-placed figure leaves it no room.
- **Time.** A blank-plane answer took a median 92 s to write, the others 52 s. The wait before the first word
  is already the lesson's largest cost.
- **Nothing can check it.** In a flow a link cannot miss its box. Here a wire that stops short of a bulb is a
  line and a circle: no lint can know they were meant to touch. All 19 scored 92 to 100.

**What it could not do at all:**

- **A knot**: no over and under. The one C.
- **A colour, a sound, a photo**: all three "sense" answers taught the mechanism well and never showed the
  thing. A lesson on why notes sound good together is silent.
- **The real look of a thing**: the heart is a plumbing plan. For "how does blood flow" that is a sound choice
  (section 5); a learner who has to find the mitral valve on a drawing gets nothing.
- **A field's glyphs**: gates are boxes named AND and XOR, a bulb is a circle, there is no clef. Readable; not
  what an exam paper shows.
- **A check of the learner's work**: practice is set and checked a turn later by the model, about a minute's
  wait an answer, the final answer only.

**Faults met on the way** (none fixed here):

1. A hover over a thing outlines everything the script ties to it, also what has since been hidden: empty boxes
   beside a formula whose braces were hidden (`relatedTo` and `drawTouch`, markup/touch.cpp: no test that a
   tied thing is still there). Met by the user in release 1.2.1, reproduced in a hidden window.
2. The stage has no glyph for the subscript letters ₙ and ₜ: "Cᵢₙ" is drawn "Ci?". Linted, so the tutor hears of
   it with its next message; the first answer shows the question mark.
3. `color=#ffe600` and `color=rgb(…)` are taken for categories and drawn in another colour, with no lint.
4. A shape with no label is named by its id (above).

## 5. What others have found

Search summaries unless marked; a claim marked (memory) was not looked up again for this note.

**A model that types coordinates gets space wrong.** The work on models writing TikZ and SVG agrees on where it
fails: MathemaTikZ (2025, 3,793 school diagrams) names spatial reasoning and element placement, keeping to
geometric constraints, and preserving mathematical relations; DiagramIR (2025) lists content off the frame and
mislabeled angles; the TikZilla authors say earlier models often produced wrong spatial relations [1][2][3]. This
is the regime Dan's first rule keeps the tutor out of, and the regime the tutor is back in whenever it draws on
a blank plane.

**A schematic is not a worse picture than a realistic one.** For a process, schematic and abstract pictures
have matched or beaten realistic ones (Scheiter and others 2009, mitosis; reviews call the whole literature
mixed and dependent on the task); for telling real anatomy apart, a 2024 study found the realistic one better [4].
So "the heart as four rooms and two loops" is a sound way to teach where blood goes, and a poor way to learn
to recognise a heart.

**A picture works when its structure is the idea's structure.** Tversky, Morrison and Betrancourt (2002): a
graphic helps when its structure corresponds to what it conveys (congruence) and can be read easily and
accurately (apprehension); animation often fails the second, and interactivity can repair it [5]. Larkin and Simon
(1987): a diagram earns its place by putting together what must be used together, so that a relation is seen and
not searched for (memory).

**A field's own notation is part of what is to be learnt.** Kozma and Russell (1997, 2005): chemists move
between representations by what they mean, novices sort them by surface look; failing to connect representations
goes with poor learning of the concepts [6]. A learner who will be examined on circuit diagrams, structural
formulas or sheet music needs those very forms, not a paraphrase of them.

**Watching is the weakest way to learn, and feels like the strongest.** Chi and Wylie's ICAP (2014): learning
rises from passive to active to constructive to interactive; replications are mixed and the order is not always
found [7]. Koedinger and others (2015): in a course with 27,720 learners, one standard deviation more doing went
with about six times the learning of as much more watching or reading; correlational, with a later paper arguing
it is causal, and one course where it was not found [8]. Deslauriers and others (2019, a randomised study in
physics): students taught actively learned more and believed they had learned less than those given polished
lectures [9]. VanLehn (2011): tutoring that answers each step of a learner's work is about as effective as a
human tutor (0.76 against 0.79 standard deviations), tutoring that only marks the final answer far less (0.31)
[10]. Mayer and Chandler (2001): a lesson in parts the learner steps through beats one continuous run [11]: Dan
already does this.

**Others who draw from structure.** Bluefish composes diagrams from declared relations and chose local
propagation over a global solver [12]. netlistsvg draws a schematic from a netlist with ELK's layered layout and
orthogonal routing; its own users note the result honours connectivity and does not match a hand-drawn textbook
layout for every circuit [13]. Molecule drawing from a formula (coordinate generation, as in RDKit) and music
engraving from text (LilyPond, abc) are solved problems with open implementations (memory).

Sources:
1. MathemaTikZ, Stanford CS191 project and ACM 2025 paper: https://cs191.stanford.edu/projects/Spring2025/Ritika___Kacholia_.pdf
2. DiagramIR: https://arxiv.org/abs/2511.08283
3. DaTikZ-V4 / TikZilla: https://arxiv.org/abs/2603.03072
4. Realism in visualizations, reviews and studies: https://link.springer.com/article/10.1007/s10648-021-09638-1 ; https://link.springer.com/chapter/10.1007/978-1-4614-7485-2_24 ; https://link.springer.com/10.1007/s10339-024-01183-3
5. Tversky, Morrison, Betrancourt 2002: https://hci.stanford.edu/courses/cs448b/papers/Tversky_AnimationFacilitate_IJHCS02.pdf
6. Kozma and Russell; Rau's review: https://link.springer.com/doi/10.1007/s10648-016-9365-3 ; https://pubs.rsc.org/en/content/articlehtml/2015/rp/c5rp00065c
7. Chi and Wylie 2014: https://chilab.asu.edu/sites/default/files/lcl/chiwylie2014icap_2.pdf ; a test that did not find the order: https://openscholar.uga.edu/record/27487
8. Koedinger and others 2015: https://www.doi.org/10.1145/2724660.2724681 ; https://www.cmu.edu//news//stories/archives/2015/september/moocs-vs-oli.html
9. Deslauriers and others 2019: https://pubmed.ncbi.nlm.nih.gov/31484770/
10. VanLehn 2011: https://eric.ed.gov/?id=EJ946764
11. Mayer and Chandler 2001, the segmenting principle: https://u.osu.edu/multimedialearning/multimedia-learning-principles/6-the-segmenting-principle
12. Bluefish: https://arxiv.org/abs/2307.00146
13. netlistsvg: https://github.com/nturley/netlistsvg

## 6. A view

**Where this leaves Dan.** It reaches further than its schemas say, because the tutor falls back on drawing
by coordinates, and at this size of figure it draws them right. Where position comes from structure Dan is
reliable by construction; where the tutor types coordinates Dan is as reliable as the model, and tells nobody
which of the two a picture is. The open item "a lint for the invisible-plane loophole" should not be built as
written: closing the loophole would have taken 19 of these 26 answers away.

**What it would teach badly**, in the order the evidence is strong:

1. **Anything the learner has to be able to do.** Integrating, proving, writing code, reading a circuit: watching
   a clear explanation of these feels like learning and is the weakest way to get it (Deslauriers; Koedinger;
   VanLehn's step against answer). Dan sets problems and checks a final answer a minute later.
2. **Keeping it.** Nothing brings a lesson back as a question a week on.
3. **Recognising the real thing**: anatomy, a map, a specimen, a hand-drawn structural formula.
4. **What is heard or seen as itself**: music, pronunciation, colour, an image.
5. **A field's own notation** where the learner will be examined in it.
6. **Form in space that crosses itself**: knots, weaving, a mechanism behind another.

**How to make it better and keep the axioms.** The same move each time: the tutor states a relation, the engine
gives the place. In the order I would build, with the axiom each serves or bends:

1. **Make the sketch honest.** (a) A shape with no label has no name: ten scenes in nineteen clean up at once
   (axiom 3). (b) Joining by saying so: a wire as a link between two shapes on a plane, a thing `on=` a line by
   its share of the way along; the engine routes and holds them together when one moves, and can then lint what
   nearly touches and is not related, as it lints two things on one spot (the first rule, extended; axiom 2).
   (c) A construction by relation: the midpoint of, the circle about O through A, where two meet, the
   perpendicular through. It is the values kernel for geometry: stated, worked out, and it follows a hand that
   drags a point (axioms 1 and 4). (d) A toolbox move that teaches the sketch, measured on this set against a
   bar: raw ids shown, names crossed, seconds to write.
2. **A second layout for links that are no flow.** A ring is a ring, a network has no left and right; chosen by
   the structure, never asked for. It gives molecules, undirected graphs and cycles to the reliable side.
   Bends axiom 2 the way every layout does when a link arrives: the mental map between turns has to be kept.
3. **Doing that never holds the lesson up.** A goal on a slider that the engine itself can see reached ("drag
   p until five heads is the likeliest"): the kernel already knows the value. A typed number checked by the
   stage against a stated expression, at once and with no model call. A lesson come back to after some days
   opens on its own question. None of it waits: Continue is always there (the user's rule).
4. **Colour and tone as values.** A swatch whose colour is its datum (axiom 3 holds: there the colour is the
   meaning), a lint for a colour name the stage does not know, and a tone the stage can sound for a lesson
   about sound.
5. **Named figures and a map, later and only on demand.** A heart with its parts as things the tutor can point
   at, countries by name: the tutor names, the engine draws. This is content to make and licence, figure by
   figure, not engine work, and the learners so far have not asked for it.

**Advised against.** Generated images (nothing says they are right, and the readback cannot say what they
show: axiom 6). The tutor writing SVG or free paths for the look of a thing (the regime the research measures
as failing). A lint that forbids the blank plane.

**Before any of it is built**, each with its bar written first: this set run again after 1(a) and 1(d); a harder
set of figures (a heart with its valves, a circuit of three loops, a four-bit adder, a reaction mechanism) to find
where typed geometry breaks, since the prediction here was wrong once already; and for 3, the user's own lessons,
because no test here has a learner in it.
