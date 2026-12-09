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
