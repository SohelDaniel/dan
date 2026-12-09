# Fixed teaching method, or the learner's own: what is tested, and the bar, written before any test

2026-12-09. The question: the tutor's prompt fixes a teaching method (a lesson hangs on one plain question, said
first and said again at the start of each part; the simplest case first; parts; a guess at the end of part one;
plain words before symbols). Would lessons be better with that taken out, each learner saying in their own note
how they want to be taught? Nothing in the product is changed by this test. Results are added at the end.

## What the prompt fixes today (read, not tested)

`chat/prompt.md` is 48,971 characters. Five sections are teaching method, 20,646 characters of it: which shape an
answer takes by the kind of question (3,266), the map (7,744: the question first and again at each part, the
count of steps announced, part one shows the thing, a ladder from the simplest case, three to six parts of one
idea each, a guess that ends part one, every piece placed, one picture kept, the title is the question),
following along (1,856), talking like a person (1,888), taking nothing for granted (5,789). One worked example
(`lesson.dan`) shows the same method. The rest is the reply's format, the language, and what keeps the voice and
the picture telling one story. The prompt already says the learner's words beat its defaults, and it reads the
learner's note for how they want to be taught.

**In the kept lessons since these habits were written** (22 lessons, 78 parts; counted before any test): every
title is a question (22 of 22); 12 of 22 first parts announce how many steps are coming, 9 of them in the
prompt's own example words; 12 of 56 later parts open by restating the question, 8 of them in the prompt's own
example words; 38 of 78 parts end on a question.

## Arms

All on the released prompt's model and thinking. One run a question.

- **F0**: the prompt as released, no learner's note. Its answers exist from the lesson audit (fifteen first
  parts, six of them continued for a second part).
- **S0**: the prompt with the five method sections and the worked lesson taken out (the format, the language,
  the stage's rules and the app's mechanics kept; one paragraph says how to teach is the tutor's to decide and
  the learner's note's to say). No note: what a new learner would get. Ten questions; six continued.
- **FN**: the prompt as released, with a learner's note of four lines that each ask for the opposite of a
  default (do not restate the question at each part; do not say how many steps are coming; do not end a part
  on a question or a guess; start with the formal definition and its formula, no warm-up case). Six questions,
  two parts each.
- **SN**: the stripped prompt with the same note. The same six.
- **FU / SU**: a real learner's note (seven lines) with the prompt as released (exists: eight questions on what
  a quantity means) and with the stripped prompt.

## 1. Is the lesson better without the fixed method? (S0 against F0)

- **H1.** Without the method the tutor answers a topic whole in one message: no map of parts in at least half,
  at least 40% more spoken words in the first message, algebra read aloud at least twice as often, and a
  simulated student lost at more moments. The exam on the first message is equal or higher (it covers more).

| | "no worse" means |
|---|---|
| answers that play; check clean | at most one fewer each, of ten |
| the simulated student's exam, first message | not more than 6 points lower |
| moments it was lost, a lesson | at most 0.5 more |
| claims the stage does not show | at most 4 points more |
| sentences that read algebra aloud | at most 5 points more |
| spoken words, median | at most 25% more |

**Removal is supported** only if every line holds and one thing is better beyond noise (the exam 6 points
higher, or 0.5 fewer lost moments). Two lines missed: the method stays.

## 2. Can a learner already decide, with the prompt as it is? (FN, and SN beside it)

- **H2.** The note wins over the prompt's defaults: each of the four lines is followed in at least five of six
  lessons. Counted by rule: a later part's first sentence restates the question; a count of steps in the first
  two sentences; a part's last sentence is a question; a formula on the stage before the fourth sentence.
- **H3.** The stripped prompt follows the same note no better (within one lesson on each line).
- **H4.** What a learner asks for is not what teaches: with the "formal first, no warm-up" note the simulated
  student is lost at more moments than without it (F0), by at least 0.5 a lesson.

If H2 holds, the learner decides today and nothing needs removing for that. If a line is followed in fewer than
five of six, the prompt is too firm there and softening that habit is worth a trial.

## 3. A real learner's note (SU against FU)

- **H5.** With the stripped prompt the same note is followed about as well (an everyday word shown, the general
  statement written: within one lesson or 10 points), and the lessons are longer.

## 4. Formula phrases

- **H6.** The prompt's own example sentences come back word for word (counted above in real lessons). They are
  gone in S0, and gone in FN where the note asks. If so, the cheapest change is to the examples' wording, not to
  the method.

## What this cannot show

No learner is in any of this. The simulated student reads words and cannot see the picture; it is fair between
arms on the same questions to about six points at six lessons. One run a question.

# Results

2026-12-09, the same day. Opus with long thinking, one run a question: 48 answers (ten and three times six first
parts, eight with a real note, eighteen second parts), then the judges. One arm lost four answers to a failed
model call and those four were written again. The stripped prompt is 27,255 characters where the released one is
48,971; made by `research_notes/teaching-constraints/measure/strip.py`, which changes no file of the product.

## 1. Without the fixed method (S0 against F0): H1 was mostly wrong

| ten first parts | released (F0) | stripped (S0) | the bar | |
|---|---|---|---|---|
| play / check clean | 10 / 8 | 10 / 9 | at most one fewer | holds |
| the student's exam | 53% | 54% | not 6 lower | holds |
| lost, a lesson | 1.7 | 1.8 | at most 0.5 more | holds |
| claims the stage does not show | 5% of 126 | 7% of 112 | at most 4 more | holds |
| sentences that read algebra aloud | 7% | 13% | at most 5 more | **missed by one point** |
| spoken words, median | 216 | 200 | at most 25% more | holds |
| a map of parts written | 4 | 6 | | |
| the title is a question | 10 | 2 | | |
| the count of steps announced | 3 | 0 | | |
| ends on a question (with answers to tap) | 9 (4) | 9 (9) | | |

What I predicted and did not happen: a whole topic in one message (it wrote a map of parts more often, not
less), 40% more words (8% fewer), more lost moments (the same). What I predicted and did: algebra read aloud
about twice as often (7% to 13%; on the six, 2% to 7%). The exam on the first message is equal, as predicted.

Six two-part lessons: the exam 54% (F0) and 61% (S0), lost 2.2 and 2.3. The seven points are one lesson (the
Fourier one, 1 of 12 against 5 of 12); without it the two are 38 and 39 of 60. Second parts are shorter
without the method (152 words against 196).

**By the bar: removal is not supported, and the method is not shown to earn its length either.** One line
missed by a point, nothing better beyond noise on the first message. What the method buys that these measures
see: half as much algebra read aloud, and a title that is the question. What it costs: its own example
sentences coming back (below). On the exam and on lost moments the two prompts cannot be told apart.

**Why so little moved** (a reading, not a test): the model splits a topic into parts, starts with a case and
ends on a guess by itself, once the app's mechanics tell it parts and answers to tap exist. The stripped prompt
still holds those mechanics, a three-part map as an example (every map it wrote has three parts), four worked
examples and the toolbox. So this is "the method sections taken out", not "no pedagogy".

## 2. The learner already decides (FN): H2 holds on every line

A note of four lines, each against a default, with the prompt as released:

| the note's line | followed |
|---|---|
| do not restate the question at the start of each part | 6 of 6 second parts (with no note: restated in 3 of 6, 2 in the prompt's own words) |
| do not say how many steps are coming | 6 of 6 |
| do not end a part on a question or a guess | 6 of 6 first parts, 6 of 6 second parts (with no note: 6 and 3 end on one) |
| the formal definition and its formula first | 6 of 6 (a formula before the third sentence; with no note: 3 of 6) |

The plans say so in words ("formula first (learner's preference)"). **H3 holds**: the stripped prompt follows the
same note the same (6 of 6 on every line).

What differs is the lesson around the note:

| six lessons, the contrary note | released (FN) | stripped (SN) |
|---|---|---|
| check clean, first parts / both parts | 6 / 4 | 4 / 3 |
| sentences that read algebra aloud | 0% | 11%, from the first sentence |
| "you", "we", "I" per 100 words | 1.6 | 0.5 |
| exam, first parts | 53% | 51% |
| lost, first parts | 2.3 | 3.0 |
| exam, two parts | **65%** | 56% |
| lost, two parts | 1.8 | 2.3 |
| claims the stage does not show | 7% of 58 | 7% of 61 |

With the method in the prompt the tutor gives the learner what the note asks and keeps the rest: the formula
comes first and is then said in plain words. Without it, the same note makes a textbook.

**H4 is half right.** Formal-first loses the simulated student more often in the first part (2.3 against 1.7
with no note; 3.0 with the stripped prompt), as predicted. Over two parts it does not (1.8 against 2.2), and
the exam is the highest of any arm: 65% against 54%, spread over four of the six lessons. I predicted the
opposite. The honest reading: a lesson that does not stop to restate, place and ask covers more of what an
examiner asks in the same two parts. Whether a person learns more from it this exam cannot say (it reads words,
it does not get tired or lost the way a person does), and what is published says a learner's own choice of
method does not predict what they learn. But nothing here says the note hurt.

## 3. A real learner's note (SU against FU): H5 holds, without the extra length

Eight questions, the blind judge: an everyday word shown within two sentences 52% of 27 (released) and 54% of
35 (stripped); the general statement on the stage in 7 of 8 and 7 of 8; a rest after a defining sentence 31%
and 26%. Words 186 and 182 (I predicted longer). Titles that are a question: 8 and 0.

## 4. Formula phrases: H6 holds

In 22 kept lessons, 8 of the 12 restatements and 9 of the 12 step counts are the prompt's example sentences
word for word. In this test: "Still the same question …" opens 2 of 6 second parts with the released prompt and
none in any other arm; "Everything from here …" is in 2 of 10 first parts and none elsewhere. The habit comes
out as its example.

## Against what is published (`research_notes/teaching-constraints/sources.md`)

- *Learner control of method*: four meta-analyses, about zero gain in learning, some in engagement. Agrees with
  section 1 (no arm teaches measurably better) and does not agree with reading section 2's 65% as "the learner
  knows best": one run, six lessons, a reader that is not a person.
- *What feels like good teaching*: can run opposite to what teaches (one well-controlled course), most for
  novices. Not tested here; a reason to keep defaults for a learner who has written nothing.
- *Choice*: raises motivation, most when it leaves the method alone; not shown to raise learning.
- *The question first*: supported (prequestions, advance organizers, small to medium). *Saying it again at each
  part*: no study either way. *Announcing the count of steps*: none found.
- *Segmenting, concrete then symbols, a prediction first*: each supported on average, each with a limit by
  what the learner already knows. The model does the first and the third unprompted here.
- *Prompts for recent models*: the vendor's own guidance is that firm rules written for older models are
  often too prescriptive now, that a rule with its reason generalises better than a bare rule, and that
  examples are copied. Agrees with section 4.

## What follows (nothing is changed)

1. **The learner decides today.** A line in the note wins over the default, every time it was tried. Nothing
   needs removing for that.
2. **Do not take the method out whole.** It is not better by the bar, and a learner who writes a preference
   gets a worse lesson without it.
3. **Worth a trial, on a yes, against a bar written first**: the two habits with no evidence behind them and a
   phrase that comes back word for word (restating the question at each later part; announcing the count of
   steps) taken out or left to the tutor's judgement, and the example sentences taken out of the habits that
   stay. The test above already shows lessons without them score no lower.

## Limits

One run a question; six to ten lessons an arm; the exam reads words and cannot see the picture or the pace, and
is fair to about six points at six lessons; the engine that drew the frames is the one before the two fixes of
1.4.1 in every arm; no learner is in any of this.
