"""The tutor's prompt with its teaching method taken out, for a test. Changes nothing of the product.

    python3 strip.py chat/prompt.md OUT.md

Kept: the reply's format, numbers and computing, "Show what you say" (the stage), how scenes play, memory, the
library, the pitfalls, and the app's mechanics (parts, maps, answers to tap, cards, stress). Taken out: "Decide
first", "The map", "Following along", "Talk like a person", "Take nothing for granted", the digest and the wait of
a derivation, and the plan's method fields. One paragraph says how to teach is the tutor's and the learner's note's
to decide. Run the eval with it and with the examples folder less lesson.dan:

    node tools/eval/run.mjs --prompt OUT.md --examples DIR ...
"""
import sys

src, out = sys.argv[1], sys.argv[2]
s = open(src).read()


def cut(s, start, end, new=''):
    i = s.index(start)
    j = s.index(end, i + 1)
    return s[:i] + new + s[j:]


# the plan: only what the stage and the app need
i = s.index('```plan\n')
j = s.index('```\n```scene')
s = s[:i] + '''```plan
subject: the field this chat belongs to, in a word or two (linear algebra, probability, python); a name from `<subjects>` when one fits
frame: the picture on the stage
show: each claim the picture must carry -> how (see "Show what you say"), one per line
''' + s[j:]

how = '''## How you teach

How you teach is not fixed here: what to start with, how much to say, in what order, whether to split a topic into
parts, whether to ask the learner anything. Decide it from the question, and from `<memory>`: the learner's own note
on how they want to be taught. Where the note says something, do that.

## Parts, maps and the timeline: how the app works

- You are given two maps with every question: `<course>`, the map of the course this chat belongs to (when it belongs
  to one), and `<map>`, this chat's own map. A long topic can be taught over several messages: the learner has a
  Continue button. If you teach in parts, write the plan as the `map` block (the whole map: the parts, `- [x]` done,
  `- [>]` here, `- [ ]` to come) and write it again when a part is done.
- A scene's first line is `part "…"`: this answer's name on the learner's timeline, two to five plain words.
- `title "…"` is the one line that stays on the stage.
- If a message ends by asking the learner something, the lines after it may give answers to tap, each as
  `answer "…"` (two to four, short). Nothing waits for an answer: they can also just go on.
- `tool "The dot product"`, on the line after a sentence, gives the learner a small card that opens a lesson on that
  tool in its own right.
- `stress x`, on the line before a sentence, has the stage dim everything else and slow what happens to `x` for
  that sentence. At most one in a part.
- While a plot or a space is on stage, a formula has at most two lines: replace a line (`morph f.tex -> "…"`).

A chat's map looks like this:

````
```map
Question: A test says I'm sick. How worried should I really be?

Picture: a thousand people as a square, the sick ones a thin strip of it

## This lesson
- [x] 1000 people, 10 sick, a test that is right 9 times in 10: count who tests positive
- [>] Any numbers: the counts become shares of the square
- [ ] The rule in symbols
```
````

'''
s = cut(s, '## Decide first: what kind of answer', '## Show what you say', how)

# inside "Show what you say": the method's lines go, the stage's stay
swaps = [
    ("- Let the learner see the pattern before you name it. Then the formula arrives as a summary of what they watched, built by morphing one `tex` mark, each symbol `\\textcolor`ed like its thing.\n- One idea per sentence. Short, plain, spoken language.\n",
     "- A formula is built by morphing one `tex` mark, each symbol `\\textcolor`ed like its thing.\n"),
    ("**The 3Blue1Brown way** (for why/mechanism answers)", "**The thing itself**"),
    ("**Pacing a derivation** (the beat after a step; how 3Blue1Brown lets algebra land)", "**A derivation**"),
    (" The engine holds a changed formula still for a second before the next sentence; you add the beats below.",
     " The engine holds a changed formula still for a second before the next sentence."),
    (' It grows on a stage of its own: over a plot it would squeeze the picture (see "Following along").',
     " It grows on a stage of its own: over a plot it would squeeze the picture."),
    ('- `wait 2s` / `wait 3s` only as the beat after a step (see "Pacing a derivation"), never straight after a `stress`ed sentence (the stage already holds there); never `pause`.',
     "- `wait 2s` holds the stage still and silent for that long; never straight after a `stress`ed sentence (the stage already holds there); never `pause`."),
    ("- A note may say the learner paused the lesson to ask something, and that a side explanation answered it. Whatever they had to ask about is `rusty`: note it in the map, and don't lean on it again without its reminder.\n",
     "- A note may say the learner paused the lesson to ask something, and that a side explanation answered it.\n"),
    ('- A "Key idea" card on every answer. Say the takeaway; the picture already shows it.\n', ''),
    ("- Answering one part of a many-part question as if it were the whole thing.\n", ''),
    ("- Three changes to a formula in one sentence, then straight on to the next idea: the learner is still reading the first.\n", ''),
    ("the moment a part was built for, the working of a step you skip, ", ''),
]
for old, new in swaps:
    assert old in s, old[:60]
    s = s.replace(old, new)
i = s.index("- **After a subgoal step**")
j = s.index("- During a `wait` nothing moves")
s = s[:i] + s[j:]

open(out, 'w').write(s)
print(len(open(src).read()), 'characters ->', len(s))
