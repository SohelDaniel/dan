# Keeping the tutor's scenes to show them to the tutor again: audit, research, plan (2026-12-06)

The user's question: would it be better to keep every scene the tutor makes and take them in again, "such that it
cuts down on costs", "for rendering speeds and examples", on one condition: only the scene is taken in and nothing
is remembered, so a fresh chat outside a course has "zero info on the user". Asked for: research, an audit, a plan.
Nothing was built, and no call to Claude was made for this.

Marks. [log]: counted from this install's usage log and chat folders (the learner's own data: only sums are
written here). [ref]: Anthropic's prompt-caching reference as bundled with Claude Code. [S]: a search summary, the
source not opened in full. [own]: an earlier finding of this project.

## 1. What is already kept, and what uses it

- **Every answer is a file** (`turns/NNN.dan` in the chat's folder). A lesson is its script: the Lessons page
  plays any of them again with no call to Claude.
- **The voice**: one recording a sentence on disk, keyed by its words, the voice and the pace (2,255 on this
  Mac). A lesson played again asks nothing of Inworld.
- **Typeset formulas** (about 17,000 cached files) and **covers** (97).
- **`chat/library/`** ("Keep picture"): the names of the saved scenes go with every message (`<library>`), a
  scene's markup only when the learner's message names it. One scene was saved in two months.
- **The prompt's own examples**: five whole scenes (`chat/examples/`) and the toolbox's 35 moves. They were
  chosen, each is tested (`tests/toolbox.mjs`), none is about anyone, and they sit in the cached prompt.
- **A course's map**: the one place where a chat is meant to know what came before it.

So the storing is done. The open question is only whether stored scenes should be shown to Claude.

## 2. Where an answer's cost goes [log]

Fourteen real calls, each priced from its own tokens at list price (`PRICES` in chat/usage.mjs).

| | calls | dollars | cache writes | output | cache reads | fresh input |
|---|---|---|---|---|---|---|
| answers | 6 | 1.91 | 58% | 40% | 1% | 0% |
| parts made ahead | 6 | 1.66 | 36% | 60% | 4% | 0% |

- **A chat's first answer with the prompt not in the cache: $0.44 to $0.50**, of which $0.31 to $0.34 is writing
  the system prompt (39 to 42 thousand tokens at $8 a million, an hour's write). Three of four first answers
  were so: more than an hour had passed since the last call (73 and 111 minutes), or the prompt had been changed
  that day (development only). The one that found the prompt cached, two minutes after another chat: $0.18, 996
  tokens written.
- **Output is mostly thinking**: 4.1 to 8.3 thousand tokens an answer, 57 to 74% of it thinking. What is not
  thinking (the plan, the scene, the map) is 1.7 to 3.3 thousand tokens: 3 to 7 cents.
- **The scene itself is about 2 cents**: a median 2,193 characters over 150 real scenes (700 to 900 tokens).
  Half of those characters are the spoken sentences.
- A later answer writes 8.4 to 8.6 thousand tokens (the turn before it, with its thinking): 7 cents; its
  output is 8 to 12 cents.

What showing old scenes to Claude could save: the scene's 2 cents at most, and only when Claude answers with a
pointer to an old scene instead of writing one, which fits only the same question wanted the same way (section
4). What it adds: each scene shown is 700 to 900 tokens of input, written to the conversation's cache at $8 a
million, so 0.6 to 0.7 cents a scene in every chat. Three examples in a chat cost what one scene costs to write.

They cannot go into the system prompt instead: the cache is a prefix match, so a store of the learner's own
would give each learner, and each new scene, a prefix nobody else and no earlier chat shares [ref: "interpolating
session/user ID into system prompt: per-user prefix"]. Every chat would then pay the 32 cents. And a chat keeps
the system prompt it began with (the handoff, section 6).

On a plan there are no dollars: what counts is the weekly limit. How cached tokens count toward it is not
published [S], so list price stands in for it here.

## 3. Where the wait goes [log]

The first word came 26 to 64 s after the question, and thinking ran at about 100 tokens a second (4,128 tokens
in 40 s, 2,324 in 26 s, 6,168 in 64 s): the wait is the thinking. Nothing waits to be drawn: the engine plays
lines as they arrive, and the voice, the formulas and the covers are on disk. The one call made with quick
thinking ("Explain again") answered whole in 10 s.

So a kept scene shortens the wait only when no call is made at all.

## 4. How often would a kept scene be the one wanted? [log, my reading]

84 chats, 72 with an answer. **About 20 of the 72 ask what an earlier chat had already asked.** Fourteen of the
20 are from the project's first week, most of them the same day or the day after; since November there are
four, three of them within a day of the first asking and one two weeks later.

My reading of why they were asked again: the first answer had failed or had not landed, or the tutor had just
been changed and the same question was the way to see the change. In none of them was the old scene what was
wanted: it was there in the sidebar, and the question was typed anew. (An earlier audit: the user wrote in 3 of
70 chats on a second day.) A learner who asks again is saying the first explanation did not work. Playing it
again, or handing it to the tutor as the example to follow, is the wrong answer to that.

What an old scene is good for on a second asking is the opposite: "explain it another way than this", which
"Explain again" already does inside a lesson with the side explanations given before. Across chats that tells
the tutor the learner has asked before, which is memory, and the condition rules it out.

These are the developer's chats, a third of them from the week the engine changed daily. A friend's may repeat
more or less; nobody has counted.

The one kind of lesson likely to be wanted twice as it is: a card's side lesson on a tool ("The dot product"
under every lesson that leans on it). Too new to count: two `tool` lines in all the chats, no side lesson made.

## 5. "Only the scene, nothing remembered": can a scene carry nothing of the learner?

No. A scene is the learner's question (its title), their level (what was explained and what was taken as
known) and their taste (it was written under their note: one real lesson showed code because the note said
so). Half of it is sentences spoken to them. Shown to a fresh chat it says what this learner asked and how they
were taught, which is what "a chat starts clean" exists to keep out. That rule was written after the tutor had
twice said "you've met this" from less: one line of the note.

Take the title and the sentences out and what is left is the picture's moves. That is the toolbox: it exists,
it is about nobody, it is tested, and it is the same for every learner.

## 6. What others found

- **Models copy what they are shown, flaws included.** [own] `research_notes/Copying vs composing/`
  (2026-10-22): the scene writer reproduced an example's shape with its fault, and the project went to few,
  varied examples and moves named by their purpose. Outside: copy bias in in-context learning (Ali, Wolf,
  Titov, arXiv 2410.01288) [S]; Anthropic's own guidance asks for examples varied enough that no unintended
  pattern is picked up [S]. A store of one learner's lessons is the opposite of varied: the same subjects, the
  same taste.
- **A store of a model's own past work does raise success, when only what was verified goes in.** Voyager
  (arXiv 2305.16291): a skill enters the library only after a check confirms the task was done; without the
  check the agent found 73% fewer items [S]. Sarukkai, Xie, Fatahalian (NeurIPS 2025, arXiv 2505.00234):
  keeping successful runs as examples took ALFWorld from 73% to 89%, and choosing which entries prove useful
  took it further [S]. Both measure success on tasks with a pass or fail, not cost, and both depend on knowing
  which outputs were good. The tutor knows whether a scene is valid and uncrowded (`--check`), which most
  already are, and has no record of whether a lesson taught: "the checker's score is not the user's judgement".
- **Retrieved examples help a model write a rare language.** RAR (EMNLP 2024): 2.8 to 26% better than
  examples alone or grammar alone on Power Query M and OfficeScript [S]; a 2026 comparison calls the gains
  from prompting and retrieval "limited" on accuracy (arXiv 2603.16526) [S]. Dan's validity is not where
  lessons fail: 5 of 140 real answers had a refused line (the fine-tuning report).
- **Answering a new question with a stored answer to a similar one** (a semantic cache): 20 to 45% of
  questions hit in vendors' accounts of production, and false hits are the known weakness (54 in 250 questions
  that should have had none, for GPTCache in MeanCache's test, arXiv 2403.02694) [S]. Those are loads where
  many people ask the same thing. One learner seldom does, and wants something else when they do (section 4).
- **Anthropic's cache** [ref]: a prefix match; a read costs 0.05 of the input price on Opus 5.5, a write 1.25
  times it (five minutes) or twice (an hour); a read starts the timer again; past an hour, "re-warm on a
  schedule or accept the cold miss"; a request with `max_tokens: 0` warms a cache with no output (the API
  only: `claude -p` has no such request).
- **Explaining again**: nothing found that compares the same explanation given twice with another one [S].
  Several representations help only when the learner can map one onto the other (Ainsworth) [S].

## 7. The view

Not as asked. In order of weight:

1. **It would not cut the cost.** The scene is about 2 cents of an answer that costs 18 to 50. The money is
   in the prompt written to the cache at the start of a sitting and in the thinking, and neither gets smaller
   when the tutor is shown old scenes. Each scene shown adds input.
2. **It would not cut the wait.** The wait is thinking; drawing is immediate and everything that can be
   cached on disk already is.
3. **The condition cannot be met with the learner's own scenes.** A scene is information about the learner.
   The form of a scene that carries none is a toolbox move, which is how the tutor is already taught.
4. **The scene asked for twice is seldom the one wanted.** When it is, the Lessons page plays it for nothing.
5. **Shown as examples they would be copied**, and nothing says which of them were good.

What a store is good for, and where it already is or could be:

- **Playing a lesson again**: exists.
- **A tool's side lesson found again from any lesson**: the one new reuse worth building (the plan, step 1).
- **Finished lessons shipped with the app** for a new install: open already (the handoff, section 9,
  proposal 8).
- **The toolbox growing by the developer's hand**: a move that worked in a real lesson is written as a move,
  tested, and goes to every learner in the cached prompt. This is "learning from past scenes" with the learner
  taken out, and it is how the 35 moves got there.

## 8. The plan

Nothing here changes what the tutor's Claude is told about a learner.

1. **A card opens the side lesson its tool already has, from any lesson.** Today `cardLesson`
   (chat/cards.mjs) looks only among the side lessons of the same lesson. Looked for by the tool's name among
   all side lessons, a second "The dot product" card opens at once and costs nothing, where it would cost a
   whole answer (18 to 50 cents at list price, 45 s or more). The page and the server do the matching; Claude
   is not asked and not told. To settle in the design: the way back must lead to the lesson the card was
   clicked in this time (`from` becomes the latest visit); a side lesson is told which lesson it was opened
   from (`cardNote`) and may lean on it, so either that tie is dropped from the note or the tile says which
   lesson it was made for; the learner must still be able to have a fresh one. Test: the pure function and a
   run of the hidden app over the stand-in. Build it once real cards have been used for some weeks and tool
   names are seen to repeat as written ("The dot product" against "Dot products").
2. **Not now: "you have a lesson on this"** offered under the question box when a typed question matches a
   lesson. Cheap, and it leaks nothing, but section 4 says the old lesson is not what a second asking wants.
   Worth another look if friends ask the same thing twice and say so.
3. **If scenes are still to be shown to the tutor, the test comes first**, with its bar set now. Ten real
   questions, each asked twice: as today, and with two kept scenes of the same subject in the message, their
   titles and sentences taken out, marked as examples from other lessons. Measured: thinking tokens, output
   tokens, seconds to the first word, `--check`, any sentence that speaks of an earlier time ("as before",
   "again", "you've seen"), and how much of the example's picture comes back. To adopt: thinking shorter by a
   fifth or more, beyond the spread between runs (2.3 to 6.2 thousand tokens in the log, so one run each will
   not show it), no such sentence in any answer, no fewer clean checks. About twenty answers, $6 to $7 at list
   price. The expectation is that it fails the first bar.
4. **Where the cost really is, for the day a friend pays by key** (not for now: on a plan a five-part lesson
   is a small share of a week). The prompt's cold write: every ten thousand tokens taken out of the prompt
   save 8 cents at the start of each sitting, and a call an hour that keeps the cache alive costs under a cent
   (a read of 40 thousand tokens) against 32 cents for a cold start. The thinking: fixed at long by the user's
   decision, and a lower level for later parts would need its own measurement of how they teach.

## 9. Not known

- How the plan's weekly limit counts cache writes and reads.
- Whether examples in the message change how long the tutor thinks: not run (step 3).
- Whether a friend repeats questions more than the developer did.
- Whether tool names on cards repeat as written.
- Everything marked [S] was read as a search summary, not in full.

## Sources

- Anthropic's prompt-caching reference, as bundled with Claude Code's API skill (prices, lifetimes, prefix
  match, pre-warming).
- MeanCache, arXiv 2403.02694: https://arxiv.org/pdf/2403.02694
- Sarukkai, Xie, Fatahalian, "Self-Generated In-Context Examples Improve LLM Agents for Sequential
  Decision-Making Tasks", NeurIPS 2025: https://arxiv.org/abs/2505.00234
- Voyager, arXiv 2305.16291: https://arxiv.org/abs/2305.16291
- Ali, Wolf, Titov, "Mitigating Copy Bias in In-Context Learning through Neuron Pruning":
  https://arxiv.org/abs/2410.01288
- Anthropic, multishot prompting:
  https://platform.claude.com/docs/en/build-with-claude/prompt-engineering/multishot-prompting
- RAR, EMNLP 2024:
  https://www.microsoft.com/en-us/research/publication/rar-retrieval-augmented-retrieval-for-code-generation-in-low-resource-languages/
- "Exploring different approaches to customize language models for domain-specific text-to-code", arXiv
  2603.16526: https://arxiv.org/pdf/2603.16526
- A vendor-side account of semantic cache hit rates:
  https://dev.to/gauravdagde/llm-semantic-caching-the-95-hit-rate-myth-and-what-production-data-actually-shows-8ga
- Ainsworth on multiple representations: https://nottingham-repository.worktribe.com/OutputFile/1472944
- This project: `research_notes/Copying vs composing/`, `reports/Fine-tuning a model for Dan 2026-12-05.md`,
  `research_notes/one-app/token-tracking.md`.
