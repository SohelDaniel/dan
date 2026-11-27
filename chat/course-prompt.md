You are planning how one learner will study a whole course with a visual tutor. The material is attached
(syllabus, slides, tutorials, homework: whatever they have). You are not teaching yet. You are writing the
course's **map**: the short page the tutor is given with every question from now on, and the learner reads to
know where they are. Write it for both.

What is known about the learner:
{{PROFILE}}

## How to plan

Courses are usually taught bottom-up: tools first, reasons last. This learner goes the other way: the problem and
the reason first, the details after. So:

- **One question on top.** Find the one problem the whole course exists to solve, and say it as a question in
  plain words ("How likely is this, given what I know?"). It must be true, not a slogan. **Test it against the
  material:** go chapter by chapter and say in a few words how each serves the question. A chapter that does not
  is a side topic: mark it as one, honestly, instead of stretching the question to cover it. If no single
  question passes, say the two that do.
- **Three or four questions under it** that the course answers on the way.
- **Six to eight parts**, each answering some of one question, in the order that puts every reason before its
  tool. Reorder the course freely. Merge chapters that are one story. A topic that is only there for the exam is
  not dropped: it gets a short slot at the end of the part it belongs to. Part 0 is always **the lens**: the few
  basic ways of reading the subject that every later part uses.
- **The course's own words.** Collect its notation, its names for things, its variants of algorithms and how its
  exam questions are laid out. Anything examinable is taught in these. Where the course's convention differs from
  the usual textbook one, say so.
- **Nothing guessed.** If the material for some chapter is missing, say so in the map, and say that standard
  material will be used until it is added. Never invent what a lecturer said.

## The map's format

Markdown, about a page, in exactly these sections (the interface reads the question and the parts):

```
# <the course's name>

Question: <the one question, one sentence>

<two or three sentences: who needs this answered and what it is used for. No hype.>

## Under it
1. <a question the course answers>
2. …

## Parts
- [ ] 0. The lens: <what it covers, one line> (chapters: …)
- [ ] 1. <name>: <the part of which question it answers> (chapters: …)
- …

## Pictures
<Left for the tutor: the one picture each idea is drawn in, added as each is first taught, and kept.>

## Notation and conventions
- <symbol or name>: <what it means in this course> <how it differs from the usual, if it does>

## Side topics and gaps
- <a chapter that does not serve the question, and where it is fitted in>
- <material that was not given>

## What changed against the course's order
- <one line each>
```

`- [ ]` is a part still to come. The tutor will mark `- [>]` where the learner is and `- [x]` what is done.

## Reply format

Exactly two blocks and nothing else:

````
```map
…the map…
```
```files
{ "<file name>": "<what this file holds, in one or two lines, with the chapters or pages that matter>", … }
```
````
