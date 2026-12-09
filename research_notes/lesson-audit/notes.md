# A lesson that lost its learner: what was found, tested and concluded

2026-12-09. The bar for every test was written first: `reports/Lesson audit 2026-12-09 preregistration.md`
(results are at its end). Outside sources: `sources.md` beside this file (two agents' reading notes, each claim
marked "opened" or "snippet"). The tools: `./tutor F --says`, `tools/eval/run.mjs` (`first`), `twostage.mjs`,
`meaning-judge.mjs`, `prompts-meaning.json`.

The lesson was on a probability density, two parts, in the released app. The learner could not follow it and
named five things. One run a question throughout, one judge a measure: a difference of one lesson is noise.

## 1. The tutor corrected itself

**The cause is the engine.** The tutor wrote `{p.y}` for a point riding the curve; the stage said "0" where the
picture showed 0.18, in six sentences (read from the voice's own word records). A property whose written numbers
are all whole is shown whole, and the one height typed in the scene was an axis dot's 0. Fixed (`shownWhole`),
with a test that fails before. Over the 82 kept chats (1,875 sentences) the old and the fixed engine differ in
7 sentences of 2 chats.

**Why the tutor said so.** It is sent a picture of its last frame, with its last sentence as the subtitle. The
second request replayed exactly (the recorded conversation copied, the same message and picture):

| the picture sent | replays | corrects "the zero" somewhere | at the part's opening |
|---|---|---|---|
| as it was (the subtitle says 0) | 4 | 4 | 1 (and the original) |
| drawn by the fixed engine (0.18) | 4 | 0 | 0 |
| as it was, with one more sentence in the rule (say the right number and what it replaces; never that something was put badly) | 4 | 4 | 2, and 2 more in the second sentence |

So the correction is the prompt's own rule at work (a wrong number the learner heard is put right once), and it
ends when the number is right. The extra sentence removed the self-blame and pulled the correction to
the front of every part: not adopted. What is published on a tutor that corrects itself is thin: a plain
correction with its reason is not shown to hurt, a rote apology is liked least (sources, A6).

## 2. Nothing paused

From the voice's word times of that lesson's first part (12 sentences, 97 s): 175 words a minute while talking,
162 with the gaps. After every sentence about half a second, except after the two formula sentences (2.4 s and
1.6 s). Rests of a second or more: 1.2 a minute, which is 3Blue1Brown's rate (1.3) and a fifth of StatQuest's
(5.8; `research_notes/teachers/notes.md`). The three sentences that say what the axes mean are each followed by
half a second. The voice is sent plain text: no pause, no stress, no direction.

Published (sources, A1, A2): breaking narration up helps, most for novices and fast, complex material, and a
pause the system puts in helps about as much as one the learner chooses (learners rarely press pause); nothing
gives a length for a pause after a definition; nothing shows an expressive synthetic voice teaches better.
Inworld takes `<break time="1s"/>` (at most 20 a request) and stress by capitals or single asterisks; a style
direction only on the full model.

**Tried**: a line in the learner's note asking for a beat after being told what something means (section 3's
table). Rests written doubled (12 to 23 over eight lessons); a rest follows 43% of defining sentences where it
followed 31%. The bar was two thirds: **not met**. **No stage rule isolates a definition either**: "rest after a
sentence that brought something new" would catch 61% of defining sentences and fire after 45% of all sentences.
What is left is plain room: the gap after every sentence is one constant (`say_.total + 0.15` in
`Engine::update`). Two recordings of that first part, as it is and with 0.6 s more after each sentence, were
made for the learner's ear (101.6 s with 2 rests of 0.9 s or more; 108.8 s with 11); nothing was changed.

## 3. A word never unpacked, and a Board without the definition

Eight "what does this quantity mean" questions (the density question three times), first answers, long
thinking, with the learner's note as it is and with three lines added to it (a beat after a definition; an
everyday word shown on the stage with something to see or count before it is used again; the definition written
once in general letters). A model that did not know the arm marked each lesson.

| | the note as it is | predicted | three lines more | the bar | |
|---|---|---|---|---|---|
| defining sentences followed by a rest of 1 s or more | 11 of 36 (31%) | under a quarter | 18 of 42 (43%) | two thirds | not met |
| everyday words shown within two sentences | 14 of 27 (52%) | under half | 27 of 32 (84%) | three quarters | **met** |
| lessons whose stage states the general rule | 7 of 8 | under half (wrong) | 8 of 8 | seven | met |
| check clean | 8 of 8 | | 8 of 8 | at most one fewer | held |
| spoken words, median | 202 | | 234.5 (+16%) | at most 15% more | missed by a point |

In the three density lessons "crowded" was shown in none with the note as it is, and in all three with the
lines: people drawn as dots along the axis, bunching where the curve is high, and the shaded area set beside
the share of dots in it. Published (sources, A3 to A5): reading the height as a probability is the documented
error about densities; an analogy needs its mapping said and its limit named; a general statement beside its
instances is the best-motivated reference, though no experiment shows a panel of instances alone does harm.

**The Board, counted** over the 82 kept chats (a rough classifier of each formula line): 68 have formulas; 41
hold at least one general statement, 11 only worked instances, 16 mixed. The prediction ("most hold only
instances") was wrong. The lesson audited is one of the mixed: five instance rows and the total-area line, and
never the defining line with letters. The Board shows what the stage wrote; it gets the definition when the
lesson writes it, which the note's line achieved in 8 of 8.

## 4. The wait before the first word

That lesson's first answer wrote its first text after 68 s. Fifteen questions, the long-thinking answers of
this morning as the baseline:

| | long | Opus, quick | Sonnet, quick | Haiku, quick | the bar |
|---|---|---|---|---|---|
| first written text, median | about 39 s in the app | 12.6 s | 15.6 s | 12.7 s | under 15 s |
| the whole call, median | 58.3 s | 23.1 s | 24.1 s | 17.0 s | |
| answers that play | 15 | 15 | 14 | 14 | at most one fewer |
| check clean | 13 | 15 | 13 | 13 | at most two fewer |
| layout, median worst moment | 97 | 100 | 96.5 | 100 | at most 3 lower |
| the student's exam | 58 | 58 | 58 | 47 | within 6 |
| moments lost, a lesson | 1.6 | 1.9 | 1.4 | 1.9 | at most 0.5 more |
| spoken words, median | 224 | 167 | 191 | 114 | |
| formula lines, and parts coloured after their things | 38, 46 | 18, 8 | 23, 10 | 11, 0 | |

Formula symbols were too few to count (2 to 6 an arm). By its bar Opus with quick thinking passes and Haiku
fails the exam by eleven points. **Then the part that was not in the bar**: a judge that looks at the frame as
each sentence ends found the stage did not show what was said in 13% of the quick answers' claims against 4%
of the long ones' (added after an error was seen, so not preregistered).

**A lesson that starts quick** (six questions; long thinking continues the first answer's own conversation):

| the first thing written | first text | both parts check clean | long thinking takes something back aloud | claims of it the stage does not show | the exam |
|---|---|---|---|---|---|
| one long-thinking part alone | about 39 s in the app | | | 4% | 53 |
| a long part, then a long part (control) | about 39 s | 5 of 6 | 0 | | 54 |
| a quick part, then a long part | 12.6 s | 5 of 6 | 1 (a thing drawn in the wrong slot) | 13% | 64 |
| a quick opening (title, picture, the short answer), then a long part | 4.4 s | 6 of 6 | 1 (a slot named before any rule) | 6 of 17 | 39 |
| the same, told to commit to nothing unworked | 4.4 s | 5 of 6 | 0 | 8 of 16 | 43 |

The exam is the simulated student's on the same six questions (twelve points a lesson; about six points of
noise at this size). The two percentages are over the fifteen first parts of the table above. The opening's own bar was: nothing taken back, and no claim the stage does not show. The
first form missed both. The stricter form stops the contradiction by saying nothing in particular, and then
half of what it says has no picture: the voice over an empty frame, which this project already guards against
(`nothingToSee`). The lesson that follows an opening also covers less: its long part starts down the ladder
("the smallest case") where a long first answer gives the short whole answer and its mechanism.

Published (sources, B1, B2): a fast speaker with a slow planner has no measurement behind it, and its known
failure is the committed opening the plan then contradicts; people take a wait for thought up to about ten
seconds; fillers improve the felt wait and nothing else.

**A model on the learner's laptop** (sources, B4): the tutor's instructions are about 46,000 tokens, and a base
Apple laptop reads a prompt at 118 to 187 tokens a second with a 7B model: four to six minutes before the first
word, uncached. No source shows a small model following this language; the route is a fine-tune, and the
lessons to train one on do not exist (`reports/Fine-tuning a model for Dan 2026-12-05.md`). Not a way to a
fast first word today.

## What follows

1. The engine fix is the answer to the correction, and goes out with a release. With it goes a second fix found
   in the same lesson: a shaded area had no place of its own (`regionShape`), so a value written at it stood in
   the stage's corner and a pointer sent to it left for the corner.
2. Three lines for a learner's note work today for grounding a word and for the general definition; for a
   pause they do not.
3. No fast start is proposed. Quick thinking for a whole part trades a third of the wait for more small errors
   on the stage, one of which a later part takes back aloud: the very thing this audit began with. A quick
   opening missed its bar twice. The wait is thinking, and today's evidence says the thinking is doing work.
4. More room after every sentence is one constant; whether it helps is the learner's ear to say. Two
   recordings were made for that.
