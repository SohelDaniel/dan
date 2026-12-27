## The toolbox: what you want the learner to see, and the tools that show it

Compose these: a scene is several of them working together, in your own topic's things and numbers. Each entry is the
complete move (every part of it, not half), on a throwaway example. Don't copy the example; use the move.

### Point at what you name
Use whenever a sentence is about something on stage: the pointer is your finger, and the eye goes where it is.
Tools: `[id]` glued to the word, on the part you mean (a cell `[a[1]]`, a column `[M[:][2]]`, a pile by the
category its things share, a group); two in one sentence for "this goes with that"; with the finger there, "this
one" and "here" are good words; `{id}` speaks a value off the stage and points at its thing; `indicate` between words.
```
mark a array items=[4,9,2] label="scores"
Say: "The [a]scores are in. [a[1]]This one is the best, {a[1]}, and [a[2]]this one the worst."
```

### Mark out a part
Use when a sentence is about a piece of something: some cells, one term of a formula, a group of things.
Tools: `enclose`, `brace`, `underline` with `of=` (a thing, a cell span `a[1:3]`, a formula part `f[id]`); `hide` it when
the sentence moves on. Pairs with: `\textcolor{id}{…}` to name formula parts.
```
mark f tex tex="E = \textcolor{ke}{\tfrac{1}{2}mv^2} + \textcolor{pe}{mgh}"
Say: "This |k|part is the energy of motion."
@k mark b brace of=f[ke] label="motion"
Say: "And this part is the energy of |h|height."
@h hide b
with mark e brace of=f[pe] label="height"
```

### The moment a part was built for
Use once in a part that has one: the sentence where the thing the part is about happens. Not in a part that only
sets up, and never twice.
Tools: `stress x` on the line before that sentence, `x` the thing it happens to. The rest of the stage steps back,
what happens to `x` (and what is drawn from the same number) runs slowly, and the stage holds a beat before
the next sentence. No `wait` after it, no `focus` with it; keep the sentence short.
```
schema axes x=[-0.5,3] y=[-1,9] xlabel="x" ylabel="x²"
mark f path fn={x^2} label="x²"
mark h param value=1.5
mark p dot x=1 y={f(1)} label="P"
mark q dot x={1+h} y={f(1+h)} label="Q"
mark sec line x1=1 y1={f(1)} x2={1+h} y2={f(1+h)} extend=1 label="the line through both"
Say: "Two points on the curve, [p]P and [q]Q, and the [sec]line through them."
stress sec
Say: "Now Q |slides|slides down the curve toward P."
@slides morph h.value -> 0.01 2s
with link near similar q -- p
Say: "The line never vanishes. It settles, and where it settles is the tangent at P."
```

### The working of a step you skip, small
Use when you say the result of a calculation you don't walk through, and a careful learner would want to check it:
a product that isn't instant, a carry, a borrow, a jump in the algebra. Not for sums anyone does in their head.
Tools: a `brace` under the term with the working as its `label`, or a `label … at=` the cell; never read aloud,
never pointed at; `hide` it when the step is behind you.
```
mark d array items=["C",8] label="two hundred, in hex"
mark s tex tex="\textcolor{p}{12 \times 16} = 192"
mark wk brace of=s[p] label="120 + 72 = 192"
Say: "Twelve sixteens is 192, so the left digit is [d[0]]C."
mark wk2 label text="200 − 192 = 8" at=d[1]
Say: "And [d[1]]eight are left over."
hide wk
with hide wk2
```

### A tool with a lesson of its own: a card
Use when a sentence leans on something worth a lesson by itself (the dot product, the chain rule), after you have
said what this answer needs of it. Rare: most parts have none.
Tools: `tool "Name"` on the line after that sentence: a card comes up there, which opens a lesson on the tool and
brings the learner back. `part "…"`, a scene's first line, names the part on their timeline. Neither draws anything.
```
part "Two lists, one number"
mark a array items=[1,2,3] label="a"
mark b array items=[4,5,6] label="b"
Say: "Multiply them pair by pair, [a]these with [b]these, and add: that's a dot product, a weighted sum."
tool "The dot product"
mark s tex tex="1\cdot 4 + 2\cdot 5 + 3\cdot 6 = 32"
Say: "Here it comes to 32."
```

### Rule something out, or confirm it
Use for a wrong guess, a misconception, a case that fails; and for the one that works.
Tools: `cross of=`, `check of=`. Keep the crossed thing visible: the learner should see what was wrong.
```
mark g box guess label="heavier falls faster"
mark r box result label="same time"
Say: "The tempting answer is |no|wrong: they land |yes|together."
@no mark x cross of=g
@yes mark c check of=r
```

### Count, or go through items in order
Use when the order or the count is the point.
Tools: `indicate a[0:4] stagger=0.4s` (cells one after another); things declared together already enter one after another.
```
mark a array items=[7,7,7,7,7] label="five sevens"
Say: "Count them: |count|five."
@count indicate a[0:4] stagger=0.35s
```

### Show where a value comes from and where it goes
Use when a number moves: into a formula, onto the other side of an equation, through a network.
Tools: `send x -> y` (a copy travels and lands); `via=<link>` to travel along a link. Then the target shows the new value.
```
mark a array items=[3,4] label="sides"
mark f tex tex="c^2 = \;?"
Say: "The two sides go |in|into the formula: twenty-five."
@in send a[0:1] -> f stagger=0.3s
with mark f tex="c^2 = 3^2 + 4^2 = 25"
```

### Combine parts into a total
Use for a sum, a count, a vote, a product: many become one. Show the parts going in AND the total arriving.
Tools: `send a[i:j] -> total stagger=` then the total's value, both on the words that say them.
```
mark a array items=[2,5,1] label="parts"
mark t box label="total"
Say: "Add them |add|up: the total is |sum|eight."
@add send a[0:2] -> t stagger=0.3s
@sum mark t label="total 8"
```

### Apply the same step along something (slide and compute)
Use for convolution, a moving average, matching a pattern along a string: a small thing visits each position and
computes there. At every stop show the work, not just the slide.
Tools: seat it with `on=x[i:j]`, re-mark `on=` to slide; `send` the covered cells into the output; the result lands as said.
```
mark x array items=[1,2,3,4] label="input"
mark y array items=[" "," "] label="output"
mark k array items=[1,1,1] on=x[0:2] label="kernel"
Say: "Multiply and |add|add: |sum|six."
@add send x[0:2] -> y[0] stagger=0.3s
@sum mark y items=[6," "]
Say: "Slide |s|one step: |sum|nine."
@s mark k on=x[1:3]
with send x[1:3] -> y[1] stagger=0.3s
@sum mark y items=[6,9]
```

### Turn each item into a new one
Use for "double each", "square each", a function applied element by element: input and output side by side.
Tools: `send a[i:j] -> b[i:j] stagger=` (each lands on its own cell), then the new values.
```
mark a array items=[1,2,3] label="x"
mark b array items=[" "," "," "] label="x squared"
Say: "Square |each|each one."
@each send a[0:2] -> b[0:2] stagger=0.3s
with mark b items=[1,4,9]
```

### A weighted sum
Use for "inputs times weights, added" (a neuron, a grade, a score): the weights live on the links, each product
appears on its link as it is said, and the node shows the sum.
Tools: `link … label= w=`; re-mark a link's label to show its product; the node's label for the sum.
```
schema graph
mark x1 box input label="x₁ = 2"
mark x2 box input label="x₂ = 3"
mark s box node label="Σ"
link w1 arrow x1 -> s label="w₁" w=0.5
link w2 arrow x2 -> s label="w₂" w=-1
Say: "Each input is |mul|multiplied by its weight, and the node |add|adds them: minus two."
@mul mark w1 label="2 × 0.5"
with mark w2 label="3 × −1"
@add mark s label="Σ = 1 − 3 = −2"
```

### A share of the whole
Use for "normalise", "percent of", "probabilities add to one": show the total, then each part divided by it.
Tools: the parts as an array; the total; re-mark the parts as shares on the word.
```
mark a array items=[2,3,5] label="votes"
mark t box label="total 10"
Say: "Divide each by the |total|total, and the shares |add|add up to one."
@total send a[0:2] -> t stagger=0.25s
@add mark a items=[0.2,0.3,0.5] label="shares"
```

### Repeat until it settles
Use for iterative methods (Newton's method, gradient steps, a simulation converging): each step is its own beat and
the path stays visible.
Tools: re-mark the state step by step with `trail=all`; each re-mark on the word "again" / "next".
```
schema axes x=[0,4] y=[0,4]
mark p dot x=3.5 y=3.5 trail=all label="guess"
Say: "Step |one|toward the answer, and |again|again."
@one mark p x=2.4 y=2.4
@again mark p x=2.05 y=2.05
```

### Parts that add up (superposition)
Use for waves, forces, vectors: the parts in their colours, then their sum in white on the same picture.
Tools: `path` per part with its `color=`; the sum as one more path, appearing on the word.
```
schema axes x=[0,6.3] y=[-2.2,2.2]
mark a path fn={sin(x)} color=blue label="one"
mark b path fn={sin(2*x)} color=orange label="two"
Say: "Add them, point by point, and you get the |sum|sum."
@sum mark s path fn={sin(x)+sin(2*x)} color=white label="sum"
```

### Compare quantities
Use when "bigger", "twice", "more than" is the claim. Same baseline, side by side, difference marked.
Tools: `bar` marks (bars are only for comparing quantities); a `brace` on the difference; values readable on the bars.
```
mark old bar price=40 label="before"
mark new bar price=60 label="after"
Say: "The new price is |more|half again as much."
@more indicate new
```

### Same, or different
Use for "these share", "the same weight", "each has its own", groups and classes.
Tools: colour means identity: one shared `color=` (links) or category (marks) on exactly the things that are the same;
`colors=[teal,-,teal]` on array cells; distinct labels for "each has its own".
```
mark a array items=[1,2,3,4,5,6] colors=[-,teal,-,teal,-,teal] label="numbers"
Say: "The |even|even ones share a colour."
@even indicate a[1]
```

### Joined, with no first step: a cycle, a circuit, a molecule, a network
Use when things are connected and there is no order to read them in: a cycle that comes back to its start, the
parts of a circuit, the atoms of a molecule, cities and roads, who knows whom. Say what is joined to what and
the stage draws the ring or the network, with no coordinates. This is for when the joining is the point. When
the look itself is the lesson (benzene's hexagon with its circle, a circuit drawn the way a textbook draws
it), draw that on a plane as you would have.
Tools: `schema graph`. A plain connection is `link w line a -- b`; a cycle is arrows all the way round
(`a -> b`, ... back to `a`). A process with a first step and a last one is still a flow (the next move).
```
schema graph
mark sea box label="the sea"
mark vapour box label="water in the air"
mark cloud box label="clouds"
mark rain box label="rain and snow"
mark river box label="rivers"
link up sea -> vapour label="the sun warms it"
link cool vapour -> cloud label="it cools"
link fall cloud -> rain
link land rain -> river
link home river -> sea
Say: "Water is never used up. It goes round: [sea]the sea, the air, [cloud]clouds, [rain]rain, [river]rivers, and back to the sea."
Say: "There's no first step. Start anywhere and you come back to where you started."
```

### Cause and effect, the steps of a process
Use for mechanisms, pipelines, chains of events: things as boxes, causes as arrows; the flow reads left to right.
Tools: `mark … box`, `link … arrow a -> b label=`; `send x -> y via=<link>` to move something through the chain;
`group … part-of=[…]` for stages that belong together.
```
schema graph
mark heat box cause label="heat"
mark ice box state label="ice"
mark water box state label="water"
link m arrow ice -> water label="melts"
link h arrow heat -> ice
Say: "Add |heat|heat and the ice |melt|melts."
@heat send heat -> ice
@melt indicate m
```

### Messages between parties
Use for protocols, conversations, requests and replies: who sends what to whom, in order.
Tools: `schema sequence`; parties as boxes; each message a `link` in the order written, labelled.
```
schema sequence
mark c box party label="client"
mark s box party label="server"
Say: "The client |ask|asks, and the server |reply|replies."
@ask link m1 arrow c -> s label="GET /"
@reply link m2 arrow s -> c label="200 OK"
```

### A hierarchy, a branching process, recursion
Use when one thing splits into several: a call tree, a probability tree, a family, a taxonomy. It draws top-down.
Tools: boxes and a `link` from each parent to each child; re-mark a node's label to fill in its result.
```
schema graph
mark f3 box call label="f(3)"
mark f2 box call label="f(2)"
mark f1 box call label="f(1)"
link a arrow f3 -> f2
link b arrow f3 -> f1
Say: "f of three asks two smaller |q|questions."
@q indicate f2
with indicate f1
```

### A quantity that changes, and what depends on it
Use for "as x grows…", a rate, a parameter worth playing with. Morph one value; everything written in terms of it follows.
Tools: `mark k param value=`; `{expr}` in other things' properties; `morph k.value -> …`; `set=learner` gives a slider.
```
schema axes x=[0,4] y=[0,16]
mark k param value=1 range=[0,3] label="steepness k" set=learner
mark f path fn={k*x^2} label="k·x²"
Say: "Turn up the |k|steepness and the curve climbs faster."
@k morph k.value 1 -> 3 2s
```

### Motion and physical systems
Use for anything that moves or has parts in real places: draw the parts where they are, and move what moves.
Tools: `schema plane x=[…] y=[…]`; `circle` `rect` `polygon` `vector`; a hidden `param` clock with `x={…}`; `trail=`.
```
schema plane x=[0,10] y=[0,6]
mark t param value=0
mark ball circle x={1 + 2*t} y={5 - 0.5*t^2} r=0.3 trail=all label="ball"
Say: "It moves across steadily and |falls|falls faster and faster."
@falls morph t.value 0 -> 3 2.5s ease=linear
```

### A figure built from its own points
Use when the picture is geometry: a construction, a triangle and its special points, a reflection, rays of light.
Type only the points the figure starts from. Every later thing is said by how it stands to them, so the picture
is exact, and one `morph` of a starting point shows the claim holding for every shape, not just the one drawn.
Tools: `link s line A -- B` (a side), `between=[A,B]`, `meet=[s,t]` (`side=top` when they cross twice),
`foot=[P,s]`, `circle at=O through=A`, `line from=O through=P` (a ray), names in `pts=[A,B,C]`.
Give one starting point a learner's number (`param … range=[a,b] set=learner`) and it is theirs to drag: they take the
corner in their own hand and the whole figure follows it.
```
schema plane x=[-1,9] y=[-1,6.5] grid=false axes=false
mark cx param value=3 range=[0.5,7.5] set=learner label="slide C"
mark A dot x=0 y=0 label="A"
mark B dot x=8 y=0 label="B"
mark C dot x={cx} y=5.5 label="C"
mark tri polygon pts=[A,B,C]
Say: "Take any triangle."
mark Ma dot between=[B,C] label=""
mark Mb dot between=[A,C] label=""
link ma line A -- Ma color=teal
link mb line B -- Mb color=teal
mark G dot meet=[ma,mb] label="G"
Say: "Join two corners to the middle of the side across from each. The two lines cross at [G]G."
mark Mc dot between=[A,B] label=""
link mc line C -- Mc color=yellow
Say: "Now the [mc]third one. Nothing forced it through G, and it goes through G anyway."
Say: "Move the corner |far|anywhere: all three still meet. Now you: drag C yourself and try to pull them apart."
@far morph cx.value -> 6.5 2s
```

### Functions, slopes and areas
Use for rates, derivatives, integrals, growth: the curve itself, with the thing the idea is about drawn on it.
Tools: `schema axes` with `xlabel`/`ylabel`; `path fn=`; a point on the curve as `dot on=f x=` (morph its `x` to slide it; `{p.y}`
is its height); a `line` through two points or with `slope=`; `region of= from= to= n=`; `camera zoom= on=` then `camera reset`.
```
schema axes x=[0,4] y=[0,9] xlabel="x" ylabel="x²"
mark f path fn={x^2} label="x²"
mark a region of=f from=0 to=3 n=6 label="area"
Say: "The area under it, in |slices|slices."
@slices indicate a
```

### Many samples, a distribution
Use for averages, spread, randomness: show the samples themselves piling up.
Tools: `schema numberline … bin=`; `dot` marks with values, added a beat at a time; `{mean(score)}`.
```
schema numberline prop=score range=[0,10] bin=1
mark s1 dot score=4
mark s2 dot score=5
mark s3 dot score=5
Say: "Each roll lands in its |bin|bin, and the pile grows."
@bin mark s4 dot score=6
```

### Many samples the stage draws itself
Use when the samples come from a process you can state (dice, coin flips, noise): state it once and the stage rolls.
Tools: `each k in 1..N:` with a draw (`randint`, `coin`, `rand`, `randn`); counts (`count`, `mode`, `mean`) for what you say about them.
```
schema numberline prop=total range=[2,12] bin=1
each k in 1..40: mark r{k} dot roll total={randint(1,6,k) + randint(1,6,k,2)}
mark avg label total={mean(total)} label="mean"
Say: "Roll two dice and stack each total: here are {count(total)} rolls."
Say: "Now |more|keep rolling."
@more each k in 41..160: mark r{k} dot roll total={randint(1,6,k) + randint(1,6,k,2)}
Say: "After {count(total)} rolls the tallest pile stands at {mode(total)}, and the mean has settled near {mean(total)}."
```

### A simulation that follows a number
Use for "what if the chance were different": the same games played again at every chance, so the piles slide and never reshuffle.
Tools: a `param` (with `set=learner` when they should try it); draws that take it (`coin(p, i, g)`); a formula with `\val{…}` for the exact answer beside the simulated one.
```
schema numberline prop=heads range=[0,10] bin=1
mark p param value=0.5 range=[0,1] set=learner label="chance of heads"
each g in 1..120: mark g{g} dot game heads={sum(i, 1, 10, coin(p, i, g))}
mark avg label heads={mean(heads)} label="mean"
mark ex tex tex="P(\text{exactly 5}) = \val{binompmf(5, 10, p)}"
Say: "Each dot is one game of ten flips of a fair coin, and the piles lean on five."
Say: "Now |tilt|tilt the coin, and every game slides to the right."
@tilt morph p.value -> 0.8 3s
Say: "The mean followed to {mean(heads)}, and exactly five heads became rare."
```

### A method of steps: every step is a value
Use for Newton's method, bisection, a fixed point, steps downhill: the steps stand on the picture, and move the start and they all re-flow.
Tools: `iter(x, x0, n, rule)` for step n; `root(…)`, `argmin(…)` for where it is heading; `each` for the steps.
```
schema axes x=[0,3.2] y=[-2.5,7]
mark x0 param value=3 range=[0.5,3] set=learner label="start"
mark f path fn={x^2 - 2} label="f"
each k in 0..4: mark s{k} dot step x={iter(x, x0, k, x - (x^2 - 2)/(2x))} y=0
Say: "Start at [s0]three. Each step slides down the tangent to the axis: [s1]{s1.x}, then [s2]{s2.x}."
Say: "Now |move|move the start."
@move morph x0.value -> 1 2s
Say: "A different start, and the steps land on the same place, {root(x, 0, 3, x^2 - 2)}."
```

### A line through points, and how far each one misses
Use for least squares, regression, correlation, an outlier: the line is the stage's, so a point that moves pulls it.
Tools: `fit(x, y, at)`, `slope`, `intercept`, `corr` over the dots; the line as `path fn={fit(x, y, x)}`; each miss as a square (`rect`) by `each`; one point on a learner's number.
```
schema plane x=[0,9] y=[0,7]
mark h param value=5.6 range=[0.5,6.5] set=learner label="last point's height"
mark d1 dot pt x=1 y=1.2 label=""
mark d2 dot pt x=2.5 y=3.1 label=""
mark d3 dot pt x=4 y=2.4 label=""
mark d4 dot pt x=5.5 y=4.6 label=""
mark d5 dot pt x=7 y={h} label=""
mark best path fn={fit(x, y, x)} label="best line"
each k in 1..5: mark d{k} miss={d{k}.y - fit(x, y, d{k}.x)}
each k in 1..5: mark s{k} rect square x={d{k}.x + abs(d{k}.miss)/2} y={d{k}.y - d{k}.miss/2} w={abs(d{k}.miss)} h={abs(d{k}.miss)} area={d{k}.miss^2} label=""
Say: "Each [s2]square is one point's miss, squared. The best line makes them add up to the least: {total(area)}."
Say: "|Pull|Pull the last point down, and the line follows."
@Pull morph h.value -> 1.5 2s
Say: "Its slope is {slope(x, y)} now."
```

### Two equations, one answer
Use for a system of two equations, lines that meet, no solution: the meeting point is the stage's, never typed, so a line can tilt and the answer slides.
Tools: each equation as a `path`; the answer as a dot at `solvex(a, b, e, c, d, f)`, `solvey(…)` for `ax + by = e`, `cx + dy = f`; one coefficient on a learner's number. Parallel lines have no value: the dot is gone.
```
schema axes x=[-1,6] y=[-1,6]
mark m param value=1 range=[-1.5,1.5] set=learner label="second line's slope"
mark one path fn={5 - x} label="x + y = 5"
mark two path fn={m*x - 1} label="y = m x − 1"
mark meet dot answer x={solvex(1, 1, 5, -m, 1, -1)} y={solvey(1, 1, 5, -m, 1, -1)} label="both true here"
Say: "Each equation is a line. Only [meet]one point is on both: x {meet.x}, y {meet.y}."
Say: "|Tilt|Tilt the second line, and the answer slides along the first."
@Tilt morph m.value -> 0.25 2s
Say: "Now they meet at x {meet.x}."
```

### The directions a matrix keeps
Use for eigenvectors, singular values, what a matrix does to a circle. The directions are worked out by the stage, never typed: then the matrix's own numbers can sit on a slider and the picture stays true.
Tools: `eig1x` `eig1y` `eig2x` `eig2y` (unit arrows the matrix only stretches, by `eig1` and `eig2`); `sv1` `sv2`, `sv1x` … for the ellipse a circle becomes.
```
schema plane x=[-4,4] y=[-3,3]
mark b param value=1 range=[0,2] set=learner label="b"
mark circ path xt={cos(t)} yt={sin(t)} range=[0,6.2832] label="unit circle"
mark img path xt={2*cos(t) + b*sin(t)} yt={b*cos(t) + 2*sin(t)} range=[0,6.2832] label="where the matrix sends it"
mark e1 vector x=0 y=0 dx={eig1(2, b, b, 2)*eig1x(2, b, b, 2)} dy={eig1(2, b, b, 2)*eig1y(2, b, b, 2)} label="stretched by {eig1(2, b, b, 2)}"
Say: "The matrix turns most arrows. [e1]This one it only stretches, by {eig1(2, b, b, 2)}."
Say: "|Change|Change the matrix, and the arrow stays on its line."
@Change morph b.value -> 1.6 2s
Say: "Now it is stretched by {eig1(2, b, b, 2)}."
```

### The bits of a number
Use for binary, overflow, two's complement, masks and shifts: the pattern is worked out, so it cannot be wrong.
Tools: `\val{bin(n, 8)}` for the pattern (`hex`, `oct`); `bit(n, i)`, `unsigned(x, w)`, `signed(x, w)`, `band` `bor` `bxor` `shl` `shr`.
```
mark a param value=5 label="a"
mark b param value=2 label="b"
mark pat tex tex="\val{a} + \val{b} = \val{a + b} \;\to\; \texttt{\val{bin(a + b, 4)}} \;\to\; \text{signed: } \val{signed(a + b, 4)}"
each k in 0..3: mark c{k} box bit value={bit(unsigned(a + b, 4), 3 - k)} label="2^{3 - k}"
group nibble c0 c1 c2 c3 label="four bits"
Say: "Five plus two is {a + b}, and it still fits in four bits."
Say: "Add |one|one more."
@one morph b.value -> 3 1s
Say: "The top bit turns on, and read as a signed number that is {signed(a + b, 4)}."
```

### More than the stage can hold: zoom out
Use when the real thing is bigger than what fits one by one: thousands of trials, a long run, a huge list. The
learner should never hear that it is too much to draw: keep the same picture, let it get smaller, and say what one
mark now stands for.
Tools: keep adding samples and the pile shrinks its dots by itself, then closes up into a solid column (a python
list with `each` brings up to 200 a line); past that, put the new unit on the stage on its word (`tex`) and let what
settles be seen settling (`morph` the average, the shares). Big counts go on the stage (`label="{sim.n} games"`).
```
schema numberline prop=won range=[-2,5] bin=1
mark g1 dot game won=-1 label=""
mark g2 dot game won=4 label=""
mark g3 dot game won=-1 label=""
mark avg label won=0.67 color=yellow label="average so far"
Say: "Three games in, the [avg]average says you're winning."
Say: "Now play |more|a lot more. The piles shrink to make room, and the [avg]average slides down."
@more mark g4 dot game won=-1 label=""
with mark g5 dot game won=-1 label=""
with mark g6 dot game won=-1 label=""
with mark g7 dot game won=-1 label=""
with mark g8 dot game won=4 label=""
with mark g9 dot game won=-1 label=""
with morph avg.won -> -0.44 1.5s
Say: "From here each dot stands for |unit|a hundred games: the piles keep their shape, and the [avg]average has stopped moving."
@unit mark games tex tex="\text{each dot} = 100 \text{ games}"
with morph avg.won -> -0.17 1.5s
```

### Proportions and conditional probability
Use for "a fraction of a fraction", base rates, mixtures: area is the quantity.
Tools: `area parts=[…] labels=[…]`, `by=[[…],[…]]` to split each strip again; point at a piece with `d[i][j]`.
```
mark d area parts=[1,9] labels=[sick,healthy] colors=[red,-]
Say: "One in ten is |sick|sick."
@sick indicate d[0]
```

### A formula as the summary of what they saw
Use after the picture: each symbol in the colour of its thing; a derivation is one formula that grows.
Tools: `tex` with `\textcolor{id}{…}`; `morph f.tex -> "…"` (shared symbols glide, new ones light up);
`\begin{aligned}` lines for steps; `\val{}` for live values.
```
mark v param value=3
mark f tex tex="d = \textcolor{v}{v}\,t = \val{v*2}"
Say: "Distance is speed times |time|time."
@time indicate f
```

### A derivation that grows, with a beat after the step that matters
Use for algebra: one step per sentence, each a morph of the one formula; after the step the next step builds on
(the subgoal), a digest sentence that reads the result off the stage in other words, pointing, then silence.
Tools: `morph f.tex` per step; `[f]` and `f[part]` to point while reading it back; `wait 2s` (a subgoal),
`stress f` before the crux and `wait 3s` after its question or re-framing. Not after routine steps.
```
mark f tex tex="\begin{aligned} x^2 + 6x + 2 &= 0 \end{aligned}"
Say: "Move the two to the other |side|side."
@side morph f.tex -> "\begin{aligned} x^2 + 6x + 2 &= 0 \\ x^2 + 6x &= -2 \end{aligned}" 1.2s
Say: "Take half of the six and square it, and add that nine to |both|both sides."
@both morph f.tex -> "\begin{aligned} x^2 + 6x + 2 &= 0 \\ x^2 + 6x &= -2 \\ x^2 + 6x + 9 &= 7 \end{aligned}" 1.2s
Say: "Now the left side is a perfect |sq|square."
@sq morph f.tex -> "\begin{aligned} x^2 + 6x + 2 &= 0 \\ x^2 + 6x &= -2 \\ x^2 + 6x + 9 &= 7 \\ \textcolor{sq}{(x+3)^2} &= 7 \end{aligned}" 1.2s
Say: "So what we |have|have now: x plus three, all squared, is seven. One thing squared, nothing else on the left."
@have mark b enclose of=f[sq] label="one square"
wait 2s
```

### Two views of one thing
Use when a second picture adds something: a network and its loss, a signal and its spectrum. Tie them by colour.
Tools: named schemas (`schema net graph label="…"`, `schema loss axes … label="…"`), each followed by its marks.
```
schema data numberline prop=v range=[0,10] label="the data"
mark p1 dot v=3
mark p2 dot v=7
schema stats graph label="its summary"
mark m box stat label="mean 5"
Say: "Two points, and their |mean|mean."
@mean indicate m
```

### Zoom into a detail
Use when the claim lives at a small scale: a curve looking straight up close, one cell of a big grid.
Tools: `camera zoom=8 on=<id>` on the word, then `camera reset` (axes and plane only).
```
schema axes x=[0,4] y=[0,16]
mark f path fn={x^2} label="x²"
mark p dot on=f x=2 label="P"
Say: "Up |close|close, the curve is nearly straight. |back|Back out."
@close camera zoom=12 on=p
@back camera reset
```

### Grids and tables
Use for matrices, boards, dynamic-programming tables, truth tables: cells in rows and columns.
Tools: `array cols=… items=[…]`; `M[r][c]`, a row `M[r][:]`, a column `M[:][c]` for `enclose`, `focus`, `indicate`.
```
mark M array cols=3 items=[1,1,1,1,2,3,1,3,6] label="paths"
Say: "Each cell is the |sum|sum of the one above and the one to the left."
@sum mark r enclose of=M[1][1]
```

### A surface, and a point that moves on it (3D)
Use when a quantity depends on two inputs (height over a map, a loss over two weights, f(x, y)) and its shape is the point.
Tools: `schema space` with ranges; `surface fn=`; a `dot on=` the surface (its `z` comes from it), `drop=true` and `trail=all`;
`camera spin` so the shape reads; a label carrying the value you say. Pairs with: the formula in the band.
```
schema space x=[-3,3] y=[-3,3] z=[0,4]
mark L surface fn={0.4*(x^2 + y^2)} label="loss"
mark p dot on=L x=-2 y=-2 trail=all drop=true label="you"
mark v label at=p label="loss" value={p.z}
camera spin
Say: "The loss is the height: here it is {p.z}."
Say: "One |step|step downhill, and it drops to {p.z}."
@step morph p.x -> -1 1s
with morph p.y -> -1 1s
```

### Vectors in space, and what is perpendicular (3D)
Use for the cross product, normals to a plane, torque, anything that points out of a flat thing.
Tools: `vector` with `dz`; the flat thing as a `polygon` face (x,y,z triples) or a `plane`; `camera view=front` (or
`orbit=`) on the word that says perpendicular, so the right angle is plain.
```
schema space x=[-1,3] y=[-1,3] z=[-1,5]
mark a vector dx=2 dy=0 dz=0 label="a"
mark b vector dx=1 dy=2 dz=0 label="b"
mark P polygon pts=[0,0,0, 2,0,0, 3,2,0, 1,2,0] label="area 4"
mark c vector dx=0 dy=0 dz=4 label="a × b"
Say: "The cross product stands straight up from the parallelogram, as long as its area: four."
Say: "From the |up|front, it is plainly perpendicular."
@up camera view=front
```

### A 3x3 matrix moves all of space (3D)
Use for linear maps in three dimensions and the determinant as a volume.
Tools: `grid space m=[9 numbers]` (the lattice and the unit cube), morphed to the matrix; the basis `vector`s morphed
with it; the volume in a formula; `camera spin` to see the slanted box.
```
schema space x=[-3,3] y=[-3,3] z=[-3,3]
mark G grid space m=[1,0,0, 0,1,0, 0,0,1]
mark i vector dx=1 dy=0 dz=0 color=green label="i"
mark k vector dx=0 dy=0 dz=1 color=blue label="k"
mark d tex tex="\det M = 1"
camera spin
Say: "The unit cube has volume one."
Say: "Apply the matrix, and the cube |go|becomes a slanted box of volume three."
@go morph G.m -> [2,0,0, 0,1,0, 0.5,0,1.5] 2s
with morph i.dx -> 2 2s
with morph i.dz -> 0.5 2s
with morph k.dz -> 1.5 2s
with mark d tex="\det M = 3"
```

### Tidy what's done
Use when the stage fills up or a part of the explanation is over.
Tools: `hide <id>` dims it to a ghost in place (nothing else moves; a note such as a cross or an enclose disappears); `scene "…"` starts a fresh stage for a new topic.
```
mark a box step label="step 1"
mark b box step label="step 2"
Say: "Step one is |done|done."
@done hide a
```
