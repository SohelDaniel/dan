# Giving Dan a mathematical meaning: audit, research, a plan (2026-12-08)

The question: Dan is read as markup, line by line. Could the language, or how it is processed, use real
mathematics (algebra, linear algebra), keep every axiom, and make the tutor smarter? Research and a view;
nothing built.

Every outside claim here is a search summary unless marked **read** (the page's own text was read through a
fetching agent, in part where said). Counts over lessons are totals over the answers kept on the
developer's Mac; no lesson's content is quoted.

## 1. What the engine knows today (read in the code)

- **Layout already is mathematics.** The graph schema is a layered drawing after Sugiyama; rows are spaced by
  a least-squares problem under separation constraints (VPSC, `markup/place/qp.*`); an exact checker finds
  the overlaps nobody asked for. The founding rule, "Claude never gives pixels", is kept by solving.
- **A value is one real number.** `markup/expr.*`: numbers, names, a thing's property, + - * / ^, fifteen
  one-argument functions, `atan2`, `min`, `max`, `clamp`; and, asked of the stage, a curve's value `f(x)`, its
  slope `deriv(f, x)` and area `integral(f, a, b)`, and counts over a property written as plain numbers
  (`mean(score)`). No vector, no matrix, nothing that solves. (Corrected 2026-12-08: this first said "no
  derivative"; `deriv` and `integral` over a path were there.) A vector is two numbers (`dx=`, `dy=`), a matrix a list of four.
- **A formula is a picture of algebra.** `tex="…"` goes to MathJax and comes back as glyph outlines. When a
  formula changes, the k-th glyph with a given character is paired with the k-th such glyph of the new one
  (`markup/render.cpp`). Nothing knows that `2(x+3)` and `2x+6` are the same thing, and nothing checks that
  a step is true. A good deal of code exists because of this: which "3" a spoken three means, an index
  glyph "lent" by the old formula, a formula read across its columns coming in out of step.
- **Truth is checked for layout and for words against ink, not for mathematics.** The `binding:` lints ask
  whether a spoken number stands on the stage. Nothing asks whether a formula step, a tangent's slope or a
  point said to lie on a curve is right.
- **Computation is outside the engine.** A python block runs before the engine and writes literal data into
  the lines: it is not live (a slider cannot reach it), it does not exist on Windows, and no real answer
  has used one.
- **A list morphs number by number.** `morph G.m -> […]` eases the four entries of a matrix each by
  itself.

## 2. What real lessons use (counted over 176 kept answers)

| | |
|---|---|
| answers with a formula | 129 of 176 |
| formulas marked | 219 |
| formula changes (262 `morph .tex`, 49 re-marks) | 311 |
| formulas that are plain algebra (an equation, an inequality, an expression) | 133 of 219 (61%) |
| formulas with a matrix or cases | 63 of 219 (28%) |
| formulas that are mostly words | 22 of 219 (10%) |
| vector marks | 133 |
| matrix morphs | 36 |
| properties given as an expression | 347 |
| values spoken off the stage (`{expr}` in a Say) | 166 in 1,807 spoken lines |
| polygons and angles given by points | 10 (5 typed as numbers, 5 computed) |
| learner sliders | 46 |
| python blocks | about 19 of 180 answers (see the correction under the table) |

**Corrected 2026-12-08.** "python blocks: 0" was a count of the text ```` ```python ```` in the kept turn
files, which never hold it: the server runs a block and writes its results into the scene before the scene is
kept. Counted by what a block's `each` line leaves behind (twelve or more numbered marks of one stem with an empty
label), about 19 of 180 kept answers used one, all of them simulations and samples: the probability lessons. On
Windows there are no python blocks at all.

So: three answers in four carry a formula and it changes more than twice on average; linear algebra is a
large share (vectors, matrices); figures built from typed coordinates are rare. A cheap pattern match, not a
parse: the kinds are read off the LaTeX's commands.

## 3. What others have done

**The model writes pixels, and it shows.** TheoremExplainAgent (Ku et al., ACL 2025) had models write
Manim for 240 theorems: most videos had layout flaws (misaligned text, overlapping shapes), worse on harder
items; later work adds layout planners and visual feedback. That is the problem Dan's first rule removed.

**The model states relations, a solver places things.**
- Penrose (Ye et al., SIGGRAPH 2020): a Domain, a Substance (what exists and how it relates) and a Style;
  the picture is found by numerical optimisation. Its optimiser always returns something, also when what
  was asked cannot all hold. Bloom (**read**: Penrose's blog, September 2024, "early stages") is the same
  made interactive: dragging is a constraint problem, not event code.
- Bluefish (Pollock et al., UIST 2024; **read** in part): relations as the unit a diagram is composed of,
  solved by **local propagation**, chosen over a global optimiser because local solving is easier to debug;
  it tells the author when two relations conflict. It grants what a global solver does better: continuous
  geometric problems, cycles (an equilateral triangle), a best effort when things cannot all hold.
- MagicGeo (**read** in part): the model writes points and constraints, a solver finds coordinates, the
  model writes TikZ. With the solver the score is a little higher than with the model inferring coordinates
  (CLIP image-image 88.91 to 89.85), and feeding a failed solve back raised correct formalisation from
  94.7% to 98.7%. GeoLoom and GenGX follow the same pattern, the latter with exact symbolic solving.
- Draco (Moritz et al., 2018; Draco 2, 2023): design knowledge as hard and soft constraints in answer set
  programming, the soft ones weighted from perception experiments; a solver recommends the chart.

**Computation taken away from the model.** PAL (Gao et al., 2022): the model writes a program for the
steps and an interpreter computes; on GSM8K 15 points above chain-of-thought with a far larger model, 40
points on a harder variant with large numbers. Checking a model's steps with a computer algebra system is
mixed: in TPBench asking for SymPy code at each step sometimes caught a mistake and more often disturbed
the reasoning. A check after the fact is a different thing from a check inside the reasoning.

**Algebra you can take hold of.** Graspable Math and "From Here to There!" (Ottmar and others): terms are
objects, every move is a legal step. Randomised trials: understanding of equivalence improved against an
active control (475 pupils); one trial of 1,119 seventh-graders gives an effect of +0.14. Small, and one
author founded the product. No study isolates the gesture.

**Animation.** Manim's `TransformMatchingTex` pairs the longest common substrings of two LaTeX strings,
with a hand-written map for the rest, and is known to mis-pair. Heer and Robertson (2007): animated
transitions help when objects keep their identity and complex changes are staged; Tversky's congruence
principle behind it (secondhand here). Shoemake and Duff (1992): a matrix animated entry by entry looks
wrong; split it into a rotation and a stretch (polar decomposition) and move each as it should.
Brandes and Mader: in a drawing that changes, a term that holds things near where they were trades layout
quality against the viewer's mental map; Procrustes alignment takes out a rotation between two layouts.

**The axioms have a mathematical form.** Kindlmann and Scheidegger, "An Algebraic Process for
Visualization Design" (2014): a visualisation is a map from data to pictures; take a change of the data
(α) and ask what change of the picture (ω) it causes. Three principles: the picture does not depend on how
the data happens to be written down; different data gives a different picture (an α with no ω is a
"confuser"); an important α gives a plain ω. (The names of the other failures, "hallucinator", "jumbler",
"misleader", are from memory: the paper was not opened.) Bujack et al. (2026; **read** in part) score a
picture by how well a program can get the data back from it, and say themselves it is neither sufficient
nor necessary for quality. No work was found that tests such principles by changing the data at random
and comparing pictures.

**Drag anything.** g9.js: write the drawing as a function of data; dragging a shape searches for the data
that would put it there. Sketch-n-Sketch (Chugh et al., 2016): the same idea, changing the program.

## 4. The idea

Dan's first rule took pixels away from the model: it says what there is, the engine finds where. The
same move once more: **take computation and truth away from the model.** It says what is so (this is the
tangent at p; this line follows from that one; w is A times v), and the engine computes it, checks it and
keeps it so when something changes. Text stays the channel: it is what a model writes well and what axiom 6
can print back. What changes is what a line commits the engine to.

In the axioms' terms: Zero says nothing is in the picture without a meaning. This adds: nothing is in the
picture, or said, that is not true of the scene. No axiom is bent; the readback prints relations where it
printed numbers.

## 5. Five things it comes to, in the order I would build them

1. **The axioms as laws, tested on random scenes** (no change to the language). The engine is a map from a
   scene to a picture. For each axiom a family of changes with a known answer: rename every id (same
   picture); write `2` as `{1+1}` (same); stream or load whole (same: `make append` is this test already);
   change a value that is shown (the picture must change: the 3D bowl cut off at its box was a confuser);
   scale an axis's data (same picture, other tick numbers); add an unrelated thing (nobody's colour
   changes); nudge a value (nothing jumps). Run over the example scripts and the real lessons. It finds
   classes of fault before a learner does, and it is the net under the rest.
2. **Values that are mathematics.** A value may be a number, a vector, a matrix or a function; the
   expressions get products, `det`, `inverse`, `eig`, `dot`, `norm`, a derivative (exact, by automatic
   differentiation of the expression), a root, a minimum, an integral. `mark w vector value={A*v}`; a
   tangent that is `tangent of=f at=p`. Everything stays live under a slider, runs on Windows, and takes
   the place of what python blocks were meant for. The rule for the prompt: never type a number that
   follows from another.
3. **Claims.** Beside a sentence, what must hold for it to be true (`claim {slope} == 2`), evaluated on the
   shadow engine before the voice says it; a false one is fed back as a lint, as layout faults are. And
   goals in place of numbers: `morph h -> until {gap} == 0`, the engine finds the value.
4. **Formulas as algebra.** The engine reads a formula into a tree (the plain-algebra 61% first; matrices
   next; words left as they are) and writes the LaTeX itself, each node marked, so glyphs know their term.
   Then (a) a step is checked: both sides evaluated at random points, the classical identity test; (b) a
   change is animated term by term (identity, axiom 1, for algebra) in place of character by character;
   (c) pointing and "read aloud" know the term meant; (d) a plotted curve and its formula are one thing.
   Later, and only then: terms the learner can take hold of.
5. **Motion in the space a thing lives in.** A matrix that is a rotation turns (polar decomposition)
   where today its entries glide and the plane shrinks on the way; a crowd's dots travel by the assignment
   that moves them least; a graph that grows keeps things near where they were between answers.

Constructions for geometry (`midpoint of=`, `foot from= to=`, `circle through=`) belong to 2, solved in
closed form in the order they are declared. They come late: ten such figures in 176 answers.

## 6. Audit: where it can go wrong

- **A solver that always answers breaks the axioms.** A global optimiser gives a best effort when the
  relations cannot all hold, can land elsewhere for a small change, and is hard to reason about. For Dan:
  closed-form constructions and local propagation, a lint when something cannot hold, an optimiser only
  inside a well-posed sub-problem (as VPSC is today).
- **A false alarm is worse than no check.** A lint is told to the tutor, which then corrects itself aloud
  (it happened with a false "has no value on stage" lint, 2026-12-07). A step is not always an identity:
  solving an equation keeps the solutions, not the value; a step may hold only for x > 0, may be an
  approximation, a definition, an inequality. So: check only what is recognised with certainty, say
  nothing otherwise, and measure false alarms on the real lessons before the tutor ever hears one.
- **The prompt.** Every habit was measured on today's language. New words are taught in the reference, the
  toolbox and a worked example, each with a test that plays it as the tutor writes it, and adopted against
  a bar written first. Old scripts stay valid throughout.
- **Coverage.** The 61% is a pattern match. Before 4 is built: a parser tried on all 481 formula strings
  (marks and steps), with the share read and the share of steps it can check as the numbers that decide.
- **Scales.** A solved value is known only by running; the shadow engine and the prescan already run the
  script, so a scale still does not jump. A learner's drag stays the one thing no run can know.
- **Not worth it now**: a full computer algebra system or a proof assistant inside the engine; any channel
  between model and engine that is not text; touchable algebra before formulas are terms; the engine
  choosing the kind of picture by learned constraints (Draco's idea; a taste judge has no data yet).

## 7. Before anything is built

Measured on the kept answers, each with its bar written first: how many formula strings a small grammar
reads; how many formula steps are false today (a sample checked by hand); how many typed numbers follow
from others on the stage; how often a rotation was morphed entry by entry. These say which of 2, 3 and 4
pays first.

## 8. A second look: as fluent as text, as reliable as now? (2026-12-08)

The question, put again and wider: not formulas or graphs in particular. Is there a mathematical way for
pictures to come out as fluently and as freely as a language model writes text, while everything stays as
reliable as it is and keeps the axioms? "Even if there is a way, or no, there isn't."

**Read in the code.** The engine's freedom is its vocabulary: about 330 places in `markup/*.cpp` ask which
kind a thing is, over 54 kinds (a pattern count). A new kind of thing is new code in layout, drawing,
placement, the pointer, the hand and the checker. 3D is the exception and the model: a thing in space is
described once, in data units (`spaceShape`: strokes, triangles, points), everything reaches the screen
through one mapping (`Space::project`), and names, the checker, pointing and notes work on the result; a new
3D kind needs nothing else. The prompt is 105,227 characters, 26,246 of them the language reference: the
tutor learns Dan afresh in every chat. In 176 kept answers 32 kinds were used; 7 answers switched a plane's
axes off to have a free canvas.

**What others show** (search summaries).
- Models that emit the picture itself are fluent and not reliable. Benchmarks of text-to-video for teaching
  (EduAIGV-1k, PhyEduVideo, EduVideoBench, 2026): smooth and coherent, weak on whether the concept and the
  notation are right; one misplaced element spoils a correct video. Models that emit SVG tokens
  (StarVector, OmniSVG) are judged by likeness, not by meaning.
- A rare language is written badly; a familiar one compiled to it is written well. SPEAC (Mora et al.,
  NeurIPS 2024): design an intermediate language the model already writes well, compile it to the target,
  repair what falls outside: better validity than fine-tuning or retrieval, meaning kept.
- Guarantees can be enforced while a model writes, where one controls the sampling: type-constrained
  decoding (Mündler et al., PLDI 2025) cut compile errors by more than half; 94% of those errors were types,
  not syntax. Not available through Claude Code.
- Freedom from few parts. Vega-Lite: four composition operators (layer, concatenate, facet, repeat) that
  nest; Wilkinson's algebra behind the grammar of graphics (not found in this search). Haskell's `diagrams`
  (Yorgey, "Monoids: Theme and Variations", 2012): diagrams form a monoid, and each carries an envelope, a
  function saying how far it reaches in any direction, so any two can be set side by side without
  coordinates, whatever they are.

**The answer.** No, in one sense: no algebra makes a model emit pictures as it emits words and be reliable.
What is fluent there is fluent because nothing is promised. Yes, in another: what makes text fluent can be
rebuilt for Dan, and each part of it is mathematics.

1. **Few parts, free combination, every combination valid (closure).** Sentences are free because grammar
   is closed under combination. For pictures: a few primitives and a few operations each of which keeps
   the axioms, so reliability is shown once for an operation and holds for whatever is composed. Today it
   is shown once for each kind.
2. **One description of a thing, everything else derived from it.** A thing is its shape as mathematics in
   world units: a curve `x(t), y(t)`, a region `f(x, y) ≤ 0`, a surface. From that alone the engine finds
   bounds, overlaps, where a name goes, the pointer's way, what the hand is on, how it turns into another
   shape. This is 3D's design applied to everything. The tutor can then invent a thing by writing its
   mathematics, and still never gives a pixel.
3. **Everything that places or moves is a map, and maps compose.** A schema is a map from the world to the
   stage; a camera, the learner's closer look, a matrix, a complex function, polar or logarithmic
   coordinates are maps. "Put this through that function" becomes one verb for any thing and any function.
   The axioms read as properties of maps: Structure, the map is fixed for the script; Continuity, a change
   is a continuous path from one map to another; Decodability, the map can be inverted; Zero, nothing on
   the stage that is not the image of a declared thing.
4. **The model's mother tongue.** Fluency is having read a language at scale. The tutor has read almost no
   Dan and all of mathematics. So the free part of the language should be mathematics as it is already
   written (functions, equations, sets, maps), and the words of Dan's own few. SPEAC's finding, and a
   shorter prompt besides.
5. **Prefix by prefix.** Text is good at every prefix. Dan is too (`make append`). Whatever is added keeps
   it: no solver whose answer for earlier lines changes when later lines arrive.

Reliability under more freedom: every value has a type (number, vector, map, shape, set), a combination
that means nothing is refused in words, and a part made ahead is checked and repaired before it is shown,
where there is time.

**Where the wall is.**
- Freedom becomes "whatever can be written as mathematics and relations". That is 3Blue1Brown's whole
  medium; it is not a drawing of a heart or a rocket. For those: a curated set of symbols, or letting the
  model draw a symbol's inside as a sealed glyph the engine places. The second bends "never gives pixels"
  and Zero; not now.
- Structure (graphs, arrays, timelines) is not made freer by this. It stays the schemas'.
- It is a re-founding of the engine's core, not a feature: done kind by kind with the golden baselines
  held to the digit, as the Windows port was, or not at all.
- It does not by itself teach better. It pays where a lesson could not show what it meant.

**How it joins sections 4 and 5.** That plan makes the engine know the mathematics of the content (truth).
This one makes the engine's own representation mathematical, so vocabulary stops being the limit
(freedom). They stand on the same two things: the axioms as tested laws, and a value kernel with vectors,
functions and maps.

**Before anything: measure the ceiling.** Nobody knows how often the tutor wants a picture Dan cannot say:
it stays inside the vocabulary it is given. A test with its bar written first: the 44 broad questions,
answered as a storyboard in free words ("what would you show"), each shot then sorted into: sayable today;
sayable with maps and shapes by equation; needs a drawing. If the middle share is small, this is not worth
a re-founding.

## 9. A third look: other subjects, and the first piece built (2026-12-08)

The user's question: is the plan valid for probability, numerical algorithms and computer organization (their
courses), for later courses, and for friends in other fields.

**What each subject asks of a value**, read against section 5's list:

| subject | what a lesson states | what the engine had | what was missing |
|---|---|---|---|
| probability | samples of a process, counts of them, a chance by formula, "what if p were different" | plain-number counts; python blocks for samples (not on Windows, not live) | draws the stage makes, chance functions, counts over computed values |
| numerical methods | step n of an iteration, a root, a minimum, an error that shrinks | `deriv`, `integral` over a path | `iter`, `root`, `argmin`, sums over an index |
| computer organization | a bit pattern, a width, overflow, masks and shifts, another base | nothing | bit functions, `signed`/`unsigned`, a number written in a base |
| linear algebra (most of the kept lessons) | a determinant, eigenvalues, a product | four numbers typed in | `det`, `eig1`/`eig2`, `dot`, `norm` (vectors and matrices as values: still open) |
| other fields (economics, chemistry, statistics) | mostly the same three: a rule, many cases of it, a count | | the same |

So the order in section 5 was wrong for this learner: item 2's scalar half (rules the stage computes) comes
first, and it is what the three courses share. It is built, on the branch `values`: `markup/calc.*`, bound forms
in `markup/expr.*`, `each k in A..B:` in the parser, counts over computed values. What it deliberately is not:
vectors and matrices as values, formulas as trees, `claim` lines (items 2's other half, 3 and 4). Those stand as
written.

**What the build taught about the plan.** (1) The parser is the right place for "many of one kind": the engine
never learns of `each`, so the readback, the checker and streaming needed nothing. (2) Random data has to be a
pure function of an index, or a slider cannot move a simulation and two runs differ. (3) A count must not count
the thing that shows it, and counts in a circle need a rule, or a scene costs minutes. (4) The tutor says wrong
things about random data unless what it says is read off the stage (`{mode(total)}`): that is `claim` in small,
and argues for item 3 next. (5) An array's items cannot be live expressions (twenty places read them): the
natural picture for bits and registers is the next engine piece.

## Sources

- TheoremExplainAgent: https://arxiv.org/abs/2502.19400
- Penrose: https://penrose.cs.cmu.edu/ ; Bloom: https://penrose.cs.cmu.edu/blog/bloom
- Bluefish: https://arxiv.org/abs/2307.00146
- MagicGeo: https://arxiv.org/abs/2502.13855 ; GeoLoom: https://arxiv.org/abs/2512.08180
- Draco: https://idl.uw.edu/papers/draco ; Draco 2: https://arxiv.org/abs/2308.14247
- PAL: https://arxiv.org/abs/2211.10435 ; TPBench: https://arxiv.org/abs/2502.15815
- From Here to There!: https://ies.ed.gov/use-work/awards/efficacy-here-there-dynamic-technology-improving-algebraic-understanding
- Manim, TransformMatchingTex: https://docs.manim.community/en/stable/reference/manim.animation.transform_matching_parts.TransformMatchingTex.html
- Heer and Robertson: https://homes.cs.washington.edu/~jheer/files/2007-AnimatedTrans-InfoVis.pdf
- Shoemake and Duff: https://graphicsinterface.org/wp-content/uploads/gi1992-30.pdf
- Brandes and Mader, stress with stability: https://link.springer.com/doi/10.1007/978-3-642-25878-7_11
- Kindlmann and Scheidegger: https://vis.cs.ucdavis.edu/vis2014papers/TVCG/papers/2181_20tvcg12-kindlmann-2346325.pdf
- Bujack et al.: https://arxiv.org/abs/2603.16873
- g9: https://github.com/bijection/g9 ; Sketch-n-Sketch: https://arxiv.org/abs/1507.02988
- egg: https://arxiv.org/abs/2004.03082 ; the Schwartz-Zippel lemma: https://en.wikipedia.org/wiki/Schwartz%E2%80%93Zippel_lemma
- EduVQA / EduAIGV-1k: https://arxiv.org/abs/2603.03066 ; PhyEduVideo: https://arxiv.org/abs/2601.00943 ; EduVideoBench: https://arxiv.org/abs/2605.26918
- StarVector: https://arxiv.org/abs/2312.11556 ; OmniSVG: https://arxiv.org/abs/2504.06263 ; SGP-GenBench: https://arxiv.org/abs/2509.05208
- SPEAC: https://arxiv.org/abs/2406.03636
- Type-constrained code generation: https://arxiv.org/abs/2504.09246
- Vega-Lite, composition: https://vega.github.io/vega-lite/docs/composition.html
- diagrams, the manual: https://projects.haskell.org/diagrams/doc/manual.html ; Yorgey's paper: https://core.ac.uk/download/76383233.pdf
