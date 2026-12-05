# When to fine-tune a model for Dan, 2026-12-05

The question: Dan is a small markup language plus teaching in plain words, so could a smaller model, tuned for
it, write the lessons? When would that be worth doing, and what should be done until then? And a side question:
the newest frontier model seems to teach better. Is that real?

This is research only. **Nothing was built and no existing file was changed.** What was counted on this machine
is in `research_notes/fine-tuning/internal-counts.md` (three small scripts beside it reproduce the numbers; they
print counts and never a chat's words). What was read outside is in `providers-and-speed.md` and `literature.md`
in the same folder, every source marked "opened" or "search summary". Below, a claim says which kind it rests on;
"measured here" means on this machine, from this repo.

Model calls made for this report: no lesson was generated and no eval was run. Two research agents (Claude
Sonnet, web only, about 330 thousand tokens together) and about nine pages fetched (each read by a small model).
The engine was only ever run as `./tutor FILE --check`.

## 1. The short answer

**Not yet, and for the tutor's own use probably not at all.** Three reasons, each from a count:

1. **What a fine-tune can learn is the half that already works.** Writing valid Dan and keeping the house form
   are checked by the engine, and Claude with the prompt gets them right: 5 of 140 real answers have a line the
   parser refused. What decides whether a lesson teaches (which picture, what order, what the learner is
   missing, being right) is judgement. The one time a small open model was tried here it showed 18% of what it
   said, against Claude's 55%. Studies outside say the same: small tutors copy the style and lose the substance.
2. **There is too little data, and the target is still moving.** 140 real answers exist; 48 were written under
   anything like today's prompt, 21 under today's exactly. Published fine-tunes of a small language used 21,000
   to 68,000 examples. The language or the prompt changed on seven days of the last three weeks, and the
   learner's side is about to be redone.
3. **Nothing it would buy is scarce today.** At API prices the owner's whole use would be about $25 a month
   (about $0.30 an answer). The 46 s wait is about 37 s of thinking, chosen on purpose; the same model thinking
   briefly answers in 12 to 14 s. No current Claude model can be fine-tuned anywhere, and OpenAI stops taking
   fine-tuning jobs on 15 December 2026, so "fine-tune" means training an open model and keeping it in step
   with the language by hand.

**When.** All four at once: the language has not changed for about two months; there is a need only a small
model meets (the tutor must run offline or for people with no Claude plan, or answers billed at API prices pass
a few hundred dollars a month); an open model as it is, given the whole prompt, comes close to Claude on
questions held aside (if it cannot, a tuned smaller one will not); and there are at least 2,000 checked lessons
in the language of that day. Those would have to be generated: 4,000 to 12,000 lessons written by a frontier
model at the keep rates measured here (one in six to one in two), roughly $300 to $5,000 at API prices and out
of reach on a subscription. Anthropic's terms also restrict training models on Claude's output: read them first.

**Meanwhile**, cheapest first:
1. Log with each answer the model, the thinking level, the version of prompt and engine, the token counts and
   the request as sent. None is kept today, and Claude Code's own records are already gone for 44 of 68 chats.
2. Put aside a private set of real questions that no prompt change is ever tuned on.
3. Try starting every chat's Claude in one fixed, empty folder. Today each new chat writes the whole prompt
   (about 38,000 tokens) to the cache afresh (21 of 25 first answers), and half of all questions are a chat's
   first. A shared cache would have been warm for 33 of 71 of them.
4. Brief thinking for the turns where the wait hurts most (a repair, "Explain again").
5. Run the blind test of section 8.

**On the newest model.** Probably real in direction, unknown in size, and not something seen on the stage: of
the 68 answers whose records survive, 66 were written by Opus 5.5, 2 by Haiku 5.5, none by Fable. A blind test
of 30 pairs of lessons (60 generations, about 75 minutes of watching) can show a strong preference (21 of 30 or
more) and nothing subtler. If newer models do teach better, that is one more reason not to freeze today's
teacher into a small one.

## 2. The earlier research: what holds, what changed, what was left open

Two earlier pieces looked at small models: `reports/Small model for tutor weak spots.md` (October) and
`reports/Copying vs composing.md` with its training note (2026-10-22).

**Still holds.**
- Their conclusion, "validity is easy to train; meaning is not". Section 5.2 adds outside evidence for it.
- "Do not train yet, and never whole scenes." Then there were 36 judged scenes with every score 4 or more; now
  there are 14 such scenes that also pass the check, and 48 real answers in today's style.
- A small open model does not compose lessons untrained: first try 18% of claims shown and a picture score of
  1.5, best of four 33% and 2.0, against Claude's 55% and 3.4 first try; valid Dan for about 53% of its beats.
- No current Claude model can be fine-tuned. Then the one exception was Claude 3 Haiku on Bedrock; it is still
  the only Claude in Bedrock's table (opened) and is reported retired since September (search summary).
- The speed guessed for this Mac (22 to 35 tokens a second for an 8B model) is now a measured row in a
  community table: 31.9 tokens a second for a 7B model (section 5.5).

**Changed.**
- **The wait.** Then the first sentence came after a median 7.9 s, on a faster model with short thinking. Now
  the voice starts after 46 s, on Opus with long thinking, by the owner's decision of 2026-12-05. Latency is
  now a real cost, but it is thinking time, not writing time (section 5.5).
- **The task.** Since then: things arrive on their word, lessons come in parts with a map, plain talk, pointing
  as it talks, the working shown small. The prompt grew from 67,072 to 96,881 characters in five weeks. A
  model trained in October would have learned a tutor that no longer exists.
- **The weak spot.** Binding (what is said is shown) was the weakest score, and a small "tagger" model was
  floated to repair it. The engine has since taken that work (pointing ahead, the pointer), so that idea is
  moot.
- **The market.** OpenAI is closing fine-tuning, Fireworks' managed fine-tuning takes no new jobs, and open
  models got better and much faster to rent (section 5.4).
- **Lost.** The 335 judged scenes the October report counted were in a scratch folder and are gone.

**Left open then, still open.**
- Logging what the learner did with an answer (redo, reject). Never built. It is item 1 of "meanwhile".
- Whether a larger open model, not an 8B one, composes lessons from the whole prompt. Never tried. It is the
  gate in section 7.
- Training by reinforcement against the checker (estimated then at $2,000 to $8,000 and four to eight weeks).
  Not costed again here.

## 3. What the task asks of a model

One answer is a hidden plan, a scene in Dan, and often a map. Split into parts, by whether the part is "learn
the language" or "judge how to teach", and by what can check it:

| part | kind | what checks it | what is known |
|---|---|---|---|
| 1. Valid Dan: verbs, ids, schemas, quoting | language | the engine, fully (`parse:` lines) | Claude: 5 of 140 real answers have a refused line. An untrained 8B model: valid for about half its beats. Outside: tuned 7B models reach under 2% unparsed (section 5.1) |
| 2. The house form: a sentence then its lines, a cue after its sentence, one formula step a sentence, how a pointer is written | language and style | the engine and counts (`hook:` lints, `tools/eval/pacing.mjs`, `talk.mjs`) | Moved by prompt edits alone: sentences with a pointer went from 12% to 57% in three weeks |
| 3. Talking plainly | style, partly judgement | counts (`talk.mjs`: algebra read aloud, "you/we") | Read-aloud algebra fell from 36% to 10% of sentences on one lesson by a prompt edit. Whether a word is the everyday word is judgement |
| 4. Showing what is said | between the two | `binding:` lints, `tools/eval/sentences.mjs` | The most common lint in real answers (605 lines). The small model's weakest point: 18% against 55% |
| 5. Choosing the picture | judgement, and knowing the subject | a judge, or the owner's eye | Claude chose 3D rightly for 34 of 36 questions. The small model's picture score: 1.5 against 3.4 |
| 6. Planning: the one question, the parts as a ladder, one idea a part, what the learner owns, is rusty on, is new to | judgement | nothing automatic | Judge's teaching score 3.96 on kept runs |
| 7. Being right: the facts, the algebra, the numbers | knowledge and reasoning | a judge (accuracy 3.96); python blocks compute | Outside: solving falls with model size (0.91, 0.70, 0.60 for 70B, 8B, 3B; opened) |
| 8. Reading the learner: an interruption, "I didn't get that", keeping the map | judgement over several turns | nothing automatic | A quarter of the owner's messages are "I didn't get that". Outside: adapting an explanation is the weakest use case on a tutoring benchmark (opened) |

Parts 1 to 3 are a language and a manner. They are what a fine-tune learns well, and also what the engine
already checks and Claude already does. Parts 4 to 8 decide whether the lesson teaches. They are where the small
model fell short here, and where the outside evidence says imitation does not carry (section 5.2).

The prompt shows the same split. Of its 96,722 characters, the language reference is 25%, the toolbox 20%, the
worked examples 9% and the teaching habits 45% (measured here). A model that had "learned the language" could
drop the first three, about 15,000 of 28,000 tokens. The teaching habits are the part that changes most often
(44 commits in seven weeks) and the part a fine-tune would freeze.

## 4. The data we have

Counts, measured here. Nothing is quoted from a chat.

### 4.1 Real lessons

| | |
|---|---|
| answers kept as turn files | 140, in 68 chats, on 21 days over seven weeks |
| pass `--check` today | 129 of 140 (each turn played after the turns before it); when given: 117 of 137 |
| size | 458,049 characters (median 2,121), 1,423 spoken lines, 28,183 spoken words; roughly 110 to 150 thousand tokens |
| plans kept | 136 |
| rate | about 20 answers a week on average (3 to 66) |

The whole real corpus is smaller than six copies of the prompt. And it is thinner than 140 in a second way:

| written under | turns | spoken lines with a pointer the tutor wrote |
|---|---|---|
| the prompt before 2026-11-17 | 85 | 12% |
| from 11-17 (things arrive on their word) | 7 | 33% |
| from 11-28 (plain talk, the map, the pointer) | 27 | 53% |
| from 12-01 (the working shown small) | 21 | 57% |

Three fifths of the real answers show a habit the project has since dropped. A model trained on all 140 would
learn mostly the old tutor.

What a log line does not hold: the model and thinking level that wrote the answer, the version of the prompt and
the engine, the request as it was sent (the learner's note and the maps exist only in their latest state), token
counts, and anything about how the answer landed. So even the 140 are answers without their questions' full
context: not training pairs as they stand.

### 4.2 Everything else

- `scripts/*.dan`: 39 hand-written scripts, all pass, 29,986 characters. Demonstrations of the engine: no
  question, no plan, no learner.
- The prompt's own material: 5 worked examples, 33 toolbox moves.
- Scenes kept from evals (`tools/eval/out*/`, not in git): 98, of which 77 pass the check and 80 are judged.
- One built lecture (89 files with drafts), from a mode since archived.

### 4.3 Is that enough? No, by one to two orders of magnitude

Every published fine-tune of a small language that worked used tens of thousands of pairs (section 5.1). Vendors
say 50 to 500 examples show an effect, but they mean tone and format, not a new language with a teaching method
attached. Counting generously (48 real answers in today's style, 14 to 40 kept eval scenes, 39 scripts) there
are about a hundred usable examples.

### 4.4 The synthetic route, and what it costs

The usual way: a frontier model writes lessons, the checker and a judge filter them, a small model is trained on
what is kept. This project has measured keep rates, which the literature does not report anywhere we looked:

| filter, on 80 judged scenes (derivations, Opus at `xhigh`) | kept |
|---|---|
| passes the check, and every one of seven scores is 4 or more | 14 of 80 (17.5%) |
| passes the check, teaching and accuracy 4 or more | 40 of 80 (50%) |

Derivations are the hard case for layout, so other subjects may keep more. With those rates:

| checked lessons wanted | generations needed | at about $0.16 each (prompt read from cache) | range (batch and cache, to no cache at all) |
|---|---|---|---|
| 2,000 (the least worth trying) | 4,000 to 11,400 | $640 to $1,800 | $300 to $5,000 |
| 20,000 (the published scale) | 40,000 to 114,000 | $6,400 to $18,000 | $3,000 to $50,000 |

How the price of one generation was reckoned: the request and output sizes are measured (section 6, rung 1),
the prices are Anthropic's list for Opus 5.5 (opened). A judge call on top is not measured; a few cents each.
Training itself is the cheap part: 2,000 lessons are about 2 to 3 million tokens, a few dollars a pass at the
rates Together lists for 8B to 9B models (opened).

Three things make it worse than the table:
- **Not on the subscription.** A generation takes 60 to 99 s at `high`: 4,000 of them are 70 to 110 hours of
  writing, twelve times every scene this project has ever had judged (335, over weeks). What the weekly limit
  allows was not measured.
- **Every change to the language spoils part of the set.** The examples carry the language of the day they were
  written. The one production paper that reports on this (opened) names upkeep as its main limitation.
- **The terms.** Anthropic's consumer terms (the subscription) forbid using the service to develop or train
  machine-learning models, in a clause about competing products; the commercial terms (the API) forbid training
  competing models unless Anthropic approves (both opened 2026-12-05, summarised by the fetch tool). Whether a
  small model that writes Dan for this tutor "competes" is not ours to decide. Read both, or ask, before any
  training data is generated with Claude.

## 5. What is known outside

### 5.1 How many examples a small language needs

- A production system for a workflow language (Microsoft, 2026; opened here twice): about 68,000 pairs. A
  LoRA-tuned 7B model then matched a GPT-4 system that retrieved examples (similarity 0.72 against 0.70, 1.8%
  against 2.1% unparsed) at a tenth of the latency (1.3 s against 13.0 s). Its authors warn that such a model
  goes stale as the language changes.
- The same group two years earlier (opened): retrieval of examples reached parity with fine-tuning on
  similarity and did better on names the tuned model had not seen. Dan's whole reference is already in every
  prompt, which is the far end of "retrieval".
- Narrow Python domains (opened): about 21,000 written-and-checked exercises per domain; LoRA was the most
  consistent gain. Hardware-description languages: 27,000 pairs and up (search summary).
- **No published learning curve was found for a small language below about 5,000 examples**, and no keep rates
  for data filtered by a compiler. "2,000 to try" in this report is a hopeful guess, not a finding.

### 5.2 Distilling judgement into a small model

- An 8B model trained on a frontier model's tutoring turns and then on preferences scored 9.37 against the
  frontier model's 9.40 (opened). But the unit was one tutor turn in a maths dialogue, the judge was the
  frontier model itself, and the two human raters barely agreed.
- A tutoring benchmark (opened): model size bought problem solving (0.60, 0.70, 0.91) and no pedagogy
  (scaffolding 0.64, 0.61, 0.63).
- The standard warning on imitation (search summary): people rated imitation models as good as the original;
  targeted tests showed they had copied style and not correctness; more imitation data did not close the gap, a
  stronger base model did.
- Nothing found distils a planned, drawn, spoken explanation, or measures learners after one.

For this project: tone, structure and the look of a lesson will copy first, and those are what a quick look
rewards. Order, choice of picture and correctness will copy last, and the checker tests none of them.

### 5.3 Grammar-constrained decoding

- It guarantees form and nothing more. Forced formats hurt reasoning when the format makes a model answer
  before it thinks (one study, opened: a small Claude fell from 86.5 to 23.4 on a maths set under a JSON
  format), and are neutral or helpful when reasoning is free first (opened). So: the plan free, then the scene
  constrained.
- Speed cost runs from none to about three times per token, by engine (opened).
- Where it exists: locally in llama.cpp; hosted at Fireworks; at OpenAI only inside a tool call. Anthropic
  offers JSON Schema only (all opened). So for Claude it is not available, and not needed: 5 of 140.
- For a small model it would lift validity from about half to nearly all, and leave meaning where it was. The
  grammar would be a second description of the language to keep in step with the parser.

### 5.4 Who offers fine-tuning today

| | what | note |
|---|---|---|
| Anthropic | nothing for any current model | Bedrock's table lists only Claude 3 Haiku (opened), reported retired (search summary) |
| OpenAI | being wound down | existing customers may start jobs until 2026-12-15; closed to new users (opened, and opened again here) |
| Google Vertex | supervised tuning of Gemini Flash models | recommends 100 to 500 examples; nothing about taking weights away (opened) |
| Together | LoRA on 31 open models, full tuning on 10 | $0.34 to $1.16 per million training tokens, $4 minimum (opened) |
| Fireworks | managed tuning takes no new jobs | (opened) |
| Groq | serving a customer's LoRA | enterprise only, one 8B model (opened) |
| this Mac | LoRA with mlx-lm | possible for 7B to 14B models by its documentation (an old page); not measured on a base M5 |

No page read says tuned weights can be taken away, except training locally. So independence from a vendor means
an open model trained by us.

### 5.5 Speed, against the 46 seconds

Where the 46 s goes (measured here, December medians): the first text arrives after 37 s, the voice starts at 46
s, the answer is written by 59 s. The reply itself is some 1,000 to 2,000 tokens written at about 50 a second.
The wait is thinking.

| option | first spoken word, about | whole answer written | source |
|---|---|---|---|
| today: Opus, long thinking | 46 s | 59 s | measured here |
| Opus, brief thinking | under 14 s | 12 to 14 s | measured here, two questions, one run each |
| Sonnet, brief or medium thinking | under 27 s | 22 to 27 s | measured here, three questions, one run each |
| open 120B model on a fast host | a few seconds | 1 to 3 s (470 to 1,790 tokens a second) | provider's list (opened), an independent tracker (search summary) |
| 7B to 8B model on this Mac, today's prompt, nothing cached | 50 s or more | 80 s or more | reckoned from a community table (opened): 723 tokens a second to read a prompt, 31.9 to write |
| the same, tuned so a short prompt is enough | about 15 s | about 50 s | reckoned from the same row |

The last two rows are arithmetic on one row of a table that its page marks as provisional; reading speed falls
as a prompt gets longer, so the 50 s is a floor. Larger local models are slower: a dense 14B probably under 20
tokens a second on this chip (reasoned from memory bandwidth, not measured).

Two things follow. A local model with today's prompt is no faster than today and far weaker, so local only
makes sense tuned. And the cheapest way to 15 s is not a tuned model at all: it is the present model thinking
briefly.

## 6. The ladder

Cheapest first. Each rung says what it buys, what it risks and what it needs.

**Rung 0. Log, and set questions aside.** Buys the ability to decide any rung above. Costs a few lines in the
chat server and the eval runner (the eval's calls already return token counts; the chat server reads none
today). Details in section 7.

**Rung 1. One folder for every chat's Claude; a prompt that stops growing.** Measured here from Claude Code's
own records of 68 answers:

| median per answer | first answer of a chat (25) | later answers (43) |
|---|---|---|
| the request, tokens | 39,766 | 71,504 |
| read from the cache | 658 | 52,141 |
| written to the cache | 37,727 | 11,076 |
| output, thinking included | 6,986 | 6,031 |

A new chat pays for the whole prompt again. Claude Code's page on caching (opened here) says the cache is in
practice tied to one machine and one folder, and the chat server starts each chat's Claude in that chat's own
folder. Half of all questions are a chat's first (71 of 143). Had every chat shared one cache, it would have
been warm for 33 of those 71 (some chat active in the hour before).
- Buys: at API prices, about $0.30 of a first answer's $0.44. On the subscription, some of the weekly limit, if
  cache writes count toward it more than reads do (not verified). Probably little time (not measured).
- Risks: Claude Code finds a conversation to resume by its folder, so existing chats would lose their thread
  once (the server already recovers by asking again as a new conversation). The folder must be empty: Claude
  Code reads instruction files from where it starts, and the repo's own would add 100,000 characters.
- Needs: a one-line change and one check that a second chat's first answer reads the cache. It is an inference
  from the records and the documentation until that check is made.
- The prompt: 67,072 to 96,881 characters in five weeks. Each habit added is paid on every answer.

**Rung 2. Brief thinking where the wait hurts more than depth.** A repair of the last sentence, "Explain
again", a part written ahead. Buys 46 s down to 12 to 14 s for those turns. Risks a thinner answer; lessons stay
on long thinking by the owner's rule. Already proposed in the interface audit (its proposal 5). Needs nothing
new.

**Rung 3. A cheaper Claude for what is not a lesson.** Planning a course from files, a title, the learner's
note. Sonnet 5.5 is half Opus's list price, Haiku 5.5 a fortieth (opened). Measured here on lessons: Sonnet is
about three times as fast, thinner, and reads more algebra aloud, which is why lessons do not use it. Buys some
of the weekly limit. Two of the 68 recorded answers were already written by Haiku; which path chose it was not
looked into.

**Rung 4. An open model as it is, with the whole prompt, on a fast host.** This is the experiment that says
whether the rungs above it can work. An open 120B model costs about 1.5 cents an answer with the whole prompt
uncached and answers in seconds (provider's list prices, opened). On the text-only part of a tutoring benchmark
it scored 56.0 and its 20B sibling 49.0 (opened; not comparable with the other scores quoted in section 8,
which are for all samples).
- Buys: an answer in a few seconds, a twentieth of the price, a second vendor. Not offline.
- Risks: teaching quality is unknown; the only measurement here is of an 8B model. The learner's questions and
  note would go to another company.
- Needs: a key, an adapter in `tools/eval/run.mjs` for another kind of endpoint (not built), the questions held
  aside. Under a dollar of calls for 40 questions.

**Rung 5. A grammar, for an open model.** Buys an end to refused lines, about half of an untrained small
model's failures. Leaves meaning untouched. Needs a grammar of Dan kept in step with the parser, and the plan
left free before the scene. Not available for Claude and not needed there.

**Rung 6. Distil into a small open model.** LoRA on an 8B to 12B model, or a mixture-of-experts model with
about 4B active.
- Buys: the tutor offline, no weekly limit, no vendor, a short prompt, about 15 s to the first word on this Mac.
- Risks: the judgement half of the task (section 3); retraining at every change of the language; two systems to
  keep; a ceiling at the teacher of the day, and usually below it.
- Needs: everything in section 7, the data of section 4.4, and an answer on the terms.

**Rung 7. Fine-tune a hosted model.** Not offered for Claude. Closing at OpenAI. Possible for Gemini Flash and
for open models at Together. Buys a shorter prompt on someone else's middling model: neither offline nor
independent. For this project it buys the least of any rung. Skip it unless Anthropic offers tuning of a
current model.

## 7. When, and what to start today

### 7.1 "Now" means all four

1. **The language has stopped moving.** Eight weeks with no commit that changes what a correct answer is (the
   parser, the README's language section, the habits in the prompt). Today: such changes on 7 of the last 19
   days, 47 commits to the README and 44 to the prompt in seven weeks, and a redesign of the learner's side
   planned.
2. **A need that only a small model meets.** At least one of:
   - the tutor has to work offline, or for people who have no Claude plan;
   - answers billed at API prices cost more than about $300 a month. That is about 1,000 answers a month, twelve
     times the owner's own use. The data alone costs $300 to $5,000, so it pays back after roughly 1,000 to
     17,000 answers at $0.30 saved each, before any of the work is counted;
   - a first word under 10 s is wanted for whole lessons, and rungs 1 and 2 did not reach it.
3. **The gate is passed without training.** On at least 40 questions held aside, an open model given the whole
   prompt gets: a check pass rate within 10 points of Claude's; at least four fifths of Claude's share of claims
   shown (`sentences.mjs`); judged teaching and accuracy within 0.3 of Claude's (twice the judge's noise, two
   runs); and in ten blind pairs watched by the owner it is preferred or tied at least three times. If a model
   of the size that can be run fails this untrained, training a smaller one on imitations will not fix it: in
   the imitation study more data did not close the gap, a stronger base did.
4. **The data exists.** At least 2,000 checked lessons in the stable language to try a LoRA at all, and expect
   to need 10,000 or more before it holds on unseen topics. "Checked": passes the check, binding and layout
   lints under a set count, teaching and accuracy 4 or more from a judge that is not the writer, and one in
   twenty looked at by a person. At 20 real answers a week, real use gives about 1,000 a year, so the training
   set will be generated and the real lessons are the test set.

Until all four hold, the answer stays "not yet", whatever new model or tool appears.

### 7.2 Start today

1. **Log with each answer** (in the chat's own log, which stays private and out of git):
   - the model's id and the thinking level;
   - a hash of the built prompt and the commit of the engine;
   - the request as sent: the learner's note, the maps, the stage, the issues fed back;
   - token counts: input, read from cache, written to cache, output;
   - the check result and the four times (already kept);
   - what happened next, as plain events: interrupted, played again, a part stepped back through, the lesson
     continued or left. Whether to add a button that says "this one was good" is the owner's call; the events
     cost nothing and need no choice from the learner.
2. **A held-out set, in two halves.** Private: every fifth first question of a real chat goes into a local,
   ignored file, never used when the prompt is edited. Public: 40 new questions, including follow-up turns with
   a stage already drawn, since half of all answers are those. `tools/eval/prompts-novel.json` (60 questions, made
   in October to measure composing) is the nearest thing today; whether later prompt changes were tuned on
   it was not checked, so treat it as used.
3. **Keep what the evals write.** Every scene that passes is a free example, with its question. Keep runs in a
   lasting folder, with the model, the prompt's hash and the token counts in `meta.json`. 335 judged scenes
   were lost to a scratch folder.
4. **Make the check of rung 1.**
5. **Run the test of section 8** when the week's limit allows.

## 8. Does the newest model teach better?

### 8.1 What can be said without a test

- **Across generations, yes, on rubrics.** On a tutoring benchmark of 1,490 cases scored by a model judge that
  agreed with human experts about as often as they agree with each other (opened here twice): a model one
  generation on scored 55.3 against 36.1; thinking variants scored 3 to 4 points over the same model without;
  one Opus version to the next, 1 to 2 points. Fable is a tier above Opus, not a version on, and its list
  price is twice Opus 5.5's (opened), so a real difference is plausible.
- **Not on learning.** No study found compares model generations by what learners could do afterwards. The
  trials that measured learning used an older model with a heavily scripted prompt (opened): the prompt
  mattered more than the model. None tests lessons that are drawn and spoken.
- **Not from the stage.** In the 24 chats whose Claude Code records survive (2026-10-29 to 12-05), no answer
  was written by Fable: 66 by Opus 5.5, 2 by Haiku 5.5 (measured here). Where the impression comes from is not
  known: text chats with a newer model, or lessons older than the records.
- **The impression is weak evidence either way.** It is unblinded. If it comes from text chat it compares a
  different medium, where the reader sets the pace and can read again. And a feeling of having learned is a
  poor guide: in a well-known study students who learned more rated their learning lower (search summary).
- **One reason for doubt in the other direction.** Every habit in the prompt was measured on Opus. Another
  model may follow them differently: point less, read more algebra aloud.

So: likely real in direction, unknown in size, unknown whether it survives the stage. Worth a test because the
answer changes two decisions: which model the tutor uses, and whether freezing today's teacher into a small
model is a good idea at all.

### 8.2 A blind test, designed and not run

Write it down first, in the manner of `reports/Lesson shape A-B preregistration.md`: the questions, the bar and
the vetoes fixed before anything is generated.

**Material.** 30 first questions the owner would like answered, from the held-out set. Each is written twice
with today's prompt and voice:

```
node tools/eval/run.mjs --variant full --model claude-opus-5-5  --effort high --prompts PAIRS.json --out DIR
node tools/eval/run.mjs --variant full --model claude-fable-5-2 --effort high --prompts PAIRS.json --out DIR
```

Each scene is rendered with the voice (`--record`) and the two videos of a question are named x and y by a
shuffle whose key goes to a file that stays closed until the end. One call first, to see that the plan accepts
the second model at all.

**The verdict: a blind preference.** The owner watches each pair in a random order and marks x, y or "no
difference". Ties are dropped.

| pairs that are not ties | needed for one side to win (two-sided, 5%) | chance of seeing it if the true preference is 65% / 70% / 75% |
|---|---|---|
| 20 | 15 | 25% / 42% / 62% |
| 30 | 21 | 36% / 59% / 80% |
| 40 | 27 | 44% / 70% / 90% |

So 30 pairs find a strong preference four times in five, and miss a mild one more often than not. A mild
preference (65%) would need about 85 pairs, which nobody will watch, and would not justify twice the price
anyway. Fix the number of pairs before starting; do not add pairs after looking.

**Counted on the same 60 scenes, as vetoes and description, not as the verdict:** check pass rate, layout
score, `binding:` lints, the share of claims shown (`sentences.mjs`), algebra read aloud and pointers
(`talk.mjs`), seconds to the first text and to the end, output tokens. A veto would be, for example, three more
failed checks out of 30, or a first word more than 20 s later.

**The judge, second.** `tools/eval/judge.mjs --rubric v2`, twice. Its noise is about 0.15 on a mean, so a
difference under 0.3 is not one. The judge is itself a Claude model scoring two Claude models; whether judges
favour their own kind is disputed in the literature (opened abstract, and search summaries), so the judge
informs and does not decide.

**A check on the feeling.** For eight topics the owner does not know, four go to each model at random, blind.
Three questions on each topic are written beforehand from the question alone, not from the lessons, and
answered a few days later. Eight topics cannot prove anything; the point is to notice if the feeling and the
quiz point opposite ways.

**The rule.** Change the tutor's model only if the preference reaches 21 of 30, no veto fires, and the cost is
accepted. Anything less: keep Opus, and write down what the test did see.

**What it costs.** 60 generations, 30 of them on the dearer model, and 60 judge calls. At list prices roughly
$15 to $40 in all (reckoned from the sizes in section 6; Fable at twice Opus). On the subscription: 30 Opus
lessons are a week and a half of ordinary use, and 30 on Fable draw on an allowance the handoff records as
tight. About 75 minutes of watching (60 lessons of about 75 s). Say the cost before starting.

## 9. What was not checked

- Whether one shared folder really makes a second chat read the cache (rung 1). Inferred from the records and
  one documentation page.
- How the subscription's weekly limit counts cache writes, reads and thinking; how many generations a week it
  allows.
- The split of an answer's 6,000 output tokens into thinking and reply (estimated from character counts).
- Any speed on this Mac. The local rows of section 5.5 rest on one row of a community table and on arithmetic.
- Whether the plan accepts Fable for the tutor's kind of call.
- Whether training a Dan-writing model on Claude's output is allowed by the terms: the two pages were read
  through a fetch tool's summary, and the question of "competing" is a legal one.
- Most outside claims marked "search summary" in the notes; of the ones marked "opened", five were opened a
  second time for this report (OpenAI's wind-down, Claude Code's caching page, the M5 row, the production
  paper, the tutoring benchmark).
- Tokens were never counted with a tokenizer. The prompt's 28,000 comes from two measured requests; corpus
  sizes are characters divided by 3 to 3.5.
- No lesson was generated, so nothing here says how any model other than Opus writes Dan today.

## 10. Notes and scripts

- `research_notes/fine-tuning/internal-counts.md`: every count above, with how it was made.
- `research_notes/fine-tuning/providers-and-speed.md`: fine-tuning on offer, prices, constrained output, fast
  hosts, Apple Silicon, the terms.
- `research_notes/fine-tuning/literature.md`: example counts, distilling tutors, constrained decoding, newer
  against older models, testing blind.
- `research_notes/fine-tuning/measure/count.mjs`, `usage.mjs`, `first-answers.mjs`: run from the repo's root;
  they print numbers only.
