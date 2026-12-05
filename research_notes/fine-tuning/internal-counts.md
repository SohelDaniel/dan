# What we have: counts from this repo (2026-12-05)

Notes for `reports/Fine-tuning a model for Dan 2026-12-05.md`. Everything here was counted on this machine with
`measure/count.mjs` (in this folder) or read from the files named. Nothing from a chat is quoted. No model was
called for these counts; `./tutor FILE --check` was run on files and nothing was rebuilt.

## 1. The real chats (`chat/sessions/`, personal, never in git)

| | count |
|---|---|
| chat folders | 78 |
| with at least one answer kept as a turn file | 68 |
| turn files (`turns/NNN.dan` or `.txt`) | 140 (81 `.dan`, 59 `.txt`) |
| answers in the message logs | 142, on 21 different days, 2026-10-17 to 2026-12-05 |
| answers a week | about 20 on average; by week: 3, 66, 7, 1, 1, 11, 20, 33 |
| pass `--check` today (each turn played after the turns before it, as the stage played them) | 129 of 140 (92%) |
| a turn with a `parse:` line today | 5 of 140 |
| passed the server's check when they were given (`stage.ok` in the log) | 117 of 137 (85%) |
| characters of Dan, all turns | 458,049; median turn 2,121; one turn is 66,850 (a python list written out) |
| spoken lines | 1,423; median 9 a turn |
| spoken words | 28,183; median 187 a turn |
| plans kept (the hidden `plan` block) | 136, 102,038 characters |

Tokens were not counted with the tokenizer. At 3 to 3.5 characters a token for markup with LaTeX in it, the turns
are about 110 to 150 thousand tokens once the one outlier is set aside, and the plans about 30 thousand. The whole
real corpus is smaller than six copies of the system prompt (96,722 characters, 17,015 words, built by
`chat/system-prompt.mjs`: about 28 thousand tokens, measured below).

### The same turns, by the prompt they were written under

The prompt changed in ways that change what a good answer looks like. Sorting the turns by the day their chat was
started:

| era (what the prompt had gained) | turns | pass today | spoken lines | with a pointer the tutor wrote |
|---|---|---|---|---|
| before 2026-11-17 | 85 | 80 | 832 | 102 (12%) |
| from 11-17: things arrive on their word | 7 | 4 | 83 | 27 (33%) |
| from 11-28: plain talk, the map, the pointer | 27 | 25 | 285 | 151 (53%) |
| from 12-01: the working shown small | 21 | 20 | 223 | 128 (57%) |

So 48 of the 140 turns were written under anything like today's prompt, and 21 under today's exactly. The
pointer column shows why the older ones are not just "more data": they demonstrate a habit the project has since
dropped (things named and not pointed at). A model trained on all 140 would learn mostly the old habit.

### What a log line holds, and what it does not

`messages.jsonl` keeps, for an answer: the plan, the spoken lines, whether the check passed and its lints, and
four times (`first`, `stage`, `voice`, `done`). The turn's Dan is in `turns/`. Not kept anywhere in the chat's
folder:

- the model and the thinking level that wrote the answer;
- the version of the prompt and of the engine (a commit);
- the request as it was sent (`<memory>`, `<map>`, `<course>`, `<stage>`, `<last_scene_issues>`, the frame);
  the stage before a turn can be rebuilt from the turns before it, the learner's note and the maps cannot (only
  their latest state is on disk);
- token counts (input, cached, thinking, output);
- any judgement by the learner. The nearest thing is their next message: about a quarter of the user's messages
  say they did not get something (`reports/Learner interface audit 2026-12-05.md`, 3.2).

Claude Code keeps its own record of each `claude -p` conversation for a limited time; that is the only place
the full request and reply exist, and it is not ours to rely on. On this machine records are left for 24 of the
68 chats that have answers, the oldest from 2026-10-29: everything before that is gone.

### Time to the first word

Median seconds from the question, from `meta` in the logs:

| chats started in | answers | first text | voice starts | answer written |
|---|---|---|---|---|
| October (mostly a faster model, short thinking) | 76 | 9.7 | 12.6 | 20.3 |
| November | 45 | 42.5 | 49.7 | 62.5 |
| December | 21 | 37.2 | 45.7 | 59.3 |

The handoff's "46 s to the first spoken word" is the December row. In it the reply itself (plan, scene, map;
about 4,000 characters) is written in about 22 s after the first text, so roughly 50 tokens a second, and the 37 s
before the first text is thinking. That split is an estimate: the chat's log has no token counts (Claude Code's
own record has them, next section).

### What an answer costs in tokens (measured)

Claude Code keeps a record of each `claude -p` conversation with the token counts of every reply. Records still
exist for 24 of the tutor's chats (2026-10-29 to 2026-12-05): 68 answers, 66 written by `claude-opus-5-5` and 2
by `claude-haiku-5-5`. None by a Fable model. Read with `measure/usage.mjs` (numbers and model names only).

| median per answer | first answer of a chat (25) | later answers (43) |
|---|---|---|
| the whole request, tokens | 39,766 (32,400 in late October, 41,100 now) | 71,504 |
| read from the prompt cache | 658 | 52,141 |
| written to the cache (one-hour entries) | 37,727 | 11,076 |
| output tokens, thinking included | 6,986 | 6,031 (2,948 to 20,065) |

- **The tutor's prompt is about 28,000 tokens** and Claude Code's own part plus the question about 13,000. This
  comes from two points: the request grew from 32,400 to 41,100 tokens while the built prompt grew from 67,072 to
  96,881 characters, which gives 3.4 characters a token. The same sum rules out the handoff being loaded into the
  tutor's context (it would need 11.8 characters a token).
- **A new chat does not read the prompt from the cache.** In 21 of 25 first answers 658 tokens were read and
  about 38,000 written. Claude Code's page on caching says why: the cache is "effectively scoped to one machine
  and directory", and the chat server starts each chat's Claude in that chat's own folder
  (`spawn('claude', …, { cwd: chat.dir })`, chat/server.mjs). The four that did read 30 to 38 thousand were not
  looked into.
- **An answer is about 6,000 output tokens**, of which the reply itself (plan, scene, map) is 1,000 to 2,000 and
  the rest thinking. The split is an estimate from character counts; thinking is not logged apart.
- At list prices for Opus 5.5 ($4 in, $20 out, $0.20 cache read, $8 one-hour cache write, per million tokens):
  a first answer about $0.44, a later one about $0.22, about $0.30 on average over these 68. All 142 answers the
  project has ever given come to roughly $40. The owner pays a subscription, not this; it is what the same use
  would cost on an API key.

### How often one cache for all chats would have been warm

From the times in the message logs (`measure/first-answers.mjs`; times only). A cache entry lives an hour on a
subscription and five minutes on an API key, and each use renews it.

| | within the hour before | within five minutes before |
|---|---|---|
| a chat's first question (71 of 143 questions), any chat active | 33 of 71 | 17 of 71 |
| a later question (72), its own chat active | 67 of 72 | 46 of 72 |

So half of all questions are a chat's first, and for a little under half of those a cache shared by every chat
would still have held the prompt. This counts what the logs allow; it is not a test that sharing works.

### The prompt's parts

Characters, from the files `chat/system-prompt.mjs` joins (same script): the teaching habits (`chat/prompt.md`)
43,911 (45%); the language reference (README, "The language" to "The dictionary") 24,646 (25%); the toolbox
19,235 (20%); the worked examples 8,805 (9%).

## 2. Scripts, examples, the toolbox

| | files | pass `--check` | characters | spoken lines |
|---|---|---|---|---|
| `scripts/*.dan` (hand-written, regression corpus) | 39 | 39 | 29,986 | 133 |
| `chat/examples/*.dan` (worked examples in the prompt) | 5 | 5 | 8,811 | 34 |
| `chat/toolbox.md` | 33 moves | checked by `tests/toolbox.mjs` | 19,235 | |

The scripts are demonstrations of the engine, not answers to questions: no question, no plan, no learner.

## 3. Scenes kept from evals (`tools/eval/out*/`, not in git)

98 scenes: 80 from the pacing runs (20 derivations, four runs, Opus at `xhigh`), 18 from the two prompt trials of
2026-11-16 (Opus at `high`). Each has the question, the reply, the played scene, the check, a layout report and
frames; the 80 also have the judge's scores (Sonnet, low effort, rubric v2).

| | count |
|---|---|
| pass `--check` | 77 of 98 (79%); the pacing runs 59 of 80, the others 18 of 18 |
| judged, every one of seven dimensions 4 or more | 16 of 80 (20%) |
| that, and pass the check | 14 of 80 (17.5%) |
| pass the check, teaching and accuracy both 4 or more | 40 of 80 (50%) |
| mean scores | fit 4.19, binding 3.49, natural 3.94, picture 3.73, layout 3.00, accuracy 3.96, teaching 3.96 |
| seconds to write one, median per run | 60 to 99 at `high`; 164 to 237 at `xhigh` |

These are the only measured keep rates for "a frontier model writes, the checker and the judge filter": between
about one in six (strict) and one in two (lenient), on derivations, which are the hard case for layout. The 335
judged scenes the October report counted were in a scratch folder and are gone (the handoff's gotcha about
scratch folders); their numbers survive only in that report.

Also on disk, of less use: one built lecture (`chat/lectures/`, 89 `.dan` files counting drafts, the joined
lecture 73,214 characters), 2,093 cached voice clips with word times (`.tutor_cache/`), six dated backups of the
prompt, four blind A/B video pairs with their key (`.tutor_cache/followable/ab/`, never watched).

## 4. How often the language and the prompt change

Commits since 2026-10-17 that touch: `README.md` 47 (the language reference is part of it), `chat/prompt.md` 44,
`markup/script.cpp` (the parser) 22, `chat/toolbox.md` 9. The parser or the README changed on 2026-11-17, 11-27,
11-28, 11-29, 12-01, 12-04 and 12-05; the prompt last on 12-01. Changes since mid-November that alter what a
correct answer is, not just how it is drawn: things arrive on their word, so a thing's line goes right before the
sentence that names it (11-17); the lesson in parts with `map` blocks (11-27); plain talk and the frame said out
loud (11-28); pointing as it talks, a group or a category as a pointer (11-28, 11-29); a pointer at a cell of a
grid (12-01); the working shown small (12-01).

## 5. Earlier measurements this report leans on

- An untrained open 8B model against Claude on 12 new topics (2026-10-22, `reports/Copying vs composing.md`):
  claims shown 18% first try and 33% best of four, against Claude's 55% first try; picture 1.5 and 2.0 against
  3.4. Valid Dan for about 53% of its beats (`research_notes/Copying vs composing/training.md`).
- The same three questions on four settings (2026-12-05, `reports/Learner interface audit 2026-12-05.md`, 3.3,
  one run each): Sonnet quick 22 to 23 s, Sonnet medium 26 to 27 s, Opus quick 12 to 14 s (two questions), Opus
  long 50 to 78 s; every answer checked clean; Opus long pointed in 41 to 64% of sentences, the others in 13 to
  60%.
- The judge's noise is about ±0.15 on a mean (`docs/HANDOFF.md`, section 2).
- This Mac: Apple M5 (the base chip), 32 GB (`sysctl`).
