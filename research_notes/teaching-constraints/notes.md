# What the tutor's prompt fixes about teaching, and whether the learner should decide instead

2026-12-09. The question asked: which teaching methods does the prompt hold the tutor to (the lesson's question
said at the start, and so on), and would lessons be better with those taken out and each learner saying how they
want to be taught? Nothing in the product was changed. The bar was written first
(`reports/Teaching constraints preregistration.md`); what is published is in `sources.md` beside this file.

## 1. What the prompt fixes (read)

`chat/prompt.md`, 48,971 characters. By what each part is for:

| part | characters | what it is |
|---|---|---|
| reply format, numbers, computing, how scenes play, memory, library, pitfalls | 9,900 | how to answer at all: blocks, cues, the maps |
| "Show what you say" | 17,000 | the stage: every claim shown, point as you talk, the picture for each kind of idea, a derivation's beat |
| **the teaching method** (five sections) | **20,650** | how a lesson is shaped |
| the worked examples' frame | 1,400 | |

The teaching method, habit by habit (line numbers in `chat/prompt.md`):

| habit | line | how firm the wording is |
|---|---|---|
| an answer's shape by the kind of question, with lengths | 77-92 | a table of defaults; "their words beat these defaults" (94) |
| concrete before symbols for a newcomer | 96 | a default by level |
| find the one true question | 116 | firm |
| **say the frame in the first breath**: the question, the picture, how many steps; **open each later step by saying the question again** | 117 | firm, with example sentences |
| a lesson about a thing shows the thing in part one | 118 | firm |
| a ladder from the simplest whole case; step one has no symbols | 119 | firm |
| a topic is three to six parts; teach only the first; part one ends on a guess | 120 | firm |
| a closing question comes with answers to tap | 122 | mechanics |
| end each part by placing it: what it did, what is missing | 123 | firm |
| one picture, kept through the lesson | 124 | firm |
| the title is the question | 126 | firm |
| say why first; one idea and stay on it; the picture leads | 148-150 | firm |
| one `stress` moment a part | 151 | mechanics and method |
| words first; a symbol is a nickname; everyday words | 157-160 | firm |
| know what the answer stands on (owns, rusty, new); a reminder where it is used; glosses | 167-171 | firm |
| a card for a tool; the working small; ask only when a sentence can't cover it; close on what may be missing | 172-175 | firm |
| a digest sentence and a wait after a subgoal step | 230-231 | firm |

One worked example (`chat/examples/lesson.dan`) shows the same method, with the frame, the count of steps and
the lowest rung in its first sentences.

**The prompt already puts the learner above these**: "their words beat these defaults" (94), and the learner's
note is read with every question as "how they want to be taught" (290).

## 2. What the tutor does with them (counted in kept lessons)

22 lessons, 78 parts, all since the habits were written:

| habit | how often |
|---|---|
| the title is a question | 22 of 22 |
| the first part announces how many steps | 12 of 22 (9 in the prompt's own example words, "Everything from here …") |
| a later part opens by restating the question | 12 of 56 (8 in the prompt's own example words, "Still the same question …") |
| a part ends on a question | 38 of 78 (21 with answers to tap) |

So the restatement the question was about happens in one later part in five, and two times in three it is the
prompt's example sentence word for word.

## 3. The test, in one table

Opus with long thinking, one run a question; the arms and the bar are in the report. "Released" is the prompt
as it is; "stripped" is the prompt with the five method sections and the worked lesson out (`measure/strip.py`).

| | released, no note | stripped, no note | released, contrary note | stripped, contrary note |
|---|---|---|---|---|
| exam, first parts (six lessons) | 53% | 51% | 53% | 51% |
| lost moments, first parts | 1.7 | 1.8 | 2.3 | 3.0 |
| exam, two parts | 54% | 61% | 65% | 56% |
| lost moments, two parts | 2.2 | 2.3 | 1.8 | 2.3 |
| algebra read aloud | 2% | 7% | 0% | 11% |
| "you", "we", "I" per 100 words | 1.3 | 1.5 | 1.6 | 0.5 |
| part two restates the question | 3 of 6 | 0 | 0 | 0 |
| a part ends on a question (first / second) | 6 / 3 | 6 / 3 | 0 / 0 | 0 / 0 |
| the title is a question | 6 | 0 | 6 | 1 |
| check clean (first / both parts) | 4 / 5 | 5 / 5 | 6 / 4 | 4 / 3 |

On ten first parts with no note: exam 53% and 54%, lost 1.7 and 1.8, words 216 and 200, claims the stage does
not show 5% and 7%, algebra read aloud 7% and 13%.

## 4. What it says

1. **Taking the method out changes less than its 20,650 characters suggest.** The model still teaches in
   parts, starts from a case and ends on a guess. It loses the plain talk (algebra read aloud doubles), the
   title as the question, and the example sentences that come back word for word. Exam and lost moments: no
   difference that six to ten lessons can show.
2. **A learner's note already wins over every default tried**, 6 of 6 on each of four lines, with the prompt as
   it is. The plan names the learner's preference as its reason.
3. **The method is what makes a learner's preference come out well.** The same "formula first" note gives a
   formula said in plain words with the method in the prompt (no algebra read aloud, the highest exam of any
   arm) and a textbook without it (algebra from the first sentence, more lost moments, more failed checks).
4. **The two habits the question was about are the weakest ones**: restating the question at each part and
   announcing the count of steps have no study behind them, come out as the prompt's own example sentence two
   times in three, and the lessons without them score no lower.

## 5. What is published, against this (`sources.md`)

Agrees: no gain in learning from handing the method to the learner (four meta-analyses); choice helps
motivation, not learning, and most when it leaves the method alone; firm rules with example sentences are
copied by recent models (the vendors' own guidance). Supports keeping as defaults: the question first,
short parts, a case before symbols, a guess before the answer, each with a limit by what the learner already
knows. Has nothing on: saying the question again at each part, the count of steps, one picture kept.
Does not agree with reading too much into the contrary note's 65%: what a learner chooses and what teaches
them can run opposite, and the exam here is a reader of words, not a person.

## 6. What would be worth a trial (nothing is changed)

- The restatement at each later part and the count of steps: out, or left to judgement with the reason given
  ("after a break, a clause that ties this part to the question, in new words; not when the part plainly goes
  on from the last").
- The example sentences out of the habits that stay, so the habit is followed and not its wording.
- Not proposed: a picker of teaching styles; taking the method out whole.

Each of these is a prompt change: a bar first, the same six two-part questions, and the kept lessons' counts
(section 2) as the before.

## 7. Limits

One run a question. The exam is fair to about six points at six lessons, reads words only, and rewards what a
lesson covers in the parts it is shown. The stripped prompt still has the app's mechanics, a map as an
example, four worked examples and the toolbox. No learner is in any of this.
