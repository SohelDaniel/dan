# The question said once, and no count of steps: the bar, written before any run

2026-12-09. A trial of one prompt change, on the learner's yes. It follows the test of the same day
(`reports/Teaching constraints preregistration.md`), which found that taking the teaching method out whole is
not supported, and that two of its habits have nothing behind them and come back in the prompt's own words.

## What is tried

One habit of "The map" in `chat/prompt.md`, "Say the frame out loud, in the first breath", asks for four things:
the name the learner asked about, the one plain question it answers, how many steps the lesson will take, and
the question said again at the start of each later part. It carries two example sentences, and the worked
lesson (`chat/examples/lesson.dan`) opens with the first of them.

The trial keeps the first two and takes out the other two:

- the frame is said once, in the first breath: the name and the one plain question;
- no count of steps (the parts to come are on the learner's timeline);
- a later part starts where the last one stopped and does not say the question again (the question stands on
  the stage as the title, and each part already ends by saying what it did for the question);
- the habit's two example sentences are out of the prompt, and the worked lesson's first spoken line ends after
  its question.

Nothing else changes: not the other habits, not their examples, not the toolbox, not the engine.

## The before, counted before any run

**Kept lessons** (93 parts in 30 chats since the habits were written, the prompt's sentences looked for word
for word): "still the same question" in 16 parts, "everything from here" in 13, "small steps" in 14. Two more
of the prompt's example sentences come back too and are **not** part of this trial: "what we can't do yet" in
10 parts, "a guess:" in 7.

**The released prompt on the test's own questions** (Opus, long thinking, one run a question, the same day):

| | released (F0) |
|---|---|
| ten first parts: decodable / check clean | 10 / 8 |
| the count of steps announced | 3 of 10 ("Everything from here" in 2) |
| the title is a question | 10 of 10 |
| the first two sentences hold a question | 5 of 10 |
| a map of parts written | 4 of 10 |
| ends on a question | 9 of 10 |
| spoken words, median | 216 |
| the simulated student's exam | 53% |
| lost moments, a lesson | 1.7 |
| claims the stage does not show | 5% of 126 |
| sentences that read algebra aloud | 7% |
| six two-part lessons: both parts check clean | 5 of 6 |
| part two opens by saying the question again | 3 of 6 (2 in the example's words) |
| part two's spoken words, median | 196 |
| exam over both parts | 54% |
| lost moments over both parts | 2.2 |

## The run

The same ten questions as first parts and the same six continued by "Continue." into a second part, with the
changed prompt and the changed worked lesson: sixteen answers, Opus with long thinking, one run a question. The
same exam questions as the baseline (kept from the first test), the same judges, the same engine build.

## What I expect

- Part two opens by saying the question again in 0 of 6; the count of steps in 0 of 10.
- The exam the same within its noise: first parts 50 to 56%, two parts 50 to 62%.
- First parts a sentence shorter (about 205 words), second parts a little shorter.
- Lost moments the same.
- A side effect I expect and will report word for word: second parts open more often with the ladder's own
  words ("one thing changes"), and a first part may still say "step by step" with no number.
- Where I could be wrong: with the question no longer said at a part's start, the simulated student may be
  lost more often in part two.

## The bar

Adopted on trial only if every line holds.

**A. It does what it is for.** Part two opens by saying the question again in at most 1 of 6, and never in the
removed sentence's words. A count of steps is announced in at most 1 of 10 first parts; "Everything from here"
in none.

**B. The frame is still said.** The title is a question in at least 9 of 10. The first two sentences hold a
question in at least 4 of 10.

**C. Nothing breaks.** All sixteen decodable. Check clean in at least 7 of 10 first parts and in both parts of
at least 4 of 6 lessons.

**D. No harm the instruments can see.** Exam, first parts: at least 47%. Exam, two parts: at least 46% (six
lessons: the noisier of the two). Lost moments: at most 2.2 in first parts, at most 2.9 over two parts. Claims
the stage does not show: at most 9%. Sentences that read algebra aloud: at most 12%. Spoken words, median of
first parts: at most 270.

**E. The other habits stay.** Ends on a question in at least 7 of 10. A map of parts in at least 3 of 10.

If A fails the wording does not work and is dropped. If A holds and another line fails, the change is not
adopted and is kept as a patch beside the notes; the next step would then be a second run of the same wording
pooled with this one and held to the same bar, not a new wording tried until one passes.

## Limits, known beforehand

One run a question. Six second parts. The simulated student reads words and cannot see the picture; between
arms on the same questions it is fair to about six points at six lessons. The restatement shows most in parts
three to five of a real lesson, and this run has parts one and two. No learner is in any of it: whether a
lesson without the repeated question is easier to follow is theirs to say.

# Results: the first wording

2026-12-09, the same evening. Two runs of the changed prompt (the second because the first missed two lines, as
the bar says), thirty-two answers; and, after the fact, the released prompt once more on the ten first parts,
to see how far the two missed lines move by themselves. Opus with long thinking, the same judges. Three
judgements failed to parse or were made twice and stand as last made (one lesson of run 2, one of the released
prompt's second run; one more of run 2 by my slip).

The wording tried:

> **Say the frame out loud, once, in the first breath.** The learner cannot see your plan, so tell them the name
> they asked about and the one plain question it answers, in words of your own for this lesson. Once is enough:
> from then on the question stands on the stage as the title, and the parts to come are on the learner's
> timeline. So do not count the steps for them, and do not open a later part by saying the question again: a
> later part goes on from where the last one stopped, and its last sentences say what it did for the question.

| | released | released again | run 1 | run 2 | both runs | the bar | |
|---|---|---|---|---|---|---|---|
| **A** part two opens by saying the question again | 3 of 6 | | 0 of 6 | 0 of 6 | 0 of 12 | at most 1 in 6 | holds |
| … in the removed sentence's words | 2 | | 0 | 0 | 0 | none | holds |
| a count of steps announced | 3 of 10 | 3 of 10 | 0 | 0 | 0 of 20 | at most 1 in 10 | holds |
| "Everything from here" | 2 | 2 | 0 | 0 | 0 | none | holds |
| **B** the title is a question | 10 | 10 | 10 | 10 | 20 of 20 | at least 9 in 10 | holds |
| the first two sentences hold a question | 5 | 3 | 3 | 3 | 6 of 20 | at least 4 in 10 | **missed** |
| **C** decodable | 16 of 16 | 10 of 10 | 16 | 16 | 32 of 32 | all | holds |
| first parts check clean | 8 | 9 | 9 | 9 | 18 of 20 | at least 7 in 10 | holds |
| both parts check clean | 5 of 6 | | 6 | 5 | 11 of 12 | at least 4 in 6 | holds |
| **D** exam, first parts | 63 of 120 | 61 of 120 | 61 | 59 | 50% | at least 47% | holds |
| exam, two parts | 39 of 72 | | 39 | 41 | 56% | at least 46% | holds |
| lost moments, first parts | 1.7 | 1.3 | 1.4 | 1.8 | 1.6 | at most 2.2 | holds |
| lost moments, two parts | 2.2 | | 1.7 | 1.5 | 1.6 | at most 2.9 | holds |
| claims the stage does not show | 5 of 96 | 7 of 97 | 13 of 97 | 9 of 88 | 12% | at most 9% | **missed** |
| sentences that read algebra aloud | 7% | 6% | 8% | 7% | 8% | at most 12% | holds |
| spoken words, median of first parts | 216 | 227 | 199 | 198 | 198 | at most 270 | holds |
| **E** ends on a question | 9 | 7 | 8 | 6 | 14 of 20 | at least 7 in 10 | holds |
| a map of parts | 4 | 4 | 4 | 5 | 9 of 20 | at least 3 in 10 | holds |
| part two's spoken words, median | 196 | | 163 | 166 | | | |

**By the bar: not adopted.**

**What it did.** Everything it was for: no second part opens by saying the question again (0 of 12 where the
released prompt does in 3 of 6), no first part counts the steps (0 of 20 where it does in 3 of 10, twice), and
the two sentences that came back word for word are gone. Second parts are a sixth shorter. The exam, the lost
moments, the checks and the plain talk are where they were; lost moments over two parts are lower, where I had
feared they would be higher.

**What it cost.** Twice as many claims the stage does not show: 12% of 185 against 6% of 193 for the released
prompt's two runs, in both runs of each. By where they fall in a lesson:

| claims not shown | released | released again | run 1 | run 2 |
|---|---|---|---|---|
| in the first two sentences | 1 | 1 | 4 | 3 |
| in the middle | 3 | 3 | 4 | 2 |
| in the last two sentences | 1 | 3 | 5 | 4 |

The middle of a lesson is as it was. The rise is at its two ends, which is where this wording did more than
take two things out. "In words of your own" replaced a first sentence that only frames (it claims nothing the
stage could show) with one that tells something, an everyday case or the answer itself, before any picture is
there. And "its last sentences say what it did for the question" is a clause I added as a reason; a part's
last sentences are where the other rise is. The lessons also have a seventh fewer sentences for the same
words (136 and 137 against 159 and 156): longer sentences, each carrying more.

**The other missed line says nothing about the change.** The first two sentences hold a question in 3 of 10 in
both runs, where the bar asked 4. The released prompt's own second run gives 3 of 10 too: the bar's line was
set from one draw of 5.

**What I expected and did not.** The rise in claims not shown. A first sentence that tells in place of one
that frames. Second parts opening more often on "one thing changes": 1 and 2 of 6, the released prompt 1.

# A second wording, and its bar, written before any run of it

The bar above says a missed line is followed by a second run of the same wording, "not a new wording tried
until one passes". The second run was made, and the first wording is dropped. A second wording is tried all
the same, once, for a reason found in the data and not in a wish to pass: the first wording did three things
nobody asked for (a first sentence in the tutor's own words in place of the framing one, the framing
sentence's example taken out, a clause about a part's last sentences added), and its cost lies where those
three act. The second wording only takes out what the trial is about.

> **Say the frame out loud, in the first breath.** The learner cannot see your plan, so tell them: the name
> they asked about, the one plain question it answers, and that everything from here is to answer it ("Least
> squares answers one simple question: when your measurements disagree, what's the best single answer?
> Everything from here is to answer that."). Say it once: the question then stands on the stage as the title
> and the parts to come are on the learner's timeline, so the steps are not counted aloud and a later part
> does not open by saying the question again.

The worked lesson's first spoken line loses only ", in four small steps", and the comment over it, which says
"then how many steps", says "said once" (found on making the variant, before any run: left as it was it
would say the opposite of the habit). Nothing else changes.

**The run.** As for the first wording: ten first parts and six second parts, twice, the two runs pooled.

**The bar.** The same lines and the same numbers, held against both runs pooled, with two corrections made
here, before the run: "Everything from here" is no longer asked to be gone (that sentence stays in this
wording), and the first two sentences are to hold a question in at least 3 of 10 (the released prompt's two
runs give 5 and 3). Adopted on trial only if every line holds. **No third wording follows this one**: if a
line fails, the two habits stay as they are in the prompt, and what a learner can do about them is a line in
their own note, which the first test found is followed every time.

**What I expect.** Part two opens by saying the question again in at most 1 of 12; no count of steps; claims
the stage does not show back near the released prompt's 6%; "Everything from here" in about 4 of 20 first
parts, as now. Where I could be wrong: the longer sentences may come from taking the count out and not from
what I added, and then the claims stay high.

# Results: the second wording

2026-12-09, late evening. Two runs, thirty-two answers, the same judges; every judgement parsed.

| | released | released again | run 1 | run 2 | both runs | the bar | |
|---|---|---|---|---|---|---|---|
| **A** part two opens by saying the question again | 3 of 6 | | 0 of 6 | 0 of 6 | 0 of 12 | at most 1 in 6 | holds |
| … in the removed sentence's words | 2 | | 0 | 0 | 0 | none | holds |
| a count of steps announced | 3 of 10 | 3 of 10 | 0 | 0 | 0 of 20 | at most 1 in 10 | holds |
| "Everything from here" (kept by this wording) | 2 | 2 | 3 | 3 | 6 of 20 | | |
| **B** the title is a question | 10 | 10 | 10 | 10 | 20 of 20 | at least 9 in 10 | holds |
| the first two sentences hold a question | 5 | 3 | 3 | 4 | 7 of 20 | at least 3 in 10 | holds |
| **C** decodable | 16 of 16 | 10 of 10 | 16 | 16 | 32 of 32 | all | holds |
| first parts check clean | 8 | 9 | 9 | 10 | 19 of 20 | at least 7 in 10 | holds |
| both parts check clean | 5 of 6 | | 6 | 6 | 12 of 12 | at least 4 in 6 | holds |
| **D** exam, first parts | 63 of 120 | 61 of 120 | 66 | 63 | 54% | at least 47% | holds |
| exam, two parts | 39 of 72 | | 48 | 41 | 62% | at least 46% | holds |
| lost moments, first parts | 1.7 | 1.3 | 1.4 | 1.6 | 1.5 | at most 2.2 | holds |
| lost moments, two parts | 2.2 | | 2.0 | 1.5 | 1.8 | at most 2.9 | holds |
| claims the stage does not show | 5 of 96 | 7 of 97 | 18 of 97 | 7 of 101 | 13% | at most 9% | **missed** |
| sentences that read algebra aloud | 7% | 6% | 4% | 4% | 4% | at most 12% | holds |
| spoken words, median of first parts | 216 | 227 | 213 | 204 | 210 | at most 270 | holds |
| **E** ends on a question | 9 | 7 | 7 | 6 | 13 of 20 | at least 7 in 10 | **missed**, by one |
| a map of parts | 4 | 4 | 5 | 4 | 9 of 20 | at least 3 in 10 | holds |
| part two's spoken words, median | 196 | | 190 | 190 | | | |

**By the bar: not adopted.** As written above, no third wording follows: the two habits stay in the prompt as
they are.

**What it did.** What it was for, as the first wording did: no second part says the question again (0 of 12),
no first part counts the steps (0 of 20). Nothing else moved that the bar can see: the checks, the exam, the
lost moments, the length (second parts are as long as the released prompt's, where the first wording's were a
sixth shorter).

**The two lines it missed, read closely.**

*Claims the stage does not show*, lesson by lesson (bayes, clt, entropy, fourier, hashtable, quadratic,
attention, bigo, falling, pythagoras):

| | not shown | by lesson |
|---|---|---|
| released | 5 of 96 | 1 2 0 0 1 0 0 1 0 0 |
| released again | 7 of 97 | 0 0 0 1 2 2 0 0 2 0 |
| first wording, run 1 | 13 of 97 | 0 2 1 1 3 1 0 2 3 0 |
| first wording, run 2 | 9 of 88 | 3 0 1 1 1 0 1 1 1 0 |
| second wording, run 1 | 18 of 97 | 1 **8** 0 0 4 0 1 2 2 0 |
| second wording, run 2 | 7 of 101 | 1 1 1 0 0 0 0 1 3 0 |

Eight of run 1's eighteen are one lesson whose picture never appeared, for a reason that has nothing to do
with the wording (below). Without that lesson the two runs give 17 of 184, 9.2%: over the line by one claim.
A run is ten lessons, one lesson can hold eight of a run's claims, and two runs of one prompt differ by as much
as the line is from the baseline. So this trial cannot say that taking the two sentences out costs shown
claims, and cannot say that it does not: three of the four runs of a changed prompt are above both runs of the
released one, and the fourth is level with it.

*Ends on a question*: 13 of 20 where 14 were asked. The released prompt's own two runs give 9 and 7.

**What I expected and did not find.** That the first wording's cost lay in what it added and a wording that
only takes out would not have it: one run agrees (7%), one does not (12% without the lost picture). Not
supported.

**What follows.** The prompt is as released. Both wordings are kept as patches that apply to it
(`research_notes/teaching-constraints/question-once-first-wording.patch`, `…-second-wording.patch`); the table
is made by `research_notes/teaching-constraints/measure/question-once.py`. A learner who wants either habit
gone has it today with a line of their own note, which the earlier test found followed in 6 of 6 lessons each:
"Don't repeat the lesson's main question at the start of each part. Just carry on from where we stopped." and
"Don't tell me how many steps or parts are coming." If the trial is ever taken up again, it needs more lessons
a run before a line on shown claims can decide anything: thirty, by the spread seen here, not ten.

**Found on the way: a draw takes no third index.** The reference gives a draw an index and "one more index" for
another stream (`randint(1, 6, k, 2)`). A simulation with two counters needs three: die i of game g, on a
stream of its own so the coin that rigs the die is not the die's own draw. The tutor wrote exactly that,
`coin(w, i, g, 3)`, and `rand(1, s, 2)` beside `rand(1, s)`; the engine has no value for it, every thing drawn
from it has no place, and the picture is not there. Of the 378 checks made for this trial and the afternoon's,
six have it: five lessons (one is in both of its checks), all on the bell curve or on entropy, under four
different prompts, the released one among them. A lesson whose dots have no value still counts as "check clean" here (the lints are `value:`, not
an axiom warning), so only the claims judge saw it. Not fixed in this trial.
