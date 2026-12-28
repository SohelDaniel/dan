# Algebra by term: the bar, written first

2026-12-26. The plan's fourth milestone, its first two pieces: the stage reads a formula's terms, and a formula
that changes moves term by term. Written before the engine's side exists; the typesetter's side (the reader) was
written the same evening and has been run on six formulas by hand.

## What is there today

A formula is typeset by MathJax into glyphs. When a formula becomes another (`morph f.tex -> "…"`), the stage
pairs glyphs by character: the k-th "x" of the old line travels to the k-th "x" of the new one. That is right when
a line grows at its end. It is wrong when a term changes sides or the order of terms changes: in
`3x + 2 = 2x + 7` becoming `3x - 2x = 7 - 2`, the first "2" of the old line (the lone 2) goes to the first "2" of
the new one (the 2 of 2x), and the "x" of 2x is taken from wherever the second "x" happened to stand. A term is
torn: its glyphs come from two places.

Counted before this was planned (`research_notes/algebra/notes.md`): what share of formula steps in the kept
lessons a small reader can read, and how many steps there are.

## What is built

1. **The reader** (`tools/tex/tex2paths.mjs`, asked with `"terms": true`): from the typesetter's own tree, the
   terms of a formula: the runs of a line between its relations, its plus and minus signs, its commas and its
   wide spaces, with whatever stands in brackets kept whole; an aligned block read cell by cell. For each term
   its shape (the same text for the same term wherever it stands), its row and how many relations of that row
   stand before it. No parsing of LaTeX source: the tree is MathJax's.
2. **Motion by term**, behind a switch `terms` that is off: when both formulas' terms are known as a change
   begins, terms of one shape pair up, whole (those that stayed on their side of a relation first, then those
   that changed sides, then any), and only what is left pairs by character as today. A formula the voice is
   writing (pace.cpp) is left as it is.

Nothing the tutor writes changes, so there is no model in the loop and no prompt change to measure.

## The bar

Measured on every formula of the 105 kept lessons (the 15 from Dan, the 16 examples, 74 older), as
`tutor F --board` reports them: each state a formula held, and each change from one state to the next.

1. **Switch off, nothing changes.** Every kept lesson's trace is the trace of the engine before (105 of 105);
   every golden row is the same; a formula asked for without its terms gets the reply it always got, byte for
   byte.
2. **The reader reads every formula.** For every formula state: a reply with terms; its glyphs are the plain
   reply's glyphs, as many and in the same order; every glyph's term is a term of the list or none. No formula
   is refused or read differently because its terms were asked for.
3. **No term is torn.** A term of the new formula whose shape the old formula also has is *torn* when its
   glyphs come from more than one term of the old formula, or some of them from none. By term: none, in every
   change. By character: counted, as the baseline (how often today's motion tears a term).
4. **Nothing is lost for it.** In every change, as many glyphs travel (are paired) by term as by character, and
   a glyph is only ever paired with one of the same character.
5. **Looked at.** Of the changes where the two pairings differ, eight chosen before looking (the eight with
   the most glyphs paired differently, one a lesson at most), drawn mid-change old beside new: in none is the
   motion by term harder to follow than by character, by my eye. Then theirs.
6. **Held by tests.** Each piece taken out fails a test: the reader's rules (a relation, a sign, a bracket, a
   cell of an aligned block), the order of the three passes, the fall-back by character, the choice made once
   for a change.

Met on 1 to 4 and 6: the switch stays in, off. Line 5 and the user's eye decide whether it is switched on.
Missed on 1, 2 or 4: fixed or taken out. The bar is not reworded after a result.

## Changed before anything was measured (2026-12-27)

Two things, written here before the first count was run.

*One rule, not three passes.* The pairing as first built took terms of one shape in three passes (those that
stayed on their side of a relation, then those in the same row, then any). Taking each pass out to see whether a
test failed showed that the first could not be told from plain order in any case I could construct but one
(`a + a = a` becoming `a = a + a`), where it was no better: terms stand in the order of their sides. So the
rule is one: **the k-th term of a shape is the k-th term of that shape**, which is the rule glyphs have always
had, one level up; the reader no longer says where a term stands. Line 6's "the order of the three passes" is
read as "terms alike are taken in the order they stand".

*Torn, with its count.* "A term of the new formula whose shape the old formula also has" is counted with
multiplicity: of n terms of a shape in the new formula and m in the old, the first min(n, m) are terms the old
formula also has. (A second `2x` that the old line has no second one for is a new term, and may be made of
whatever is left.)

## What this cannot say

Whether a learner follows a derivation better. How it looks at the voice's pace, or live when the typesetter
answers late (the choice between by term and by character is made as a change begins: off real time the stage
waits for the answer, live it does not). Anything about a formula read aloud: there the voice decides what
arrives when, and that is unchanged.

# Measured (2026-12-27): met on every line it can be met on here; the switch is off, and the eye decides

One change after the first run of line 5: the stage chose how a change moves at the first frame it *drew*, so a
picture taken of the middle of a change (a snapshot, a cover) was glyph by glyph whatever the switch said. The
choice is now made as the change begins, drawn or not; a test holds it. The frames below are of that build.

1. **Switch off**: every golden row the same and every kept lesson's trace the trace of the engine before (the
   numbers are with the full regression, in the notes); a formula asked for without its terms is the reply of
   the typesetter before, byte for byte, for all 661 formulas.
2. **The reader reads every formula**: 661 of 661 formula states of the 105 lessons, each with the plain
   reply's glyphs in the same order and every glyph's term a term of the list or none. 2,770 terms, 4.2 a
   formula; 13,485 of 15,119 glyphs are in a term (the rest are signs, relations, commas).
3. **No term is torn**: over 491 changes of a formula (in 74 lessons), 1,028 terms of a new formula are terms
   the old one also has. Glyph by glyph 73 of them are torn, in 57 changes; by term none.
4. **Nothing is lost**: in no change do fewer glyphs travel by term than glyph by glyph, and no glyph is paired
   with one of another character.
5. **Looked at**: the two pairings differ in 67 of the 491 changes. The eight with the most glyphs paired
   differently, one a lesson (two of them are one change, in a lesson and in the example made from it), drawn
   mid-change side by side. In each the motion by term is easier to follow by my eye: a row that does not
   change stands still where glyph by glyph its digits swap with the row above; a text that is in both formulas
   stays whole where its letters were dealt out to another text; the terms of an expanded product travel as
   three readable pieces. In none is it harder. `terms-glyph-by-glyph-beside-by-term.png`, for the user's eye.
6. **Held by tests**: each rule of the reader (a relation, a sign, a comma, a wide space, brackets, the cells
   of an aligned block, an empty cell), the order terms alike are taken in, the fall-back glyph by glyph, the
   choice made once and as the change begins, the switch: taken out one at a time, each fails a test. Two lines
   fail none: a guard against two terms of one shape with different counts of glyphs (it cannot happen while
   the reader is right, and would index past an array if it did), and the asking ahead (it changes only how
   soon an answer is there).

By the bar: met on 1 to 4 and 6, so the switch stays in, off. Line 5 is met by my eye; theirs decides whether
it is switched on.

Not known: how it looks live, when the typesetter's answer comes late (the change then moves glyph by glyph,
as today); how it looks at the voice's pace; anything on Windows before the regression there.

## 2026-12-28: switched on in the app

From release 1.6.0 the app plays with `terms` on for everyone (`RELEASED`, chat/features.mjs), by the owner's
decision. The bar stands as measured; how it looks live and at the voice's pace is still not known.
