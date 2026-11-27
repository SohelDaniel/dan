# One question, one picture: the user's study method against the research and the tutor (2026-11-27)

Nothing was built. The user has been teaching themself two courses with ordinary Claude chats and a method of
their own, and asked what it means for the tutor. This is the research, an audit of the tutor against the method,
and what to try. Claims are marked: **checked** (the source's abstract or text was read today), **secondary** (a
summary of the source was read), **memory** (not looked up).

## 1. The method, in the user's terms

1. **One true question on top.** A course, or a topic, is the answer to one question ("how likely is this, given
   what I know?"; "how does a computer solve Ax = b when the system is huge?"). The learner holds that question
   the whole way, as the reader of a mystery holds "who did it". The question must be accurate, not a slogan.
2. **The answer is not the question.** "Bayes' theorem" is an answer. A learner handed it as the topic keeps
   asking what all this is for.
3. **A puzzle, not a pile.** Bite-sized pieces alone leave the learner with more and more parts and no idea how
   they connect. As with a jigsaw: the picture on the box first, all the pieces on the table, groups, and each
   finished part put where it belongs in the whole.
4. **One constant picture.** A lesson that starts with probability as area must keep area. A silent switch to
   another model (water in cups) breaks what was built.
5. **The chat forgets.** A week into a long chat, "explain Bayes' theorem" gets a generic answer: the framing
   question is gone.
6. **Segments.** A fifteen-minute topic should come in parts with a "continue", perhaps shorter than five
   minutes each, so there is time to write notes and go back.

And two questions: when a sub-topic is asked, step back to the course's question or give the topic's own? And why
is a good video so often better than a chat answer from a model that could have said the same thing?

## 2. What the research says

| idea | evidence | what it adds or corrects |
|---|---|---|
| A question first, held throughout | Curiosity about a question improves memory for its answer and for unrelated things met while waiting for it (Gruber, Gelman & Ranganath 2014, **checked**). Trying to answer before being taught helps even when the attempt fails (Richland, Kornell & Kao 2009, **checked**), and problem solving before instruction beats the reverse order, g = 0.36 over 53 studies (Sinha & Kapur 2021, **checked**). Cialdini (2005) found the most engaging science writing built as a mystery (**secondary**). Willingham advises building a lesson as a story around its conflict (**secondary**; the exact wording was not found). | Add a guess: after the question, the learner commits to an answer before anything is taught. The video below does it at 1:24. |
| The mystery must be the content | Interesting but irrelevant details lower learning: 58 studies, over 7,500 students (Sundararajan & Adesope 2020, **secondary**). | The user's version is the safe one: the mystery is the real question the mathematics answers, not a story laid over it. |
| Pieces need the whole | An overview first: advance organizers (Ausubel 1960; meta-analyses Luiten et al. 1980, Stone 1983: positive, sizes not retrieved, **memory**); Reigeluth's "epitome" lesson and 4C/ID's whole tasks (**checked** as described in summaries). Cues that show the organisation: retention g = 0.53, transfer 0.33 over 103 studies (Schneider et al. 2018, **secondary**). | Pieces are not the problem: segmenting helps (below). What is missing is placing each piece: one sentence on what it does for the question and what is still missing. |
| One picture | Moving between representations is the hard part of learning with several (Ainsworth 2006; Van Labeke & Ainsworth 2002, **checked**). For Bayes, a unit square beat a tree diagram in two experiments, 148 and 143 students (Böcherer-Linder & Eichler 2017, **checked**): the area shows which set is inside which. Concreteness fading: one concrete model made gradually abstract (Fyfe et al. 2014, **checked**; its breadth was questioned in 2020). | The user's preference for the square has a measured basis. A second picture is allowed, but as a stated bridge from the first ("the same sample, now as area"), never a swap. |
| The chat forgets | Models do much worse when a task is spread over many turns than when it is stated whole: about 39% on average, and they do not recover from an early wrong turn; restating the request whole recovers much of it (Laban et al. 2025 and a 2026 follow-up, **checked** from abstracts). Not the same situation as a week-long study chat, but the same remedy. | The frame cannot live in the conversation. It has to be a short standing text given again with every question. |
| Segments | Segmenting: small to medium gains in retention and transfer, 56 studies (Rey et al. 2019, **checked**). Videos under 6 minutes hold viewers best, 6.9 million sessions (Guo, Kim & Rubin 2014, **checked**). A question between segments halved mind wandering, about 40% to 20%, and raised note taking and the final score (Szpunar, Khan & Schacter 2013, **checked**; one lecture, one topic). | Cut at ideas, not at minutes, and end each part with a question. The video below runs in parts of one to four minutes. |
| "For a specific type of people" | Pask (1976) described holists, who want the framework first, and serialists (**secondary**; the basis is narrow). Matching teaching to a style has almost no support (Pashler et al. 2008, **checked**). | Each part above helps most learners. What differs between people is the dose. The method may be more general than its author thinks. |
| "It clicks" | Students taught actively learned more and felt they had learned less (Deslauriers et al. 2019, **checked**). | A lesson that feels clear is not yet a lesson learned. The method's morning questions measure the right thing; keep a tally. |

## 3. The video taken apart

3Blue1Brown, "Bayes theorem, the geometry of changing beliefs": 14:48, 117 sentences, 2,650 words (179 a minute).
From the timed transcript in the author's public captions repository (**checked**; narration only, not the frames).

| time | what happens |
|---|---|
| 0:00 - 1:01 | The destination is shown: the formula, who uses it, and three levels of understanding, to be taken in reverse: when you need it, why it is true, what the parts are. |
| 1:01 - 4:42 | One puzzle, Steve: librarian or farmer? The viewer is asked at 1:24. A sample of 210 people answers it. At 4:30 the viewer is told they now hold the heart of the theorem. No notation yet. |
| 4:42 - 8:37 | The general case. Each name arrives after the thing it names was used: prior 5:35, likelihood 5:59, posterior 7:40. The formula is assembled from the example's own numbers. Then who uses it. |
| 8:37 - 10:14 | The unit square, introduced as the same sample made continuous: one bridge sentence, then the formula read off as areas. |
| 10:14 - 13:22 | Step back: why counts help intuition (a second example, briefly), then where this sits in probability as a whole. |
| 13:22 - 14:48 | Back to Steve: what the puzzle left open. |

What it does that a chat answer does not: a quarter of its length goes to one question before any symbol; one
example runs from the second minute to the last; there are two pictures and the second is announced as a version
of the first; names come after use; the wider subject is placed after the piece is built, not before; it closes
on the opening question.

## 4. The tutor against the method

Read: `chat/prompt.md`, the lecture planner's prompt, what a turn is given (`contextFor` in `chat/server.mjs`),
the learner profile's shape, and the 13 answers of the six newest chats.

- **No map.** A turn is given the learner profile (one flat list, about 26 bullets for every subject ever asked),
  the stage, and lint feedback. A course gets a line or two in the profile. Nothing holds a course's question,
  its parts, or where the learner is. None of the 13 answers says what its course is for or where the topic sits
  in it; three mention the learner's homework. The plan's `why:` is a local reason to watch.
- **The picture is changed on purpose.** The prompt says: "if they ask the same thing again, change the picture,
  not the wording", and the profile repeats it ("vary the angle each time"). One topic asked three times in two
  days was drawn three ways (a height over the plane; a matrix moving a vector, then a dot product; a grid of
  weighted pairs), and the profile already names a fourth for next time. The one picture the profile records as
  owned ("a height") was kept across a related topic: what is written down is what gets kept.
- **Answers are islands.** A default answer is 9 to 15 sentences, 1 to 2 minutes, one idea, ending in an offer.
  That is one segment of the video above, and the offer plus "yes" is already a kind of "continue". What is
  missing is the plan over the segments: the next part is chosen at the end of each answer, not laid out at the
  start, so no part can be built to make the next one land.
- **The question comes first only sometimes.** 2 of the 13 open with a question; several open with the definition.
  The prompt allows posing the question first "only for a why where the obvious guess is wrong".
- **Titles are answers.** "X: Y" statements. The title is the one text on the stage for the whole lesson.
- **Lecture mode already has most of this**, for lessons planned from files: a plan, a "bible" (notation, running
  examples, colour meanings), parts of 2 to 4 minutes about one idea, a check question after each, a first part
  that is the map. It lacks a top question, and it takes about seven minutes of building per lecture minute.

## 5. Why a chat answer loses to a good video (reasoning, not measured)

A video is edited: scripted, cut, reordered, with one example and one picture chosen and everything else left
out by someone who knows where learners stumble. A chat answer is a first draft written in one pass. It follows
the order most text about the topic follows (definition, formula, example) and tries to be complete. The model
can do the editing when asked the right way, which is the user's own observation. So the work is to make the
tutor ask itself: what is the question, is it true, what is the one picture, what are the parts and their order.

Analysing a large set of videos is not needed for that. Section 3 took one video, a transcript and an hour. A
dozen videos the user found excellent, taken apart the same way, would give the habits and two or three worked
examples for the prompt. Examples have taught this model more than rules have.

## 6. What to try (nothing started; the user decides)

1. **A spine per course or topic**: the question (checked against every chapter: each either serves it in one
   line, or is marked a side topic), three or four questions under it, the parts and which are done, the home
   picture, the notation. A short file, given to the tutor with every question, and kept current by it. This
   answers ideas 1, 4 and 5 at once. Bends no axiom (it is context, not markup).
2. **Repeat means the same picture, a new angle inside it.** Replace the two "change the picture" instructions:
   a new example, a new entry point or a part not yet looked at, in the home picture. A new picture only as a
   stated bridge, or when the learner asks, and then the spine records it.
3. **A lesson planned whole, played in parts** ("prepare like Grant", already in the open list): question, guess,
   parts of one to four minutes, each ending by placing its piece and asking one thing, a "continue" on the stage.
4. **The question as the title**, so it stays on the stage. Prompt only.
5. **Judge it the user's way**: Bayes with the spine against the video, watched side by side; then delayed
   questions, not how clear it felt.

The user's caution stands: none of this should become a strict rule on its first statement. Each is a habit to
try on a few lessons and keep only if the user sees it work.

## Sources

- Gruber, Gelman & Ranganath (2014), Neuron 84: https://pmc.ncbi.nlm.nih.gov/articles/PMC4252494
- Richland, Kornell & Kao (2009), J. Exp. Psych.: Applied 15: https://pubmed.ncbi.nlm.nih.gov/19751074/
- Sinha & Kapur (2021), Review of Educational Research: https://ouci.dntb.gov.ua/works/4KnMgZq7
- Cialdini (2005), J. Social and Clinical Psychology 24, 22-29, as summarised at
  https://changingminds.org/disciplines/teaching/teaching_techniques/mysteries.htm
- Willingham (2009), "Why Don't Students Like School?", as summarised at
  https://teacherhead.com/2018/09/23/great-teaching-the-power-of-stories/
- Sundararajan & Adesope (2020), Educational Psychology Review 32: https://news.wsu.edu/2020/03/19/seductive-details-inhibit-learning/
- Schneider, Beege, Nebel & Rey (2018), Educational Research Review 23: https://doi.org/10.1016/j.edurev.2017.11.001
- Reigeluth's elaboration theory and 4C/ID: https://edutechwiki.unige.ch/en/Elaboration_theory, https://edutechwiki.unige.ch/en/4C-ID
- Ainsworth (2006), Learning and Instruction 16:
  https://nottingham-repository.worktribe.com/output/23577631/deft-a-conceptual-framework-for-considering-learning-with-multiple-representations
- Böcherer-Linder & Eichler (2017), Frontiers in Psychology: https://www.ncbi.nlm.nih.gov/pmc/articles/PMC5226638/
- Fyfe, McNeil, Son & Goldstone (2014), Educational Psychology Review 26: https://www.doi.org/10.1007/S10648-014-9249-3
- Laban et al. (2025), "LLMs Get Lost In Multi-Turn Conversation": https://arxiv.org/abs/2505.06120v1;
  the follow-up: https://arxiv.org/html/2602.07338v1
- Rey et al. (2019), Educational Psychology Review 31: https://is.mpg.de/publications/rey2018segmenting
- Guo, Kim & Rubin (2014), L@S: https://www.doi.org/10.1145/2556325.2566239
- Szpunar, Khan & Schacter (2013), PNAS 110: https://pmc.ncbi.nlm.nih.gov/articles/PMC3631699
- Pask (1976): https://www.pangaro.com/pask/pask-styles-and-strategies-of-learning.pdf;
  Pashler et al. (2008): https://pubmed.ncbi.nlm.nih.gov/26162104/
- Deslauriers et al. (2019), PNAS 116: https://pubmed.ncbi.nlm.nih.gov/31484770/
- The video's lesson page: https://3blue1brown.com/lessons/bayes-theorem; its timed transcript: the `3b1b/captions`
  repository on GitHub, `2019/bayes-theorem/english/sentence_timings.json`
