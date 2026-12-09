# The wait before the first word, and where a learned model would help

2026-12-09. Outside sources: `sources.md` beside this file (an agent's reading notes). The trial's bar:
`reports/Thinking effort preregistration.md`.

## Where the wait is

From the usage log: the first text of an answer arrives a median 39 s after the question, and the whole call
takes 56 s. Measured here with the tutor's own prompt (about 46,000 tokens) and quick thinking: Claude starts to
answer 1.7 s after the request when the prompt has never been sent, and 1.5 s after when it was sent a moment
before. So the prompt's size and its cache are worth a fifth of a second, and the wait is thinking.

**Dropped on that measurement**: sending the prompt ahead when the learner starts to type, so that the first
question finds it cached. It would save 0.2 s.

## What others do (sources.md)

- Anthropic's own advice is to sweep the thinking level on one's own questions and step down only where quality
  holds. A cached system prompt survives a change of thinking level; the cached conversation after it may not.
- A fast model that speaks while a slow one plans (a "talker" and a "reasoner") is claimed to cut the felt wait;
  the paper gives no measurement, and an opening that the plan then contradicts is worse than a wait.
- Writing an outline first and filling it in parallel speeds up writing, not thinking, and a lesson's parts lean
  on each other's picture.
- Answering from a store of similar past questions gives wrong hits at any useful threshold, and a lesson is
  written for one learner.
- People take a delay for thought up to about ten seconds; past that they want to see progress.

## The trial: medium thinking for an answer somebody waits for

Fifteen questions from every subject, each answered at long and at medium thinking with the same prompt, one run
each; the bar was written before any answer.

| | long | medium | the bar | |
|---|---|---|---|---|
| answers that play | 15 | 15 | at most one fewer | held |
| check clean | 13 | 14 | at most two fewer | held |
| layout, median worst moment | 97 | 99.6 | at most 3 lower | held |
| answers under 80 | 3 | 3 | at most two more | held |
| the whole call, median | 58.3 s | 43.2 s | at least 30% shorter | **26%: not met** |
| the simulated student's exam | 58 | 57 | within 6 points | held |
| moments it was lost, a lesson | 1.6 | 1.8 | at most 0.5 more | held |

Also seen: the medium answers are a little shorter (204 words against 224 spoken, the median) and colour fewer
formula parts after their things (30 against 46 over the same number of formula lines).

**The outcome, by the bar: the tutor keeps long thinking.** Quality held on everything measured, and the saving
was fifteen seconds on a median of fifty-eight: four points short of what was asked beforehand. On an earlier,
harder set (pictures no schema fits, eight questions, the two arms made on different days) the whole call fell
from 86 s to 47 s, so the saving is larger where the thinking is longer. Whoever wants the faster tutor on their
own computer has it without a release: `"developer": { "effort": "medium" }` in the settings file.

**The design it was for, not built**: think at medium when somebody is waiting, and long for a part that is made
ahead while the part before is being spoken, which nobody waits for.

## Where a learned model would earn its place (sources.md, section B)

- **Now**: a model as a stand-in reader of lessons (built: `research_notes/simulated-student/notes.md`); a
  judge for prompt changes that compares pairs in both orders; the speech-to-text and the voice already in use.
- **With data that does not exist yet**: a ranking of frames by taste trained on the learner's own verdicts; a
  small model taught the language; an index over a learner's own lessons.
- **Not worth having**: tracing what a learner knows (it needs many learners' answers, and Dan collects none by
  design); predicting where the eye goes (trained on web pages and charts; whether the pointer is on the thing
  as its word is said can be checked exactly); aligning words to sound (the voice already returns word times);
  generating practice questions (Dan explains, it does not drill).

A model that watches each part as a newcomer and tells the tutor where it was lost, so that the next part
repairs it, was thought through and not built: the reader cannot see the picture or the order, its list has
false alarms, and a tutor told of a fault tends to open its next part with a correction.
