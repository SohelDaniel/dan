# History: how the tutor got here

The dated log of the project: what the user asked, what was found, built, measured, and dropped. The current map
(code, axioms, process, gotchas, open items) is `docs/HANDOFF.md`; read that first. Sections 1-9 below are the
first handoff (2026-10-20) and are partly out of date; the dated entries after it are the story since.

## 1. The project in one paragraph

A **live AI visual tutor in the spirit of 3Blue1Brown**. The learner types a question. Claude answers by
**speaking** (every `Say:` line goes to Inworld text-to-speech) while **drawing on a stage**: a C++20 + raylib 6
window running the `tutor` engine. Claude writes a small declarative markup (`mark`, `link`, `morph`, `focus`,
`Say:` with `|cue|` word markers, a camera, fields, formulas). The engine plays it **while Claude is still
writing**: lines stream in beat by beat. Claude never gives pixel coordinates. The engine lays everything out
and animates it. The chat server (`chat/server.mjs`) runs one persistent `claude -p` process per chat on the
user's Claude subscription and streams beats to the stage.

## 2. Where the user is now (important)

The user's latest message, verbatim in spirit: **"the layout and stuff still sucks… I feel like it was even
better before… you need to do some serious research."**

They floated two directions and asked for research on the technicalities:
1. **A small, very fast model that decides positions** (placement/orientation), instead of hand-written rules.
2. **A simple automatic slot layout driven by the script**: the canvas is divided by how many things there are
   ("one object → canvas split into four sections, up/down/left/right; two objects → four squares", and so on).
   In other words, deterministic grid/slot templates chosen by object count and role, rather than a
   constraint solver plus nudging.

Their frustration is about **visual quality as experienced in the live chat window**, not about test scores.
Our geometric checker says scenes are nearly overlap-free (golden 99.9/100), yet the user sees bad layouts.
**Lesson: the checker's score is not the user's judgement.** Look at real frames from real chats (see §6, audit),
and ask the user what specifically looks bad (crowding? things jumping around? poor composition? too small?
empty space?) before building.

Things to check about "it was better before":
- Recent layout changes are listed in §5 (camera, fields, pointer sides, block rows, edge-region reservation,
  label stickiness, link-label staggering). Any of these could have made live scenes look worse even while
  the checker improved. The commits are small, so `git bisect` with real chat replays is practical
  (`tools/audit-sessions.mjs` plus `--snapshot` frames).
- The graph layout reshuffles when links arrive. The "flow" fix keeps columns, but nodes still glide around.
- The prompt was rewritten (decide-first, show-what-you-say, idioms), and Claude now draws more labels,
  colours and pointers, so stages are denser.

## 3. How to run things

```
make                      # builds ./tutor (and manim_demo)
./tutor scripts/zoom.txt  # play a script (voice needs .inworld_key; --mute for none)
node chat/server.mjs      # the chat: browser console + stage window (restart it after prompt/engine changes)

./tutor F --check                     # decodable? lints (layout:, binding:, zero:, tex:, hook:) + layout score
./tutor F --readback                  # the model as markup
./tutor F --snapshot OUT --at 3,8,end # PNG frames (hidden window; fails if the Mac display is asleep)
./tutor F --layout-report -           # JSON: per-0.5s scores, worst moment + issues, label flips (which/when)

make test     # doctest: tests/test_place.cpp (placement module), tests/test_viz.cpp (viz maths + expr compiler)
make check    # --check over scripts/*.txt (prints ok/FAIL, never fails make)
make golden   # tests/golden.mjs: per-script layout score vs tests/golden/*.json (--save re-baselines)
make append   # tests/append.sh: streamed (chunked --stdin) playback == whole playback (69/69)
make bench    # placement timing

node tools/audit-sessions.mjs [--last 8] [--frames DIR]   # replay the user's real chats turn by turn (LOCAL ONLY)
node tools/eval/run.mjs --variant full --prompts prompts-types.json --out DIR   # Claude generates scenes
node tools/eval/judge.mjs --out DIR --variants full --rubric v2                  # Claude judges frames (1-5)
```

To make contact sheets: `montage a.png b.png -tile 2x -geometry 800x450+3+3 out.png` (ImageMagick is installed),
then Read the PNG. Never take full-screen screenshots: one once captured a private window. Use `--snapshot`.

## 4. Architecture (files that matter)

| file | what |
|---|---|
| `main.cpp` | CLI: play, `--check`, `--readback`, `--snapshot`, `--layout-report`, `--stdin` (live mode used by the chat), voice, `TUTOR_VOICE` |
| `markup/script.{hpp,cpp}` | the parser: verbs mark/link/group/morph/focus/indicate/hide/show/Say/wait/schema/title/scene/camera; `[id]` pointers in Say; a forgiving `mark a -> b` read as a link |
| `markup/engine.{hpp,cpp}` | the model and timeline: steps, cues (`@cue` lines fire on words), actives (morphs), history for trails, readback, lints, `analyze()` prescan, key sets `kPositional`/`kTextKeys` (an unknown STRING prop becomes a colour **category**, a classic pitfall) |
| `markup/layout.cpp` | **per-frame layout**: `computeRanges`; block band (tex/card/code/array/table stack at top, or flow in rows when crowded); schema layouts `layoutFree/Graph/Numberline/Axes/Timeline` (`layoutGraph` is the adapter to `place/flow`); `at=` pointers (free side) and `on=/in=/over=` attachments; easing of marks and link waypoints; `placeAllLabels` |
| `markup/placement.cpp` | the engine↔placer adapter: `picture()` (everything as ink for the checker), `layoutCheck`, `markLabels`, `placeAllLabels` (labels with springs, stickiness), link geometry (`linkGeometryAt`: routed links from `linkRoute_`, arcs, straight) |
| `markup/place/*` | **pure C++ placement module** (no raylib; unit-tested): `flow` (the layered graph layout: model-order cycle breaking, longest-path columns, barycentre insertion with a memo for stability, lanes from groups, label-sized gaps, `solve1d` heights, routed links with spread ports), `qp` (1-D least squares under separation, Dykstra), map-style label placer, exact checker (overlaps, links through boxes, links along links, composition fill/offset), critically damped spring |
| `markup/render.cpp` | drawing only (reads layout results); axes ticks; links; pointers; formulas (`drawTex` morph by glyph matching) |
| `markup/camera.cpp` | camera on axes/plane (zoom/on/fit/follow/reset), anchored and van Wijk zoom paths |
| `markup/fields.cpp` | field/slope/heat/contour/solution kinds |
| `markup/trails.cpp` | trails recomputed from recorded history (deterministic) |
| `markup/binding.cpp` | "words vs picture" checker (`binding:` lints, --check only) |
| `markup/viz/*` | pure maths: zoom path, dividing tick chain, marching squares, streamlines, colormaps, trail times |
| `markup/expr.{hpp,cpp}` | expression language + `compile()` to a stack program for fields |
| `markup/tts.*`, `markup/tex.*` | Inworld streaming TTS (default voice Brian); LaTeX via `tools/tex` (MathJax → paths) |
| `rm/raymanim.*` | drawing helpers (text, strokes, `strip()` tapered polylines, arrows, axes) |
| `chat/server.mjs` | chat server: fence parser (```plan / ```scene / ```memory), beats → stage, SSE transcript, interrupts, `<last_scene_issues>` from `--check` |
| `chat/prompt.md` | **the system prompt** (+ README "The language" section + `chat/exemplars/*.txt` appended) |
| `README.md` | the language reference. The part between "## The language" and "## The dictionary" is fed to Claude |
| `docs/plan-camera-fields-trails.md` | the research and plan for camera/fields/trails (with sources) |

**Layout pipeline per frame** (`Engine::layout`):
1. ranges;
2. blocks into a top band (or rows);
3. schema layout of bodies in the remaining stage;
4. `pos=`/`at=` pointers;
5. attachments (`on=`/`in=`/`over=`), placed like pointers;
6. easing of `pos` toward `tpos`;
7. `placeAllLabels`.

Draw only reads the results. The checker `picture()` sees the same boxes. The stage is `kStage {40,66,1200,494}`;
the subtitle zone is `{120,586,1040,100}`.

## 5. What was done (chronological, short)

**Before git** (summarised from the earlier session):
- engine, chat server, LaTeX, memory;
- streaming and a persistent Claude process;
- the "Jarvis" stage-as-medium mode;
- an eval harness;
- research on why AI layouts fail (LLM-chosen coordinates fail, solvers and relations work, exact checks beat
  vision judges, VLM layout score uncorrelated with geometric overlaps r≈0.05);
- the **placement engine plan** (kiwi + VPSC + map label placement + springs): milestones 1–7 implemented,
  `pos=` deprecated in favour of `region=`/`below=`/`near=`/`on=`.

**In git, 2026-10-19:**
- **Graph flow fix**: link-less graphs lay out in columns by category, not on a circle.
- **Voice**: default Brian; `TUTOR_VOICE`, `--voice`. Samples were rendered for the user to choose; no pick yet.
- **Camera / fields / trails** (research: van Wijk zoom, Laidlaw streamlines study, Jobard-Lefer, d3-contour,
  Crameri colormaps, manim internals): see `docs/plan-camera-fields-trails.md`.
- **Teaching overhaul** (research: Graesser question types, LearnLM, Study mode, Khanmigo, refutation texts,
  expertise reversal, Code2Video/TheoremExplainAgent/Paper2Video). It changed:
  - `chat/prompt.md`: decide first (question type, level, shape, frame, claims to show, ending), conditional
    moves, no ritual "Your turn", a "show what you say" claim→encoding table, visual idioms;
  - exemplars: varied endings, `# ask:` headers, plus a quick-fact example;
  - engine: link `label=` + value, link `color=`, `[id]` pointers, array `colors=[…]`, span pointers `at=a[1:3]`;
  - the binding checker.
- **Eval results** (12 question types, 2 runs each, v2 judge, 1–5):

  | | Before | After |
  |---|---|---|
  | fit | 3.67 | 4.08 |
  | natural | 2.75 | 3.96 |
  | picture | 3.17 | 3.55 |
  | layout | 2.67 | 3.42 |
  | teaching | 3.42 | 3.75 |
  | binding | 3.0 | 3.17 |

  The judge's noise is about ±0.15.
- **Glitch fixes from real chats**:
  - pointers take a free side;
  - hidden blocks take no room; crowded bands flow in rows (chosen up front);
  - `hide` fades formulas;
  - label stickiness limited to passing lines;
  - tangent labels stay near their point;
  - no duplicate slope labels;
  - edge regions reserved;
  - link labels staggered.

  The audit improved from 298/632 bad sampled moments to 5/632. **The user still says layout sucks.**

**Engine bugs found and fixed along the way**:
- `m=` was treated as a matrix everywhere (energy formula showed "E = ?");
- the "opacity 0.12" link label;
- re-marks overlapping in instant mode;
- fixed items separated by the solver (axis bands crossing at a centred origin);
- raylib `CheckCollisionLines` writes to its output pointer even when given null (it crashed).

## 6. Tools you will want first

- `tools/audit-sessions.mjs`: replays `chat/sessions/*/turns/*.txt` cumulatively and reports per turn: worst,
  mean, bad samples, label flips, top issue. `--frames DIR` snapshots the worst moments. **Sessions are the
  user's private data: never commit them, never delete them** (an earlier mistake deleted `chat/memory/learner.md`;
  it was restored).
- `--layout-report -` JSON now includes `worstIssues` and `flips` (which label, when).
- Eval harness under `tools/eval/` (question-type set `prompts-types.json`; v2 judge rubric with fit/binding/
  natural/picture/layout/accuracy/teaching). Judges are noisy, so run twice.

## 7. Suggested next step (for the layout complaint)

1. **Ask the user** to show 2–3 frames that look bad and say what's wrong in each. Run the audit with `--frames`
   on their latest sessions and look at the frames yourself, not just at scores. Compare against an older commit
   (e.g. `8407f0c` or `a1615e3`) by building it in a `git worktree` and rendering the same chat. That tells you
   whether "it was better before" is real, and which change caused it.
2. **Research the user's two ideas** properly (they asked for it), and present options with evidence before
   coding:
   - **Slot/grid layout by object count and role**: presentation-template literature (PowerPoint/Keynote
     layouts, the "rule of thirds", Swiss grid systems), automatic slide layout (e.g. DesignScape, layout GANs,
     LayoutGPT), Code2Video's 6×6 anchor grid (which beat free placement in their ablation), and manim's
     `arrange`/`next_to` conventions. A deterministic "composition template chooser" (1 thing: centre;
     2: left/right; 3: triangle or row; 4: 2×2; plus a dedicated band for formulas and subtitles) is simple and
     predictable. It may beat solver nudging for the user's taste.
   - **Small fast placement model**: e.g. a distilled layout model, or an LLM pass (Haiku) that picks slots
     (not pixels) from a fixed vocabulary of anchors. Cost: latency on a live stream. Research says LLMs are bad
     at coordinates but fine at choosing named slots.
3. Whatever is chosen: keep Claude out of pixels, keep `--check`/golden/append green, and judge by **frames of
   real chats** with the user.

## 8. User preferences and rules

- They share API keys deliberately (Inworld key in `.inworld_key`). Use them, no warnings.
- They want: deep research (papers, docs, real code, other fields), a plan, then build, **test and iterate**, and
  **commit progress in git** (repo at this folder; `.gitignore` excludes the key, sessions, memory, caches).
- Plain, direct answers. Admit what's wrong. Don't oversell scores. They judge by what they see.
- Don't delete or overwrite user data (chat sessions, `chat/memory/learner.md`) without checking.
- Never full-screen capture; use `--snapshot`.
- Commits end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Restart `node chat/server.mjs` after engine or prompt changes. It relaunches the stage.

## 8b. 2026-10-20 (later): position comes from structure

The user's frame of a "dense vs transformer" chat (boxes on boxes, an arrow through a box, three arrows on one
line) traced to two layout systems owning halves of one scene: `region=`/`right-of=` took nodes out of the graph
layout and a kiwi solver squeezed them back in. Research (dot, ELK model order, Bluefish's one-owner rule,
Penrose, Mermaid/D2 issues; Code2Video, ALGOGEN; engraving, chemistry depiction, metro maps, film continuity)
and the project's founding rule agreed: position is a channel of the dictionary, derived from structure.
- Placement words (`region below above left-of right-of near align pos`) are **retired** (user's decision):
  ignored with a lint. `at=` and `on=/in=/over=` remain. kiwi, the 2-D separator, regions and skyline are gone.
- The graph schema is one layered flow (`markup/place/flow.cpp`, unit-tested): links make columns, declaration
  order is order, groups are lanes with stages aligned, links routed through gaps with fanned ports.
- `tools/compare-commit.sh` and `audit --sheet`: "it was better before" did not hold up against `8407f0c`.
- Snapshots segfault when the display sleeps: run `caffeinate -u -d -t 900 &` first.
- Known: boxes can overlap for ~0.5 s while gliding when a new column forms (newcomers snap, old ones ease).

## 8c. 2026-10-20 (evening): 2D made solid before 3D

Measured with `tools/eval/prompts-broad.json` (44 questions, every subject and question type) plus frames read by eye,
an engine audit and research (3b1b's code, Mayer, Ainsworth, Cheng, Tversky, Code2Video). Done, each committed:
- Robustness: whole Unicode blocks in the font; focus ends with its sentence; explicit shared `color=` is a relation;
  self-loops; real formula sizes in headless checks; snapshots wake the display; quotes keep commas in lists.
- Stability: boxes make a graph from the first one; the band eases and new blocks wait for room; ghosts keep their slot;
  subtitles page in two lines; bar scales ease by time.
- Fit: a scene that outgrows the stage is drawn smaller (`stageRect/toStage/fitStage`, `BeginMode2D` in `draw()`,
  never below 0.6, only shrinks within a scene, not on axes). Box names wrap.
- Vocabulary: annotations (`brace enclose underline cross check`, `of=f[part]` for `\textcolor{part}` glyphs,
  annotate.cpp); views (named `schema` lines side by side, `schemaOf`); derivations (aligned, new glyphs lit);
  grids (`array cols=`, `M[r][c]`, `M[r][:]`); area diagrams (`area parts= by=`, area.cpp); histograms
  (`numberline bin=`); trees top-down (when branching is what the graph does); `schema sequence`.
- Prompt: declare the schema first, numbers shown as spoken, physical systems drawn as their parts (heart exemplar),
  no ritual cards.
- Broad eval (judge, 1-5): picture 3.34 -> 3.64, layout 3.41 -> 3.52, fit 3.91 -> 4.05; cards 28/44 -> 0/44.
  Binding (numbers spoken but not shown) stays the weakest at ~3.1: the next prompt/lint target.

## 8d. 2026-10-20 (night): the 2D must-do list

Each committed, regressions (test, check, append, golden) green after each:
- 3b1b's measured habits (`docs/3b1b-habits.md`): 1 s entrances staggered 0.15 s; a clutter note above 8 things;
  a scene's name opens as a 62 px headline on the empty stage and goes to the corner when content arrives.
  Axis numbers were already 15-16 px; boxes already rise 10 px; formulas write glyph by glyph (no further rise-in).
- Annotations try their placements and keep the one sitting on the least; a group encloses its return arcs; link
  labels may sit on their own link, keep off group outlines and out of groups that don't hold both ends.
- Cue pre-flight: an `@score` line whose sentence never speaks `|score|` glues to the word it names ("scores").
  First parser unit tests: `tests/test_script.cpp`.
- Claude sees its frame: verified in a real session (the second message carries `frame: true` and the image).
- Server: the after-turn check and readback run in the background (no `spawnSync`). Frames cost 0.1-2 ms, so the
  engine needs no speed work yet.
- `set=learner` params get a slider under the stage (`markup/controls.cpp`); a drag reports `@ev set k v`, the
  server folds it into the stage text and sends `<learner_set>`. Simulated drags verified; a real mouse drag on a
  Retina window has not been tried yet.

Latency, measured (2026-10-21, probe and A/B evals on the 44 broad questions):
- Most of the ~9 s is Claude *thinking* before its first word (5-14 s in real chats; Haiku and Sonnet decide this
  themselves, `MAX_THINKING_TOKENS=0` doesn't stop them). A prompt line "don't deliberate" stops Sonnet thinking
  (first sentence ~4 s instead of ~7.5 s) but costs accuracy 3.70 -> 3.34, teaching 3.68 -> 3.41, binding
  3.18 -> 2.80. Rejected: the thinking is what makes answers right.
- Dropping the ```plan block saves ~1.5 s at equal judge scores but raises spoken-but-not-shown lints 41 -> 54.
  Kept.
- Done instead: the voice for each Say starts synthesising as soon as it is written (`#!voice`), the server's
  check runs in the background, Claude's process is warm when a chat opens.

Code health: engine unit tests (`tests/test_engine.cpp`); `parseLine`, `placeAllLabels` and `layout` split,
verified identical against the previous binary.

Next: 3D, then the taste scorer (3b1b priors, an AI judge, a few clicks from the user).

## 8e. 2026-10-22: spoken but not shown

The user picked "the tutor says things it never shows" (binding) as the top problem. The research, plan and every
experiment are in `reports/Fixing spoken but not shown.md` and `research_notes/Spoken but not shown/`.

**The measure.** `tools/eval/sentences.mjs` takes a frame at the end of every Say, and a judge marks each sentence's
claim as shown, partly shown or not. The scene judge sees 3 frames and can't tell. Baseline: 50% / 53% fully shown
(two runs); numbers are 53% of claims.

**Tested and rejected:**
- *A second model editing each beat before it plays.* It bound more (63%), but layout fell −0.44 and accuracy also
  dropped: additions made after the composition don't fit it.
- *A storyboard in the plan.* 55–60%, but it costs +1.4 to 2.6 s before the first word, and the gain is near chance.

**Built: `{expr}` in Say** (axiom-safe):
- What it does:
  - speaks a stage value as the word is reached, after the lines cued on that word; a morph counts at its end value;
  - pulses the thing;
  - `{a[3]}` / `{M[r][c]}` speak a cell's item.
- The live engine keeps an instant **shadow** engine (`EngineOptions::shadow`: no layout, no TeX, silent), fed the
  same text, so values are known before the voice is requested.
- `#!voice` prefetch skips Says with refs; they're requested when the beat arrives.
- The learner's slider release updates the shadow.
- The binding checker reads the spoken text, so a value read off the stage but not readable on it is still flagged.
- Readback is unchanged, which is tested; so is streamed playback against whole playback.
- Gotcha: after `git stash pop`, `make` may not rebuild (same-second mtimes). `touch` the sources first.

## 8f. 2026-10-22 (evening): visual moves mined from 3Blue1Brown

`chat/idioms.md` holds 50 short idioms in our markup, covering 32 kinds of visual move. The chat server and
`tools/eval/run.mjs` append it after the worked examples; `--no-idioms` leaves it out. Each idiom is also in
`chat/idioms/`, which `make check` covers.

How they were made: `tools/mine/` (its README is the datasheet).
1. 3Blue1Brown's step comments, filtered.
2. A taxonomy proposed by Claude, then hand-edited.
3. Labels from Sonnet and Opus; only blocks both agree on are used (κ 0.63).
4. k-center selection.
5. Translation with engine-checked repair.
6. A pass/fail vision judge: 102 of 180 passed.
7. One per kind first.

The pre-registered A/B test (`reports/Idioms A-B preregistration.md`):
- claims fully shown went from 55.3% to 59.4% (+4.2 points, 95% CI +0.2 to +8.2), just short of the +5 bar set beforehand;
- no cost to layout, accuracy, teaching or latency (+0.6 s);
- the user tried it live and found it "way better", so it was adopted.

Also new:
- **Symbol rule:** the binding checker flags a symbol said as a name (f, P, α) that nothing on stage carries. The prompt asks for `label="f(x, y) = …"`, and `label=` on a field is its legend.
- **Cache guard:** `tools/mine` never caches a failed or limit-hit model call. The eval scripts don't check for this, so scan their outputs for "session limit" before trusting a run.
- Idioms cut after review (`tools/mine/rejected.txt`; assemble fills from the next passing candidate):
  - "Park it aside": hand-positions a box on an invisible plane;
  - "Let time pass": a bar for a process;
  - "Dim the claim aside": built on a card.

  "Slide a value, watch followers" was kept: its mid frames show the live formula.

**Pointing ahead** (binding.cpp, `startSay` instant loop):
- As each word is reached, the shadow finds the one visible thing that shows a number or name said aloud: an array cell, a label, a value, a link, else a formula. That word gets a pointer (`@pt:`), which the live engine applies (`applyPointers`) to Says that haven't started.
- Several matches, or none: nothing happens. Small counts of things ("two groups"), ordinals ("step two") and code blocks are skipped.
- Measured on 176 generated scenes:
  - Claude pointed at 3% of the spoken numbers and names that were on stage;
  - with pointing ahead, 76% are pointed at;
  - about 90% of 30 audited pointers were right (77% before the count and ordinal rules).
- `--check` prints a `pointing:` line; `TUTOR_DUMP_POINT=1` lists every pointer.
- The number reader is shared with the checker and now reads "seven hundred eighty-four", "ninety-nine thousand nine hundred", "zero point one four" and "twenty one".

**Voice quality** (Inworld docs, 2026; `markup/tts.*`):
- **48 kHz:** the model's native rate. Measured: real energy above 12 kHz, −56 dB against −91 dB at 24 kHz. The audio buffer was doubled, so timing is unchanged.
- **Text normalization:** `applyTextNormalization` ON.
- **Denoising:** `enhanceGeneration`.
- **Sentence context:** `synthesisContext`, the 2 previous sentences, so each sentence continues the explanation rather than starting cold.
  - A Say prefetched by the server comes before the beat ahead of it, so the engine keeps `prefetched_` to ask with the same context its beat will.
  - A test checks they match, or the early audio would be wasted.
- **Cache:** the key now includes every setting.
- **Voice choice:** samples of 9 candidate voices plus Brian step by step are in `.tutor_cache/voice-samples/`. The user picks with `--voice <id>`. `GET /voices/v1/voices` lists 166 English system voices.

Wanted later (the user's idea): pause the lesson and ask about what is on screen. A second tab explains the current frame,
and the lesson resumes where it paused.

## 8g. 2026-10-22 (late): docs-first prompt, python blocks, pause and ask

- **Prompt:**
  - `chat/system-prompt.mjs` builds it for both the server and the eval;
  - `chat/toolbox.md` holds 27 moves, each a complete scene checked by `tests/toolbox.mjs`;
  - `chat/examples/` holds 4 annotated scenes;
  - there's a plan-in-thinking step.
  - The 9 old exemplars stay as regression scenes, and the mined idioms are no longer in the prompt.
  - Measured neutral on 60 new topics (`reports/Copying vs composing.md`); adopted for structure.
- **Python blocks** (`chat/compute.mjs`, `tests/compute.mjs`): sandboxed (`sandbox-exec`: no network, no home folder, no other programs, CPU and time limits), with data written into the scene lines before the engine sees them, so the axioms hold.
  - `each` makes lines; a cue or `with` prefix carries through; loop arithmetic is computed.
  - Generated marks share a category and carry no automatic names.
  - The eval runs blocks the same way (`expandReply`).
  - `tools/eval/prompts-compute.json` is the check set: 7–8 of 10 lessons use Python, with no syntax errors.
- **Pause and ask** (`chat/explain.mjs`; `#!pause`, `#!capture`, `--window-pos` in `main.cpp`): `?…` on the paused stage or in the browser.
  1. The stage captures the frame and the scene as of the playhead.
  2. A fork of the lesson session answers.
  3. A second window plays the answer.
  4. The lesson hears about it next turn.

  Tested end to end: about 9 s.
- **Tested and not adopted:**
  - gated per-beat repair: +0.8 points;
  - training a local model: Qwen3 8B's best of 4 is far below Claude's first try.

## 8h. 2026-10-23: overlap needs a relation

A pause-and-ask answer drew a matrix over a plane view, row names over the wrong rows and a ghost cross over the
corrected formula. Research (Mackinlay's expressiveness, Engelhardt's syntax of graphics, Marks & Reiter on false
implicatures, TeX boxes, map labelling) says the same thing: touching is read as a relation, so two things may share
ink only when the script relates them. `reports/Overlap needs a relation.md` has the sources and the numbers.

- **The checker sees views** (`picture()`, `addFrames`, `regionOf`): each view's plot area, tick numbers, title and
  dividing line are ink, and every ink belongs to a region (the band, or a view). A frame is ground only for its own
  region's things (`place::check`, `Ink::Frame`). The screenshot's scene scored 79/100 with the blind checker, 10
  with the one that sees views, and 97 after the fixes below.
- **The band never spills onto a plot** (`layoutBand`, `bandFit`, `bandNeed_`): above a plot the band is capped at 60%
  and the whole stage is drawn smaller instead (uniformly, so scales and baselines hold). The band's need only grows
  within a scene; letting it shrink made blocks re-wrap between rows and column every frame.
- **A note's name stays off the rest of a formula it names a part of** (`annotationHost`, `partLabelSide`): an enclose
  of a row is named above the formula for upper rows, below for lower ones, and the band keeps that room. Arrays
  are left as they were: their cell notes are named off the strip already.
- **A hidden note leaves no ghost** (`opacityOf`): hide fades a brace, enclose, cross, … to nothing; the readback
  keeps `opacity=0.12`, so decodability is unchanged.
- **A graph leaves room for a named brace on a column** (`layoutGraph`), on the side away from its links.
- Measured on 309 recorded lessons (`--layout-report`, worst moment): neutral overall (92.2 to 92.3), because
  two views and row notes are rare there; the screenshot's scene went from 10 to 97. Golden layouts unchanged.
  Not fixed: names crossing shapes' outlines in geometry and plots (the largest class, about 110 lessons; making a
  crossing cost more did nothing), and overlaps that last only during a transition.

## 8i. 2026-10-23: 3D (schema space)

Plan: `docs/plan-3d.md`. Research: `research_notes/3D/explainers.md`. The code is in `markup/space.cpp` and `markup/viz/space.*`.
- **How it is drawn.** One CPU projection (orbit camera, z up, narrow perspective, fitted to the cylinder the box sweeps
  as it turns), drawn as 2D strokes and triangles sorted by depth. So labels, the placer, the checker, readback and
  `--check` all work on projected positions; GPU 3D was rejected (it breaks snapshots and headless runs).
- **Kinds:** dot (`drop=true`), vector (dz), line/arrow, path (xt yt zt), surface (fn=, or u,v), sphere, plane, polygon
  faces, grid (3x3), field (vx vy vz).
- **Camera:** in words (view= orbit= tilt= spin zoom= on= reset).
- **Parity:** everything 2D has (trails, notes, pointers, send, focus, `{expr}`); a ghost pass so things behind
  surfaces still show.
- **Lints:** a thing leaving the box; a surface with a camera that never moves; binding (heights must be labelled).
- **Eval** (`tools/eval/prompts-3d.json`: 24 spatial questions, 12 that only tempt 3D; Opus high; judge v2 and sentences):
  - choice right 34/36 (before 12/36; flat questions stayed flat 12/12);
  - on the 3D questions: picture 2.88 to 3.46, accuracy 3.12 to 3.54, teaching 3.12 to 3.58, layout 2.62 to 2.83;
  - flat questions unchanged or a little better;
  - claims shown 62% vs 60% (noise).
- **Next:** the judge's main complaint is a small, crowded 3D view when formulas stack above it (a band that
  gives a space view more room, or formulas beside it), and tangent planes drawn as large clipped polygons
  (a local patch would read better).

## 9. Known loose ends

- A loophole in "position comes from structure": `schema plane … axes=false` used as a free canvas to place boxes by
  coordinates (seen in a mined idiom, now cut). A lint could flag boxes/rects on an axis-less plane that aren't a
  physical arrangement.

- Voice: the user hasn't picked a voice from the samples (Brian is the default).
- The camera only works on axes/plane; there's no pan for long arrays or timelines.
- Contour labels and field legends are not in the layout checker.
- The binding checker teaches only the next turn. A scene plays while it's being written, so it can't be fixed
  before it is shown.
- `scripts/*.readback` files are generated junk; they could be removed and gitignored.
- The graph re-layout glides nodes when links arrive. Transient crossings remain for about a second.

## 2026-10-23: the `tutor` command, a voice picker, the handoff as a map

The user will use the tutor daily and come back to Claude with what they don't like.
- `bin/tutor`, linked from `~/bin/tutor`: `tutor` opens it (rebuilding the engine if needed), `tutor new`,
  `tutor claude` (the tutor in the background plus Claude Code in the repo with `--dangerously-skip-permissions`),
  `tutor restart | stop | log`.
- The browser picks the voice (the server lists Inworld's English voices, `GET /tts/v1/voices`, once per run) and
  the speed; the stage restarts on the current scene. Model, thinking, voice and speed persist in
  `chat/settings.json` (gitignored); flags win.
- `docs/HANDOFF.md` is now a map of the current state; the old chronological handoff became this file.
  `CLAUDE.md` loads the map and asks each session to update it with every commit.

## 8j. 2026-10-23: pacing after an algebra step (research and plan only, no code)

The user: after an algebraic step the tutor should pause a moment and say it again so it lands, the way 3Blue1Brown
and Professor Leonard do, but not after every step. Asked for the regressions, the audit, research and a plan.

Regressions: test, check, golden green; **`make append` fails on two 3D scripts** (space-saddle in chunks of 2,
space-downhill in chunks of 2, 3, 5; 152 identical, 4 different), reproducible on a clean tree, not touched here.
Audit of the last 8 chats: worst 75.1 (code over a formula, 20261022-211954), the rest 82–100.

Found: a `Say` blocks until its audio ends, an uncued morph blocks until it lands, and the next `Say` starts at
once: 0 s at rest with the finished formula. `wait Ns` exists, is blocking and decodable, and Claude has never
written one (0 in 59 turns); the prompt only says "Don't use `pause`". In the real chats 108 of 495 sentences
change a formula; 42% are followed by another formula sentence, 70% by a sentence that moves on; the rationals
chat has two sentences with three formula changes each.

3Blue1Brown measured: one transform per play 73% of the time, a 1 s wait after 66%; captions: 205 wpm, median
gap 0.62 s, 21% of gaps ≥ 1 s, 6% ≥ 2 s, 3% ≥ 3 s, the long holds after statements of a result; restates with
"in other words" and a new framing, never the same words. Research: system-paced 2 s pauses at segment
boundaries help novices and cost experts nothing (Spanjers 2010); time added at the end does not (Hasler 2007);
label the subgoal (Catrambone); a tutor repeating itself verbatim does not help, prompting or re-framing does
(Chi 2001). Write-up with sources: `research_notes/Pacing/`.

Plan proposed (awaiting the user's yes): one formula change per sentence and an automatic 1 s rest after a formula
sentence (engine); a digest sentence that reads the result off the stage in other words plus `wait 2s` after a
subgoal step, a prompt or re-framing plus `wait 3s` after the crux, none at `expert` (prompt + toolbox); a gap
metric from the engine's say/end events, a `prompts-algebra` set, pre-registered bar. No axiom bent.

## 8k. 2026-10-23 (later): the beat after an algebra step, built; the language named Dan

The user said yes to the plan (8j) and asked for the markup to have a name and its own extension.

**Built.** Engine: after a sentence whose beat created or changed a formula, a 1 s rest with nothing moving before
the next sentence (`kRest`, `quiet_`, `restDue_`); an explicit `wait` counts toward it; the subtitle stays up
through a rest or a wait; a `timeline` log (say start, say end, formula settled) in `--layout-report`; `indicate
f[part]` names a part for the `\textcolor` lint (the digest's pointers tripped it: 16/40 check failures, now
the baseline's 3/20). Prompt: "Pacing a derivation" (one step per sentence, digest + `wait 2s` after a subgoal
step, question or re-framing + `wait 3s` after the crux, none at expert, label routine steps), a `beats:` plan
line, `wait` allowed only as that beat. Toolbox: "A derivation that grows, with a beat after the step that
matters". Tests: the rest (three cases plus the wait), the lint; toolbox 31/31.

**Measured** (`tools/eval/pacing.mjs`, `prompts-algebra.json`, two runs each, opus xhigh; table in
`research_notes/Pacing/`): changes per formula sentence 1.18-1.23 -> 1.00-1.05 (2+ in a sentence 15-21% -> 0-4%);
rest after a formula sentence median 0.02 -> 1.02 s (>= 0.8 s: 1-2% -> 98-100%); gaps >= 2 s 0-1.8% -> 14-16%
(above the 4-10% bar: 1.7 beats per 12-sentence answer); judge's teaching 4.05 -> 3.88 (noise ±0.15), binding
lints 18 -> 28-30 per 20 scenes; check-ok equal after the lint fix. Golden: the old placer caught a transient
overlap on space-determinant once the timing shifted; re-baselined. `make append` still fails on the two 3D
scripts from before.

**Dropped / not done:** a structural word (`beat`) instead of seconds, until the seconds version is watched; a
judge criterion for pacing (the judge can't see time); an editor grammar for `.dan`.

**Dan.** The markup is called Dan; files end in `.dan` (scripts, examples, exemplars, idioms renamed; new chats
and library saves write `.dan`, older `.txt` chats still open; golden baselines re-keyed).

## 8l. 2026-10-24: `tutor write`, a playground for the language

The user wanted to write `.dan` by hand and see it appear live, to learn the language by doing. Built
`tools/write.mjs` + `tools/write.html` (`tutor write [file]`, port 4748): an editor in the browser with Dan
highlighting, a line gutter, an examples menu (scripts, worked examples, every toolbox move), replay / skip / send
buttons, and a side panel with the engine's check (lints, layout score, decodable) and the readback, refreshed
600 ms after typing stops. The stage is `tutor --stdin` (muted unless `--voice`): whole lines typed at the end
are appended and play live; an edit earlier in the file writes the unchanged prefix to a hidden file, `#!load`s
it, `#!interrupt`s (instant to that state) and appends the rest, so the changed part animates from the right
state. The line being typed waits for its newline (Cmd+Enter sends it). Exercised through the API: append,
partial line, forced partial, earlier edit, load, skip, replay, SSE events. No engine change. Also written, not
committed: a personal HTML map of the architecture and the language for the user (on their Desktop).

## 8m. 2026-10-24: the axiom audit, and the fixes that make a difference

The user asked for a session to "get to the bottom of everything": verify the markup against the axioms. Findings
from their hands-on questions went into session notes; then eight auditors (one per axiom, the position rule, and
the language against nine research-backed principles for AI-written markup) each read the code read-only and
wrote reproducers; every violation was re-run before it was believed. 22 verified violations; 11 design decisions.
For each decision an engineer implemented and tested a solution in its own worktree; for D9 an independent twin
did the same and the better one (B) was picked. The twins for the rest were stopped to save the weekly limit.

Merged today, each with a test that fails on the old engine and every regression green:
- Scales see computed values (prescan by evaluation; live widening at a sentence start, eased, linted). D5.
- A thing rides a curve: `dot on=f x=2`, `on=S x= y=`, `on=orbit t=`; the derivative example uses it. D1.
- A cue line written one beat early waits for its word; it ran at the end of the previous sentence (a real
  "dead end" cross 5.9 s early). Two toolbox moves taught the bug; fixed with six scripts.
- A curve morphed to another function blends instead of vanishing (a real Fourier lesson lost its curve).
- Every re-mark eases (expressions, links, groups) through one updateProps().
- Uncategorised data on one plot shares one ink (a dice histogram was confetti). D4.
- `path from=a to=b` is read as the link it means. D9 (engineer B).
- A second kind word is a category, a stray duration is dropped (both with notes); a shape the schema can't draw
  is a `draw:` axiom warning.
Measured: golden unchanged except one legacy-placer transient (re-baselined, cue timing); append the 4 known
space-* comment differences; 1 of 35 real lessons gains a note (a line that used to be lost now draws).
Left: the patches listed in HANDOFF §9; the audit's tier-2..4 list (colour clashes, readback carrying scales and
views, \val{} jiggle, focus clearing on idle, label hysteresis, checker false alarms).

## 8n. 2026-10-24 to 10-26: the rest of the audit session, attachments, video

After the fixes in 8m the user asked for two features, then closed the session.
- **Images and PDFs in the chat** (065d0de): paste, drag-and-drop or 📎 in the browser; photos scaled to 1600 px;
  kept in the chat's `attachments/` and sent to Claude as image/document blocks (claude -p stream-json accepts
  `document` blocks with a base64 PDF; checked first). Tested end to end on a headless server: Claude named a word
  inside an attached PDF and described an attached plot.
- **Save video** (16ecfcb): a header button records the whole lesson (all turns) as an mp4 with the narration into
  `~/Movies/Tutor`. `--record` now renders in a hidden window, unpaced, without the key hints, progress bar or
  dictionary caption. A 35 s lesson renders in 6 s (voice from the disk cache), h264 + aac.
- **The audit's material** was copied from the session scratchpad into `reports/Axiom audit 2026-10-24/` (merged
  findings, session notes, the eight audits, the principles, the enforcement map, and the seven unmerged decision
  patches with their engineers' notes and a status table). Process notes and the usage-limit lesson are in its README.
Earlier in the same session (8j-8l): pacing after algebra steps, the language named Dan (`.dan`), `tutor write`,
and a personal HTML guide to the architecture on the user's Desktop (`~/Desktop/dan-guide.html`, not in the repo).
Left: see HANDOFF §9 "Finish the axiom audit".

## 8o. 2026-10-27: lecture mode

The user asked for a second mode: give it files (PDF, JSON, markdown, anything) and it prepares a lecture of 30
minutes or more, scaled to the material, split into parts, built step by step with as much time as it needs, played
in the stage window (not an mp4) so they can pause and ask. Mid-session they added: notes to follow on paper
(markdown with mermaid and proper LaTeX, questions), exported to PDF by a program.
Decided with the user: a question is answered **on the stage** (an aside, then back to the moment), each part ends
with a **short check**, building is **quality first**.
- Research (`research_notes/Lecture mode/`): long generated lessons work as planner -> coder -> a critic that looks
  at frames (Code2Video; TheoremExplainAgent's videos mostly had layout problems without one; PresentAgent);
  segments of a few minutes (Mayer's segmenting; engagement falls past ~6 min, Guo et al. 2014), names first
  (pretraining, median d = 0.75), a test between segments halves mind wandering (Szpunar et al. 2013).
- Built: `chat/ingest.mjs` (the chat now takes text files too: they were dropped silently); `tools/notes/
  notes-pdf.mjs` (Chrome prints; tested with a broken diagram reported, not dropped); `chat/lecture/` (plan, build
  loop, package, notes, player, CLI, browser page); engine: `seekStep`/`seekPart`/`backSentence` (fast-forward by
  the instant mode interrupt() uses, so the picture is the script's own), keys `←` and `shift ←/→`, a part caption,
  `#!load F LINE`, `#!seek`, `step.txt` in captures, events `part`/`seek`/`waiting`, `--prepare-voice`.
- Changed from the plan: no new `check` verb. A part ends with its question and the existing `pause`; the player
  knows each check (question, answer, why) from the outline. The language did not change.
- Measured on the Transformer paper (15 p, 20 min asked): the plan took 180 s (70K in, 18K out) and was good
  (8 parts, a bible with exact toy numbers; it found the paper's own 41.8 vs 41.0 BLEU contradiction). Part 1:
  lints 8 -> 2 -> 1 -> 0 in three fix rounds (~1 min each, resumed sessions); reviewer 3, 3, 3 over two rewrites
  (each fixed some problems and made others); kept v4; 16 min, ~785K input (540K cached), ~90K output. Its
  reviews were specific and mostly right (smeared send copies, faint roadmap, 0-based slots for "the third word").
  Two were about our setup: the window's chrome in snapshots (the prompt now says to ignore it) and made-up
  illustrative numbers (the part prompt now says to label them).
- Regressions: make test (51 engine cases, 2 new), check 124 ok, golden all same, append the 4 known space-*
  differences, toolbox/compute ok, tests/lecture.mjs 13 ok, tests/notes.mjs 6 ok.
Left: the user decides on parts 2-8 after seeing part 1; asides and checks are untested with a person (HANDOFF §9).

### 8o, continued: 2026-10-28, the first whole lecture
The user watched part 1's frames and said go on, with thinking "longer" (xhigh). Parts 2-8 built from 02:23 to
06:05 (3 h 42 min for 7 parts: 27-37 min each), then voice and a 33-page notes PDF (8.6K words, 9 mermaid
diagrams, no print problems). Lecture: 35 min of narration against 20 asked (every part ran longer than its
plan). Reviewer on the kept versions: 3, 4, 3, 4, 4, 3, 3, 3. Pattern: the first clean draft scores 3, the first
rewrite 3, the second rewrite 4 in three parts of seven; the best version is kept, so a failed rewrite costs only
time. Found and fixed: `--layout-report` printed `nan` for an empty stage, which broke the builder's reading of
part 6's reports (four of its six versions evaluated blind, one scored 1/5 for "no narration"); the engine now
prints 0 and the builder tolerates nan. The summary showed the last attempt's score instead of the kept version's
(fixed). Cost of the whole lecture from the session logs: see the commit message.

## 8p. 2026-10-28: the tutor from any Claude chat (MCP)

The user asked what the easiest interface is: they chat with Claude in Claude Code, the desktop app and the
browser, and want to say "use the engine" without pasting the conversation. Research: MCP servers give tools to
Claude Code and the desktop app (local stdio); skills teach Claude when to use them (Claude Code only); plugins
only bundle; claude.ai in the browser can't reach a local program. Built `chat/mcp/server.mjs` (SDK 1.32): eight
tools over the running tutor's HTTP API; the chat's Claude writes a brief (the conversation in the learner's words)
and the tutor's own Claude writes the scene, so the prompt, examples and checker are inherited without loading
them into the chat. `/api/send` takes `handoff: true` (a note tells the tutor where the brief came from). Found
in testing: MCP clients time a call out at 60 s, so `show` returns at the first spoken sentence (4 s in the test)
and the stage goes on; a transient "SSL certificate has expired" from `claude -p` once failed a turn. Tried from
this Claude Code session: a brief about the lecture build loop became a 7-sentence explanation with the loop drawn.
`tutor mcp install` registers it (Claude Code user scope; the desktop config after a y/N). `tests/mcp.mjs`: 7
checks over a stub. Left: the desktop app untried by the user; the browser needs a tunnel.
Then the user asked for two things: the browser too, and not loading the tools in every Claude Code session.
Research: claude.ai custom connectors take a remote MCP URL reachable from Anthropic's servers, authless allowed
(support.claude.com); Claude Code has `--mcp-config FILE` for one session. Built `chat/mcp/http.mjs` (the same
tools over Streamable HTTP, stateless, a secret path) and `web.sh` (Tailscale Funnel on/off; the Mac already has
Tailscale, stopped), `tutor claude --tools`, and `install` now writes `mcp.json` and removes any user-scope entry.
tests/mcp.mjs: 9 checks (two over HTTP). The browser path is untried end to end: Tailscale was stopped.
The browser path, end to end: claude.ai first said "no server responded" to the stateless server; with sessions
(`mcp-session-id`, a GET stream) the connector saved and listed the eight tools. Funnel needed enabling once for
the tailnet (Tailscale prints a link and waits; `web on` now prints the link instead of hanging). Port 4749, since
4748 was `tutor write`.


## 8q. 2026-10-28: public on GitHub, and on the portfolio

The user asked for the repo to be cleaned up, given a professional README, pushed to a new GitHub repo named
`dan`, and added to their portfolio (`~/code/portfolio`, Astro on GitHub Pages at danielsohel.com). Checked first:
no key, chat, lecture or settings file had ever been committed (the gitignore held), but 22 reports and research
notes carried absolute paths from this Mac (scratchpad folders of the audit agents, the repo path, a plan file):
replaced with `<scratchpad>`, `<repo>`, `<plan file>`. The 27 audit worktrees (all dirty, all on 6038197) were
archived as diffs plus untracked files in `.tutor_cache/worktrees-archive-2026-10-28/` (880 KB) and removed with
their branches; `.claude/worktrees/` is now gitignored. `notes.md` (a one-line compile command) deleted. Mistake
on the way: the scrub ran over untracked folders too and rewrote the repo path in `chat/mcp/mcp.json`, one old
chat's `check.sh`, a lecture job log and eval outputs; reversed in the same minute (no `<scratchpad>` had landed
in any of them), and the handoff now says what must never go into tracked files.
README: a new head (what it is, a Dan example that passes `--check` at 100/100, the axioms, how it works, getting
started for the chat, lectures, MCP and notes, the code map, testing with the measured numbers, status, licence)
over the unchanged language section, which the prompt still slices out (verified byte-identical). Six frames from
`scripts/` as `docs/images/stage.png` (cropped below the dictionary line) and four single frames. MIT licence.
Portfolio: `src/content/projects/dan.md` first (the others moved down one), a 32 s muted clip of
`scripts/derivative.dan` from `--record` (webm/mp4/poster as the site's `media.sh` does it), five gallery frames,
the "now" line and the About paragraph mention the tutor. `pnpm build` passes; pushed to `main`, which deploys.

## 2026-11-16: the follow-along audit

**Asked.** A read-only audit of the whole project, and why the lessons are harder to follow than a 3Blue1Brown
video although the visuals and the words are right. Then: check every statement again, keep the subtitles but
give them their own space under the video, and build the rest.

**Found (first pass).** One real lesson replayed frame by frame, all 77 answers in 47 chats measured, seven
3Blue1Brown transcripts measured the same way, a code audit and a literature search by two helpers. The picture
was the smallest thing on stage (formulas 25% of the window, the surface 5%); a third of picture changes are cued
with three or fewer words left; labels drew "x?Kx"; a typical answer is 139 words where Grant spends thousands on
one topic. Code: an interrupt during a staggered animation froze the stage, one malformed each-line ended the
server, the playground and the MCP HTTP server listened on every interface and the MCP tools read any path.

**Corrected (second pass).** "Nothing rests on a picture, speech fills 90%" was wrong: it was read off muted
timing. Measured on 1,149 cached clips, the real voice leaves about 0.56 s between sentences, close to Grant's
0.62 s. The redundancy claim about subtitles was overstated (for second-language learners they help), two
attributions to Grant were not found at the source, and "longer answers" is not supported by itself. Details and
sources: `reports/Follow-along audit 2026-11-16.md`.

**Built** (branch `followable-lessons`; each with a test that fails on the old engine):
- the caption band: the window is the 1280x720 frame plus 110 px for subtitles, the typing bar and the dictionary
  line; the stage is 614 px tall (was 494);
- a plot keeps at least 60% of the stage under a band of formulas (was 40%);
- the picture lands before the next sentence (`kSettle` 0.6 s of stillness, at most 1.6 s);
- the label font takes each character from the first font file that has it (ᵀ from Arial);
- `interrupt()` and `skip()` end staggered animations; a slip in an each-line no longer throws; the server logs an
  unhandled rejection instead of exiting;
- the servers listen on 127.0.0.1; the MCP tools refuse `files` over HTTP.

**Measured.** Unit tests 101 of 101; `make check` 124 of 124; `make append` as before (152 identical, the 4 known
artefacts); mean layout score over 52 scripts 97.5 -> 99.6 with the new placer (97.5 -> 97.3 with the old one),
re-baselined on purpose: grid, pointers and descent dip lower at one half-second sample each, at the moments the
old engine dipped too, and every final frame scores 100. The last 12 real turns, old engine against new
(`tools/audit-sessions.mjs --tutor`): samples with an overlap 231 -> 62 of about 4,700; worst moment 82.9 -> 88.3
on average; mean 98.4 -> 98.9; label flips 11 -> 6; one turn (20261024-195541/002) is slightly lower (mean 93.6 ->
91.9) with fewer bad samples (88 -> 39). The replayed lesson is 272 s against 267 s on muted timing, and 265.4 s
against 263.0 s recorded with the real voice (`.tutor_cache/followable/before.mp4`, `after.mp4`). At the same
moments in it the plane is 357 px tall where it was 179, and the surface about 80% larger in area. No learning
outcome was measured: these are layout and timing numbers.

**Tried and dropped.** A first version of the landing rule armed itself whenever more things were moving than a
frame before: it caught the opening picture of a scene and held the second sentence. It now arms on the line that
changes the picture, after the talk has begun. A blanket one-second rest after every picture change was not
built: with the real voice it would have put a second of silence after half the sentences, three times Grant's
share.

**Not changed.** The prompt and the language. The lesson-shape proposal is in the open list with what would test
it.

**Later the same day: the lesson-shape A/B, and a video save that never finished.** The user said to run the
experiment. A variant prompt (eleven lines added to `chat/prompt.md`: say why first; one idea and stay on it; the
picture leads, at most two formula lines over a plot), four questions, opus at high effort, one run per arm, the
bar written and committed before generating (`reports/Lesson shape A-B preregistration.md`). Measured, control
against variant: first sentence gives a reason to watch 0 of 4 -> 4 of 4; most formula lines over a plot 4 / 4 / 1
-> 2 / 1 / 1; words 723 -> 654; Say lines 46 -> 35; check 4 of 4 both; layout 99.3 -> 99.8; binding lints 10 -> 14.
No row vetoes; the variant got shorter, not longer (it offers the second idea instead of teaching it). The pairs
were rendered as narrated videos named x and y at random for the user to watch blind; their verdict is open.

Rendering them found a bug that was there before: the sixth video hung for 2.5 hours at 0% CPU. `sample` showed
the main thread in `Recorder::stop()`, and `lsof` showed the formula typesetter holding the writing end of
ffmpeg's input pipe: it had been spawned after the first frame (that lesson's first formula arrives on a cue), so
ffmpeg never saw end of input. The pipe is close-on-exec now; the same lesson records in 22 s with the fix. The
fix is committed but the live tutor was not restarted a second time (the user was using it).

**That evening: "take nothing for granted", and a new voice.** The user, mid study session, described what is
missing: the questions under the lesson (a definition that slipped, a rule known without its picture, the one
framing that clicks: for them a matrix as a weighted sum, seen as a neural network), and Professor Leonard, who
takes nothing for granted. They gave full freedom to build it and said they would judge it while studying. One of
Leonard's lectures (Calculus 1, 4.3: 21,599 words in 127 minutes) was measured in the browser, nothing copied: he
says "you" 39 times per 1,000 words (the tutor 11, Grant 16 to 26), restates the area of a rectangle at eight
separate moments, glosses a word as he uses it and says what a symbol is for when it arrives.

Built, in `chat/prompt.md` only: the two sections "Following along" (the A/B variant, never watched blind) and
"Take nothing for granted" (plan line `needs:` with owns / rusty / new from `<memory>`; a reminder in passing where
a rusty thing is used; build on the picture they own; gloss words and symbols as they arrive; one check question at
most; the closing offer names what may be missing; memory keeps owns / rusty / reminders). The learner profile got
three bullets (owns, rusty, reminders); the profile before is `.tutor_cache/learner.md.backup-2026-11-16`, the
prompt before `.tutor_cache/prompt.md.backup-2026-11-16`. `tools/eval/run.mjs` takes a `memory` per question.

Measured on four questions with profiles (`tools/eval/prompts-needs.json`, opus high, one run per arm): the new
prompt used the owned picture ("the weighted sum from your neuron"), reminded in passing (transpose; width times
height), and named the shaky step in its offer. Words 724 -> 827, Say lines 34 -> 40, check 4 of 4 both, layout
mean 99.0 -> 95.8 (one "assume nothing" answer crowded its plot: 86, then 73 on a rerun), `binding:` lints about
double. Nothing here measures learning: the user's study session is the test.

Voice: the complaint was "human-like but robotic". Read: no reliable effect of the speaker's sex; for
second-language listeners the familiar accent wins (American, on exposure); comprehension falls near 200 words a
minute; Inworld's own guidance says flat, uniform pacing is the tell and that one sentence per request loses
context. Measured on the same five teaching sentences, 26 voices: Brian speaks 209 wpm with a pitch spread of 4.4
semitones; Arthur 193 wpm and 5.5; Elliot 169 and 5.4. `deliveryMode: CREATIVE` and five context sentences changed
nothing measurable. Set: Arthur at speed 0.95 (188 wpm). Samples to judge by ear:
`.tutor_cache/followable/voices/`. Not done: paragraph-sized voice requests (the likeliest remaining cause of the
robotic feel; an engine change).

**Late that night: "it says a x + b x + c x and nothing lights up".** The user, studying: while the tutor reads
algebra aloud the terms are not highlighted on their words; by the time they find where a went, it has moved on.
Reproduced on their lesson (a sentence said "first times first plus second times second" with one cue for the
whole formula) and on a probe: `indicate f[part]` ringed the whole formula (drawPulses asked `anchorBox`, which
does not know formula parts), and pointing ahead sent a spoken number or symbol to the whole formula too. Built:
a pulse rings its part; pointing ahead goes to the very glyphs (`f[#3@1]`, `f[~x1@0]`, matched from MathJax's
character codes, a symbol with its subscript, the n-th mention to the n-th place) with quieter rings on the same
symbol elsewhere; the pulse is up at once and held; the article "a" is told from the symbol. The prompt gained one
rule: read algebra by the names on the stage, two or three terms a sentence, never "the first term". On a matrix
times a vector read aloud, the ring now hops a, x, b, y in the matrix and the vector, with the product's a, x, b, y
ringed quietly. Unit tests 105 of 105 (four new), check 124 of 124, golden means unchanged (99.6 / 97.3), append as
before. Not measured: whether it is enough at the real voice's pace (188 words a minute leaves about half a second
a term).


## 2026-11-17: is pointing the wrong tool? (a replay and a proposal, nothing built)

The user, still studying: the stage "still sometimes says things and doesn't highlight it", and a question: do
Professor Leonard and 3Blue1Brown point at all, or do they arrange things so they don't need to?

Replayed one sentence of their newest lesson on the current engine, a frame every 0.7 s (muted, so word times are
estimates). About ten seconds, eight references into two formulas of about 45 symbols: three ringed right (terms
read in order by name), three with no ring (a part named by a description, a number with several places), two
ringed in the wrong place (the letter of a matrix where one of its rows or entries was meant). The step the
sentence described (a product, and a number of one matrix ending up inside a bracket of the other formula) was
never written on the stage, so nothing could have pointed at it. Both formulas arrived whole 2.4 s before the
first sentence; the one with three matrices waited about 20 s for the voice.

3Blue1Brown's source (the copy under `tools/mine/work/videos`, 432 files, rough regex counts): 30,615 plays; about
12,200 `Write`/`FadeIn`; about 2,100 copies flying to a new place; colour by term in 196 files; about 525
flashes and 1,430 surrounding rectangles. Their scene for a matrix times a vector, number by number: the result
starts invisible; for each term the two sources turn yellow and are circled, copies fly along an arc into the
result, the term shows there in yellow and turns white as the next begins. The letters version colours the
columns from the picture on (where each basis vector lands) and the columns move to become the matrix.

Sources read as abstracts and summaries, not full texts: Jeung, Chandler and Sweller 1997 (with a spoken
explanation, when visual search is high the picture helps only with indicators; when it is low they add
nothing); Fiorella and Mayer 2016 (watching a diagram drawn beat seeing it already drawn only with the hand
visible: without the hand d = -0.16, not significant). So: lower the search first, and keep a pointer at the
writing tip. Leonard's habit of writing each step as he says it is the author's description, not measured.

Proposed, not built (first item of "Open" in the handoff). Frames: `.tutor_cache/followable/ring-replay.png`.

## 2026-11-17: a formula read aloud is written by the voice

The user said yes to the proposal above ("say algebra only while it is being written"), all of it.

**The prompt** (`chat/prompt.md`, live from the first restart): "read algebra the way you would point at it"
became four habits: a formula comes on with the sentence that first reads it (its line right before the `Say:`,
with no cue), a step said is a step that appears, one look-up per sentence into a standing formula, a number
that moves is shown moving (`send`). The derivation rule now tells a rewrite (cued) from a new term read aloud
(un-cued). The language reference in `README.md` says how a formula read aloud arrives.

**The engine** (`markup/pace.cpp`, new):
- When a line brings a formula, or new glyphs of one that stands, and the sentence after it (or the rest of the
  one speaking) says two or more of its numbers and symbols in order, what arrived is held and each term comes in
  on its word, lit for a moment. The matching is greedy and in order, within eight tokens, dense (within four
  words of the next thing said) and follows the signs said ("four plus one" is not the 4 and the 1 of one column).
  What is not read comes in when the sentence ends, unless the next sentence reads on.
- A cue on the last word of a phrase that reads the formula (the model's habit: "a x₁ plus b |top|x₂") fires where
  the reading starts, for a line that does nothing but change that formula.
- Anything that points at a waiting part brings it in; a `send` lands on a term as it appears.
- Pointing ahead stopped guessing: a number said alone that stands in several places of its formula rings
  nothing; a capital said alone rings what the formula says it is (`f[=l]`); a guessed place not found rings
  nothing instead of the whole formula.
- Offline runs wait for the typesetter (`opt.offline`).

**Found on the way.** The token scan gave a letter the next symbol's index ("a x₁" read as a₁). The matching
transform lends glyphs by character, so an index of a new symbol could be an old glyph gliding in alone: it is
now held with its letter. In a fast offline run the plan timed out before the typesetter answered (3 s of dead
air in a report), hence `opt.offline`. "one" is never a number to pointing, and "two, makes" reads as a plural:
inside arithmetic the reading counts both.

**Measured.** Unit tests 113 of 113 (eight new cases in `tests/test_engine.cpp`), check 124 of 124, golden means
unchanged (99.6 new placer, 97.3 old), append 152 identical and the same 4 artefacts, toolbox, compute, lecture
and mcp tests pass. One baseline re-saved on purpose: the exemplar `vectors.dan` (100 -> 99.5, worst 71.5): its
closing formula now starts with its sentence, and the 0.3 s in which the plot moves out from under a formula that
has just landed (there before, between samples) falls on a sample. The sentence that started this, replayed: the
two wrong rings now ring the matrix meant, "above zero" no longer rings a 0 of a matrix, and the formula it
opens with arrives on "x transposed A x". The model, asked the same two questions under the new prompt (opus,
high, the user's profile; one run each): LDLᵀ came as one matrix a sentence with the pivots sent into the layers;
a matrix times a vector came with each line written before the sentence that reads it and four arrivals written
by the voice.

**Not measured.** Everything was looked at on silent replays, where word times are estimates: nothing here was
heard at the real voice's pace. No count over real lessons, and no before-and-after video. A formula read across
its columns arrives out of step with the words. `cueWhereRead` leaves a cue alone when the change rides on a
`send`.

## 2026-11-17: for everything, not only algebra

The user, on reading the report above: "it shouldn't be just for algebra, remember. It should be for everything.
Remember that." The rule is theirs: what the voice says arrives on its word, whatever kind of thing it is.

**The prompt.** "Say algebra only while it is being written" became "say a thing only while the stage is showing
it arrive", with the same four habits stated for boxes, arrows, points, cells, code and formulas alike: a thing
comes on with the sentence that first talks about it (its line right before that `Say:`, no cue, the sentence
pointing at it); a step said is a step that appears; one look-up per sentence into what already stands; what
moves is shown moving. The opening picture is only what the first sentence introduces as a whole.

**The engine** (pace.cpp). A mark or link brought by an un-cued line between two sentences waits when the next
sentence points at two or more of the new things, and arrives when its pointer fires; links and labels wait with
the thing they hang on. One new thing still lands before its sentence (held for a pointer on the last word it
would arrive after the talk about it, the late-cue problem the audit measured). A scene's opening picture is
never held. Live, a formula in a turn's opening picture now waits for its sentence to be announced, so the voice
writes it there too: before this it was written by the voice only where the sentence was already known (a whole
file, a later beat), which is what my frames had shown and my report had claimed for all cases.

**Measured.** Unit tests 116 of 116 (three more cases), check 124 of 124, golden means 99.6 / 97.3 with no
baseline changed, append 152 identical and the 4 known artefacts, toolbox, compute, lecture and mcp pass. On the
four lessons at hand (the user's, three regenerated earlier) nothing but formulas is held: they were written
with the whole picture first. Two questions regenerated under the new prompt (one neuron; binary search; opus,
high, one run each): the model brought later things between sentences, and the stage held 2 (the two weight
arrows, each on its word) and 3 (the lo and hi pointers on their words, the code block on "the first line").
The binary search lesson scores 91.2 with a worst moment of 64.6 on both the old and the new engine: a closing
formula lands on the code block, a layout fault of that script's kind, not of this change.

**Not done, on purpose.** The opening picture still comes in as it is streamed, before the voice: holding it for
the words would keep the stage empty until the voice starts. Put to the user. Nothing was heard at the real
voice's pace; the live path is covered by a unit test that feeds lines as the server does, not by a real chat.

## 2026-11-17: the opening picture waits for the voice

**Asked.** Should a scene's opening picture also wait for the voice, at the price of a stage that stays empty
until the voice starts? The user: "Yes, hold it."

**Found.** The engine never had the choice. The chat server sent every line written before the first `Say:`
straight to the stage ("set-up before any speech: show it now"), seconds before that sentence existed there. The
first sentence itself only left the server when the second one was written.

**Built.** `chat/beats.mjs` (the server's beat logic, pulled out so it can be tested): the lines before a scene's
first sentence now go with that sentence's beat. The stage shows the question and the breathing dot until the
voice starts. In the engine (pace.cpp) a scene's opening picture is no longer exempt: what the first sentence
names (two or more) arrives on its word, the rest as the sentence starts, staggered as before. The three-second
wait for an announcement that the last entry added for opening formulas is gone (the server no longer sends them
alone), so a line typed in the playground shows at once again.

**A fault the live probe showed, and the guard for it.** A regenerated lesson opens with a matrix A, a vector x,
and "Every layer of your network does exactly this, weights times inputs, so here is the whole arithmetic for A
times x": both names are the last words. Held for them, the stage showed a title and nothing else for the whole
sentence while the voice said "this". Now, when nothing else is on the stage and the first name comes more than
six words in, nothing waits (`nothingToSee`, `kLead`); the same for a formula alone on the stage that is read
late in its sentence. Named early ("Take two points on the curve, P and Q"), things still arrive on their words.

**Measured.** Unit tests 71 engine cases (713 assertions; the opening cases rewritten, three added), the new
`tests/beats.mjs` (7 checks), check 124 of 124, golden means 99.6 / 97.3, append 152 identical and the 4 known
artefacts, toolbox, compute, lecture, mcp and notes pass. One baseline re-saved on purpose:
`scripts/derivative.dan` (new placer, mean 100 -> 99.2, worst 97.6 -> 56.6). Its P, Q and h now arrive on their
words, the next sentences start 0.4 s later, and a half-second sample lands on an old transient (Q reaching P
under the label of the link between them; the old engine caught the same moment at 15.0 s with one overlap). A
probe fed two lessons to a live stage line by line through `beats()`: the stage was empty until the first beat;
then the matrix lesson's picture came in as the voice started, and the derivative's curve came in with P and Q
on their words. Counted on four regenerated lessons: one opening names two things, at the end of its sentence
(the guard's case); none builds word by word. With the model's present habits the gain is that nothing stands
ahead of the voice.

**Not verified.** No real chat turn was run on it (the probe drives the stage as the server does; `server.mjs`
has no tests), and nothing was heard at the real voice's pace. Only the first sentence is looked at: what the
second sentence names is already standing when it is said.

## 2026-11-23: the tools "shut down and have to be redone"

**Asked.** The tutor's tools in other Claude chats sometimes stop working and have to be set up again; make it
start itself.

**Found.** Three separate ways the browser path (claude.ai → Tailscale Funnel → `chat/mcp/http.mjs`) ended up
dead until something was redone by hand. (1) The server dropped a session after an hour of quiet and lost all
of them on a restart, and answered a request naming such a session with **400**. The MCP rule is 404: on 404 a
client starts a new session by itself, on anything else it keeps sending the dead id. Reproduced with one curl.
(2) The server was a nohup'd process started by `tutor mcp web on`, so it died with the login session and
nothing brought it back after a restart of the Mac. (3) `tutor mcp install` registered `process.execPath`, which
under Homebrew is `/opt/homebrew/Cellar/node/<version>/bin/node`: gone after the next `brew upgrade node`.
The tutor itself was never the problem: `ensureTutor()` already starts `chat/server.mjs --no-open` when a tool
needs it.

**Built.** `http.mjs`: an unknown session id is 404 (`session not found: initialize again`), no session and not
an initialize stays 400, sessions idle out after 12 h instead of 1, and every request leaves one line in the
log. `web.sh`: the server is a launchd agent (`com.tutor.mcp-http`, RunAtLoad, KeepAlive, a PATH that has
`claude` and Homebrew); `on` replaces a hand-started leftover, `off` removes the agent, `status` says whether
launchd has it. `install.mjs`: registers Homebrew's `bin/node` symlink when node runs from the Cellar.
`tests/mcp-http.mjs` (6 checks) starts the real server on a free port.

**Measured.** `tests/mcp-http.mjs` passes; on the old `http.mjs` it fails on exactly the 404 check (got 400).
`tests/mcp.mjs` passes (unchanged). The live server was switched to the agent and answers a stale session with
404 both on 127.0.0.1 and through the Funnel hostname. Engine tests were not run: nothing under `markup/`,
`main.cpp` or the prompt changed.

**Not verified, and a new problem.** Whether claude.ai's connector really re-initializes on 404 could not be
seen: a tool call made from a Claude session after the fix never reached the server at all (no line in the new
request log) and showed as "the connector's server isn't responding". Through Tailscale's public entry, measured
from this Mac, each request takes about 8 s (TLS handshake ~6 s); over the tailnet address the same request takes
0.04 s. That is in "Open" in the handoff. Until it is understood, the browser path is not reliable, whatever
this server does.


## 2026-11-23: the tools are local

**Asked.** "Why does it need Tailscale? Make it local."

**Found.** It never needed Tailscale on this Mac. The stdio server (`chat/mcp/server.mjs`) talks to the tutor on
localhost and starts it when a tool needs it; it was only registered on demand (`--mcp-config`), by an earlier
choice, and the desktop app's entry had never been written. Tailscale Funnel is only for claude.ai in a web
browser, where Anthropic's servers have to reach this Mac. `claude mcp list` reports that path as
`HTTP 502 ... dialing <the Funnel address>`: Anthropic's side cannot reach it at the moment, whatever the server
answers.

**Built.** The tutor is registered with Claude Code at user scope and in the desktop app's config (the chat tab
reads it at launch). `tutor mcp install` now does both instead of removing the user-scope entry.

**Measured.** `claude mcp get tutor`: connected, stdio. No tool call was made through it in a new session yet,
and the desktop app has not been restarted.

**Afterwards.** The user had the public path closed (`tutor mcp web off`): the Funnel is off, the launchd agent
and its plist are gone, port 4749 is free. The local tools stayed connected.

## 2026-11-27: the user's study method (research and an audit, nothing built)

**Asked.** The user has been teaching themself two courses in ordinary Claude chats with a method of their own
and thought aloud about it: one true question on top of a course or topic, held like the question of a mystery;
the named result is the answer, not the question; pieces placed in a whole, like a jigsaw; one constant picture;
the chat forgets the frame after a week; a long topic in parts with a "continue". Why is a good video so often
better than a chat answer? "Don't code, just research, audit and tell me your thoughts."

**Found, in the research.** Each part has support, with corrections. A question first, and a guess before the
teaching (curiosity and memory, the pretesting effect, problem solving before instruction g = 0.36); the mystery
has to be the content itself (seductive details lower learning); pieces are fine but each must be placed
(signaling, advance organizers); one picture, a second only as a stated bridge (translating between
representations is the hard part; a unit square beat a tree for Bayes in two experiments); a frame kept in the
conversation is lost (multi-turn degradation, about 39%, recovered by restating the request whole); segments cut
at ideas with a question between them (segmenting, under six minutes, interpolated questions halved mind
wandering). Matching teaching to a learner type has almost no support, so the method may be more general than
its author thinks; and a lesson that feels clear is not yet learned.

**Found, in the tutor.** No map of a course reaches a turn; the prompt and the learner profile both say to change
the picture when a question is repeated (one topic: three pictures in two days, a fourth already named); answers
are islands of 1 to 2 minutes whose next part is chosen at the end; 2 of the last 13 answers open with a
question; none says where its topic sits in the course. Lecture mode already has a plan, a bible and parts with
checks, for files only and slowly.

**The video.** 3Blue1Brown's Bayes lesson from its timed transcript: 14:48, 179 words a minute; the destination
in the first minute, one puzzle for the next 3.7 with the viewer asked at 1:24, names only after use (prior
5:35), the unit square at 8:37 as the same sample made continuous, the wider subject placed after the piece, and
the opening puzzle closed at the end.

**Proposed, not started.** A spine per course given with every question; same picture and a new angle on a
repeat; a lesson planned whole and played in parts; the question as the title. Sources and what was checked are
in `reports/Teaching method audit 2026-11-27.md`.

## 2026-11-27: the tutor becomes an app, with courses and a map

**Asked.** "Implement all of it" (the teaching audit's proposals), and one addition: a dedicated app in the Dock
with a good-looking interface, courses like Claude's projects (chats that share files and memory), standalone
chats with memory of their own, the stage inside the app's window instead of a window that appears from nowhere,
and lessons kept so they open fast.

**The one unknown, tested first.** Can the stage share a window with the interface? A spike put a web view and
the engine's own view in one window: the frame scaled into its pane, clip rectangles scaled with it, and a
synthetic pointer a quarter across mapped to stage x = 320 of 1280. So the engine binary became the app, rather
than a port to WebAssembly or a wrapper that streams frames. `docs/plan-app-courses.md` has the decisions.

**Built.** The frame in a pane (one transform around all drawing; scale 1 outside the app, so no baseline moved).
`tutor --app`: the window (`app/shell.mm`), the chat server as its child on the stage's own stdin and stdout,
started again if it dies, stopped on quit. `Tutor.app` and its installer; `tutor` and the MCP tools open the app
once it is installed. Courses on the server (`chat/courses.mjs`): files added once, a map, planning from the
files in one call; a chat's own map; both given with every question and written back through map and course
blocks. The interface, rewritten: courses and chats in a sidebar, the lesson's question and its parts above the
stage, Continue, a page per course, the desktop's theme. The prompt's "The map": the question first and as the
title, a topic as a lesson in parts with a guess after the first, each piece placed, one picture kept and a new
angle inside it on a repeat (replacing "change the picture").

**Measured.** 72 engine cases, check 124 of 124, golden 99.6 / 97.3 unchanged, toolbox, lecture, mcp, notes,
beats pass; `tests/courses.mjs` 26 checks (it caught the bold "**Question:**" form being misread). One lesson
through the real pipeline, opus/high, in a demo course whose map names the unit square: five parts of 188, 151,
138, 215 and 180 words, the title "How do I flip a condition?", the square of 1000 people in every part, names
(prior, likelihood) in part four after use, the opening question closed in part five. The old prompt on the same
question: ten sentences, five ideas, titled "Bayes' theorem", no guess.

**Found on the way.** Pressing Continue while the tutor was still talking counted as an interruption and the
part started over: Continue now waits for the stage to be idle.

**Not verified.** No click or key has been tried in the real window; nobody has heard the lesson; a course has
not been planned from real files; the app has not been used under the user's tiling window manager beyond
opening. Kept lessons (a frame, a replay and a video per answer) are not built.

## 2026-11-28: a day with the app: typing lagged, and the lesson did not talk like a person

**Asked.** After trying the app: better, but the line to type on is laggy; and the lesson, though a puzzle, never
said in simple words what the one question was, was "extremely formal", and should simplify first and then build
layers on that. "Do some research, audit, and tell me what you think."

**The lag: found, fixed, measured.** The app's main thread slept between frames of the stage, and the web view
needs that thread for every key and repaint. A self-test (twenty round trips from the page to the window's code
and back) gave 62 ms median, 96 worst. The pause is now spent serving the window (`shellWait`); the same test:
1 ms median, 3 worst on the scratch build, 8 on the installed app. Not confirmed by typing in the real window.

**The lesson: audited, nothing changed.** The user's real lesson (four parts, 59 sentences, 1,160 words) against
the narration of 3Blue1Brown's Bayes video, counted the same way: symbols or equations read aloud in 36% of
sentences against 1%, the first in sentence 2 against 77; "you/we/I" 1.6 per 100 words against 4.1; 16 technical
words against 8 in more than twice the words; four pictures in four parts. The lesson's question was never said
as the question of the whole lesson, the plan was never said, and the name the learner asked about came in
sentence 58 of 59. Seven causes were found in our own prompt and features, the first being that we reward
reading formulas aloud. Research read: conversational style (d = 0.30 retention, 0.54 transfer), words before
symbols and the expert blind spot, formalisms first, the transient information effect, jargon that definitions
do not repair, the simplifying conditions method. `reports/Plain talk audit 2026-11-28.md` has it with sources
and seven things to try; they wait for the user.

## 2026-11-28, later: the plain talk built, a new look, a fresh chat that starts clean, and the app that would not open

**Asked.** "Yes, go ahead and build it" (the report's seven things), "do it correctly… always go for the simple,
reliable solution"; the chat list did not scroll and the interface looked machine-made ("download the actual
icons"); "why can't I just open the app and boom it just works?", then "it's a blank page when I do it normally";
a fresh chat said "we did this last time"; the voice changed to Tyler.

**Plain talk (prompt, on trial).** "The map" now asks for the question in a person's words and the frame said
out loud in the first breath, and for the parts as a ladder from the simplest whole case. A new section, "Talk
like a person": words first and the stage carries the algebra, a symbol is a nickname for something already
said, everyday words, what the learner owns is a bridge and not the vocabulary. `new` and `some` both get a
plain register; the formula bullet no longer rewards reading every formula aloud. One worked example,
`chat/examples/lesson.dan` (step one of a least-squares lesson on a number line: no symbols, the frame said
first). `tools/eval/talk.mjs` counts it, `tests/talk.mjs` (12 checks) holds the counter still.

**Measured.** The user's least-squares question regenerated with their real profile (opus/high), four parts:
sentences that read algebra aloud 36% -> 10% (part one 0%, part four 22%), the first of them in sentence 2 ->
29, "you/we/I" 1.6 -> 2.9 per 100 words, contractions 1.3 -> 2.7. One lesson, one run. The counter's first
version missed "You" and "We" at the start of a sentence; the report's numbers were redone with the fixed one
(44% had been written where the tool says 36%).

**The interface.** Rewritten again: Lucide icons (39 files in `chat/icons/`, ISC, inlined by the server) in
place of drawn shapes and named pills; the lesson's question in full above the stage with its steps as dots and
"step k of n"; chats grouped by day. The list did not scroll because a flex child without `min-height: 0`
grows to its content: fixed with that and a grid row of the window's height.

**A fresh chat.** The learner profile goes to every chat, and it had grown notes on lessons taught; so a new
chat "remembered". The profile was cut to who the learner is (eight lines; the old one kept beside it, with the
user's yes for the two lines changed the day before), and the prompt's Memory section now says no lesson goes
into the profile and a chat starts clean. Checked on one fresh chat: no mention of an earlier lesson, and the
profile unchanged after the turn.

**The blank page.** Not reproducible from a shell for most of a day: every way of opening the app from a
terminal (`open`, even `env -i open`) worked. What was built meanwhile is worth keeping whatever the cause: the
window says "Starting…", then why it could not start or that the server stopped, with the end of its log; the
log survives restarts; a busy port is taken back from an old tutor server and reported otherwise. That notice
then showed the cause in the user's own window: `node could not be started`, `PATH=/usr/bin:/bin:/usr/sbin:/sbin`.
An app opened from the Dock or Spotlight gets macOS's bare `PATH`; the one written in `LSEnvironment` is passed
on only by `open`. The plist now carries `TUTOR_PATH` and the app sets `PATH` from it. Proven in a copy under
that exact bare `PATH`: without the variable the same notice, with it 68 chats listed and the page answering in
1 ms; and on the installed app opened by an Apple event, as the Dock opens it.

**Found on the way.** Test runs of the app opened real windows on the desktop of the user at work, who closed
some (the "flaky" runs): test runs are hidden now. A running app can be looked into without touching it
(`.tutor_cache/look`).

**Regressions.** 72 engine cases, check 125 of 125, golden 99.6 / 97.3 over 53 scripts, toolbox, compute, beats,
courses, talk, lecture, mcp, mcp-http, notes pass; `make append` shows its 4 known artefacts.

**Not done, not verified.** Steps three and four of the regenerated lesson are still heavy. Nothing is pushed.
Videos per chat and a picture per answer are not built; "pause and ask" and lectures still open a second
window. The start-up notices for a dead server were seen only in hidden test runs.

**Pushed.** On the user's yes ("my friend wants to clone and test it out"), `tutor-app` went to GitHub as a branch;
`main` there is unchanged. The 32 commits were scanned first for paths, addresses and keys, and for text once
committed and later removed: nothing found.

## 2026-11-28, night: "too many dots to draw"

**Asked.** Trying the app: "it's like kinda lazy… my last run regarding expectations it said it's too big to
show; 3Blue1Brown would zoom out or represent it in a different way."

**Reproduced.** The chat's second answer (12 games, then 60, 600, 6,000) says "that's too many dots to draw, so
each pile just shows its count". Its last frame: the twelve old dots as ghosts, "after 12 games: $3" still
standing, no count anywhere, labels 8 px tall, two thirds of the stage empty. `stage.log` had 12 `parse:` lines.

**Found: three defects of ours under one weak choice of the tutor's.**
1. The answer's python block computed its labels as text and the scene put them inside quotes
   (`label="{sim.note}"`); the substitution quoted them again, the engine could not read `label=""…""`, and
   thirteen lines were dropped: every count, every share and the running sum. Fixed in `chat/compute.mjs`
   (text inside quotes goes in as it is), four checks in `tests/compute.mjs`, three of which fail on the old code.
2. The "average" marker under the number line shrank the whole stage to 0.6: `fitStage` moved its bounds by
   `tpos - pos` though they do not follow `pos`, so on its first frame it counted as far below the stage, and
   the scale never grows back. Fixed (`lineMarker`), with a test: on the old engine two dots 612 px apart end
   1,013 apart.
3. A pile of more than about fifty samples ran off the top (200 in a bin: 700 px above the stage, layout score
   0): the dot size stops at 2.5 px. Now the samples close up into a solid column that fits, and the checker
   takes one bin's samples as one column (score 100). Empty names no longer lift each other on white leader
   lines. One test covers all of it and fails on the old engine in five places.
What is the tutor's own: it met a limit and told the learner about it instead of changing the picture. Nothing
we wrote tells it what to do there, and the limit is real for thousands (a python list is capped at 200 marks).

**Not done.** The habit and the toolbox move for "more than the stage can hold" are proposed, not written: they
change how the tutor teaches, and the user decides. Marker names that collide, a marker's value appended to a
name that already says it, and bars on a number line drawn as cards were seen and left (handoff, Open).

**Also.** `tests/courses.mjs` failed once under load: two courses made in the same millisecond were listed in
folder order. A save now never carries the same time as the one before it (`saveTime`). Sixty runs, no failure (it failed 4 in 25 with a tie-break by id, tried first).

## 2026-11-28, late: the zoom-out habit, on the user's yes

**Asked.** "Yes, add it": a habit so the tutor zooms out instead of saying a thing is too big to show.

**Built.** One bullet in the prompt's "Show what you say" (when there is more than the stage can hold, zoom out:
keep the picture and let it shrink, then change what one mark stands for and say so; what settles is seen
settling; the big counts on the stage), one toolbox move with a checked scene ("More than the stage can hold:
zoom out"), a line in the README's histogram paragraph (a column always fits), and the python section pointing
at the move for more than 200 samples. Worded as a habit with its reason, as the user asks for prompt changes.

**Measured: one real run.** The user's own question again (opus/high, their profile, two steps, in the scratch
copy with a hidden window). Step one: six games as six dots, "play two hundred more, and watch the average
slide" with 200 real dots that close up into two columns, then "now play twenty thousand games; from here, each
dot stands for a hundred of them", written on the stage, the average at rest and renamed "expectation". No
"too many", no line dropped, 2 `binding:` lints an answer, layout 100. Before: the counts never appeared and
the stage ended on twelve ghosts. It is one run on the topic the example is about: nothing is known yet about
other topics.

**Found in that run.** Step two put two markers' names on top of each other ("5 in 6: 5000 games" and
"expectation 0.01"), the defect left open an hour earlier: fixed, a name now drops a row beside a close
neighbour; test fails on the old engine; the lesson's layout 96.7 -> 100. And the tutor said "a shit game": the
profile's first line mentions that the learner swears, and the plain register took it up. Asked the user.

**The swearing: kept.** Asked whether the tutor should stop, the user said "keep it". Recorded under the user's
rules in the handoff; the profile and the prompt are unchanged.

## 2026-11-28, late night: the teacher's finger (an audit and research, nothing built)

**Asked.** A lesson has the board, the teacher and the teacher's finger, and the third is missing: what the
stage does (a highlight, a ring) is the teacher drawing a circle; a finger is always there and costs nothing.
Audit, research, and say how to make its equivalent.

**Found.** Every way the tutor points ends in the same drawing: a yellow box round the thing's bounds, at full
strength for half a second, gone in 1.1 s. Over the newest 26 real answers (361 sentences, 7,830 words): 73% of
sentences point, about 750 boxes in all, 511 of them the engine's guesses for numbers and letters said, 118
`[id]`, 67 `{expr}`, 46 `indicate`, 4 annotations, `focus` never; up to 12 boxes in one sentence; a box is on
for about 15% of the speaking time (estimated). Since plain talk the guesses fell from 1.6 to 0.4 a sentence
(the topics differ too). In frames of one sentence: boxes that appear and go with nothing joining them, two of
nine in the wrong place (the b of the formula sent to the arrow named b), a box round a diagonal arrow covering
two others, and nothing pointed at while the voice said the words that carried the meaning. 3Blue1Brown has no
pointer either (the mined films highlight with `Indicate`, `FlashAround`, rectangles, dimming): his emphasis is
drawn and hand-timed.

**Research.** Specific pointing by an on-screen agent improved learning and looking (Li et al. 2019); a
teacher's cursor made a lecture easier to follow without a measured gain in learning (Emhardt et al. 2022;
Wagner et al. 2023); how closely the eyes kept to a laser pointer predicted quiz scores in a small study (Sauter
et al. 2022, read); gesturing to the equations, which students already took in, cost learning (Yeo et al.
2017); teachers point most when linking two representations (Alibali et al. 2014); a gesture has a stroke on
the word and a hold while the talk goes on; a pointer others must read needs a fading trace (Gutwin & Penner
2002), the form whiteboard laser tools have converged on. No study of a pointer in a narrated animation without
an instructor was found.

**Proposed, waiting for the user's yes.** One pointer that belongs to the voice: a dot with a short fading tail
that arrives on its word, stays while the thing is talked about, moves in the thing's shape and goes from one
thing to another. Three steps, each judged before the next: the existing pointers drawn that way (no change to
the language, no axiom bent, `indicate` stays the ring); "from this to that" and stretches added to the
language; a habit and an example in the prompt. `reports/Pointing audit 2026-11-28.md`; a drawn still of the
idea in `.tutor_cache/app/pointing-sketch.png`.

**Cost.** One small fetch agent (three papers, one read); the counting ran on the engine as it stands, nothing
rebuilt, the tutor not restarted.

**Second round, the same night.** The user, on reading it: the tutor must not have to think about pointing, as
a teacher does not think about raising a finger; and a box that comes and goes leaves the eyes free, so the
pointer has to be constant, a laser that circles the variable while it is talked about and then crosses to the
next. They asked what apps that lay a pointer over the screen are doing and whether to adopt it. Found: Clicky,
an open-source one, has the model append `[POINT:x,y:label]` in screenshot pixels to its reply, one per answer
and not timed to any word; the cursor flies a Bézier arc in 0.6 to 1.4 s and then is still for 3 s. A vision model is asked for pixels because
a picture is all such a tool has; the engine knows every box, glyph and coming word, so the pointer belongs in
the engine as a layer, not beside it. Counted: 85% of the 361 real sentences already give a pointer something
to hold with nothing new written (140 with a pointer the tutor wrote, 204 with a number or letter the engine
finds, 178 with a thing that arrives or changes on a word), 89% with a guess from a thing's name. Research: a
brief cue draws attention for about 300 ms and then repels it (inhibition of return), and the eye follows
smoothly only what moves; no controlled study of circling was found, and advice for presenters calls a
twirling dot distracting. The plan became: count the guesses' accuracy first, then the laser for everything the
stage can already point at, with no box. Report section 7; a moving sketch in
`.tutor_cache/app/pointing-sketch.gif`. One more small fetch agent. Nothing built.

## 2026-11-28, late night: the pointer, built

**Asked.** "Yes, start": the laser-style pointer, with the count of how often today's guesses hit first.

**Counted.** 511 guessed pointers in the newest 26 real answers; 97 sampled and read: about four in five on the
thing meant (my reading). The misses: a letter or number of a formula being read sent to another thing that
carries it in a label, and small numbers said in passing sent to a digit in a label.

**Built.** `markup/finger.cpp`: one dot with a short tail. It leaves 0.32 s before the word that points (the
voice's own word times), is there on the word, draws the thing once or twice, then moves on it slowly until the
next pointing or the end of a sentence that pointed at nothing; it rides with a thing that moves, and one thing
that arrives or changes on a cued word takes it. Its way is the thing's shape: a loop round something small,
along a link, an arrow or a curve, under a long line of writing, a hand-sized loop in the middle of something
big. Everything that rang a box now sends it: `[id]`, `{expr}`, `indicate`, a `send` landing, a guess. The box is
gone; the echo of a symbol elsewhere in its formula became an underline. The script writes nothing new. Guesses:
the thing the voice is on wins among several; small numbers said in passing and letters buried in a label's
words are no longer matched; code is not searched for names.

**Measured.** After the guess rules: 576 guesses, 44 sampled, about nine in ten right (my reading); guesses that
left a formula being read 86 -> 34. Tests: 75 -> 82 engine cases; the guess scenes fail on the old engine (b to
the arrow, "two" to "Step 2", "zero" to "both > 0", c to "y = c + d·t") and pass on the new. Golden 99.6 / 97.3
over 53 scripts, no row changed; check 126; toolbox 32; lecture, mcp, mcp-http, notes pass; append the 4 known
artefacts.

**Tried and changed on the way.** A loop round every box: a 3D plane's bounds took the pointer off the stage, so
big things get a hand-sized loop in their middle. Long-and-flat by ratio (three to one) sent the pointer under a
big card: it is by height now (under 80 px). A pointer that stayed on the last sentence's thing while new dots
landed elsewhere: a cued arrival now takes it.

**Seen.** One real lesson (expectation, step one) recorded with the voice and read in frames: the cells hopped,
the 12 looped, each dot gone to as it lands, the average ridden as it slides. The tutor was restarted on the new
engine while idle. The user has not watched it yet; a long title on the empty stage is cut off at both sides
(not from this work; in the handoff's Open).

**The user's first use: "completely off".** They asked a question from a problem sheet (a shuffle of 1 to 8: how
many land in their own spot) and the pointer was wrong. Nothing was fixed; they asked for research and a plan
first. The lesson replayed with the voice (126 s) and read in frames: wrong or stale in about 7 of 15 sentences.
The whole grid's way is a loop in its middle, so "the one" and "the four" were circled at cells 4 to 6; "X" said
in passing parked the pointer on `X = 1` for 18 s while the dots piled up; it stayed under a formula through a
15 s sentence about something else. What I got wrong: I let guesses carry "constant", and a guess is a word
matching a thing, not the voice being on it; and I judged the build on lessons I had already tuned it against.
The plan is in the handoff's Open and waits for a yes.

## 2026-11-28, past midnight: the pointer, second build

**Asked.** "Yes, go ahead" with the plan after "completely off".

**Built.** A grid is pointed at by its cells: a cued re-mark of an array sends the pointer to the cells whose
item or colour changed (`cellsChanged`: a cell, a column, a row, a run; the whole array for a reshuffle), and a
whole grid, card or table is gone round by an outline that clears it (`roundLoop`); the hand-sized loop is only
for a plane or a surface in space. A guess takes the pointer only into a thing that is new with the sentence
(`fresh_`), or being read aloud, or already under the pointer in this sentence (`inPassing`); otherwise a quiet
line under the name. The pointer lets go 1 s after the last word of the sentence it was sent in (by its
punctuation), not at the end of the next Say line, and at once when a crowd arrives on a cue elsewhere. "X" of
`X = 1` is the letter (`pointRef`).

**Measured.** The user's shuffle lesson with the voice, 40 frames over its 16 sentences: wrong or stale in about
8 sentences before, none seen after; there in 10 sentences, away in 6. The expectation lesson and a least-squares
turn, 16 and 24 frames: one wrong guess ("six, zero" to the 0 of the line above). 584 guesses over 27 answers:
171 now in passing. Tests: 82 -> 86 engine cases, seven of them failing on the first build (run against it in a
copy of the commit). Golden 99.6 / 97.3 over 53 scripts, no row changed; check 126; toolbox 32; lecture, mcp,
mcp-http, notes pass; append the 4 known artefacts.

**Tried and changed on the way.** An ellipse round a big box cut its corners (the test caught it): the loop is a
round-cornered outline now, and with 8 px of room its corners are at most 24 px round.

**Left.** After a staggered `indicate` the pointer rests on the last cell, not on the span. The habit that makes
the tutor point more is not written: without it the pointer is away in the sentences where the tutor names
things only in words.

## 2026-11-29: the tutor is taught to point as it talks (on trial)

**Asked.** "Yes, do that": teach the tutor to point more itself, as a habit with an example.

**Before.** `pointStats` in `tools/eval/talk.mjs` (new, with tests): over 27 real answers the tutor wrote a
pointer in 21% of sentences, none at a cell or a formula part; "this/these/those/here" in 55 sentences, 39 with
no pointer.

**Written.** The prompt's "Point as you talk: your finger is free" (a habit with its reason), the worked example
(`[weighing]these`, "[a]this weighing, [b]this one and [c]this one"), the toolbox's first move, a line in the
README's language section. `.tutor_cache/prompt.md.backup-2026-11-29-finger` is the prompt before.

**Engine, to make it possible.** `[name]` may be a group or a category: the pointer goes round all of them
(`manyBox`). A formula part pointed at in a sentence is a part for the `tex:` lint. What a re-mark makes new is
the cells it changed (`noteFresh`), and "already has the pointer" is that very reference.

**Measured.** Two real questions in a scratch copy, one run each (opus/high, the user's profile): the shuffle
question 13% -> 38% of sentences with a pointer the tutor wrote, 38% of them at a part, 296 words against 305;
expectation 19% -> 47%, 183 words against 172. Recorded with the voice and read in frames: the pointer where it
was sent, away in sentences said to the learner. Tests: 86 -> 89 engine cases, 5 more in tests/talk.mjs; golden
99.6 / 97.3 over 53 scripts, no row changed; check 126; toolbox 32; the node suites pass; append the 4 known
artefacts.

**Found on the way.** The first run with the habit sent the pointer to the cell holding a 2 on "so X is two":
the cue had recoloured two other cells of that array, which made the whole array "new", and the pointer being on
the array made the guess "already there". The second run failed its check on `\textcolor{win}` used only to be
pointed at. Both fixed, with tests.

## 2026-11-29: on GitHub for anyone to clone

**Asked.** Whether sub-agents writing the rest of a scene in the background would help (measured: no; the note
is in the handoff's Open), then: keep it as it is, push everything to GitHub and make sure a friend can clone
and run it on a MacBook, with clear instructions.

**Tried as a friend would.** A fresh clone of the branch in a scratch folder: `make` builds the engine and the
demo; a script with formulas checks clean; the app opens on an empty chat with no data. With Claude Code off the
path the server died with `spawn claude ENOENT`, and the app started it again, for ever: now the answer says
"Claude Code was not found … install it … run `tutor app install` again", in the chat, the course planner and
"pause and ask" alike, with a test.

**Written.** The README's "Getting started" for a Mac: what is needed and why, the six lines to run, the voice,
updating, what to do when something is off, where one's chats live. `tutor check` lists what a Mac still needs
with the line to run for each. Linux is said not to build any more.

**Pushed.** `tutor-app`, and `main` fast-forwarded to it, on the user's word. Every unpushed commit was scanned
first; what had been read out of a program installed on this Mac was removed from the unpushed history (the
commits were rewritten before they were ever public).

**Not tried.** A second machine; a fresh `npm install`; Intel; an older macOS.

## 2026-11-29, later: "how does he know about that?"

**Asked.** A fresh chat on orthogonality said "You've met this sum: it's the dot product, the same multiply-and-add
your neurons do with inputs and weights." The user had not mentioned neural networks in that chat.

**Found.** The note that goes with every question held "is building a neural network by hand", written by the
tutor from eleven of the user's own questions between 19 and 24 October. The plan of the lesson says "bridge to
their neurons". The prompt asked for it: "in a fresh chat … go by their background in `<memory>`". Yesterday's
fix stopped past lessons leaking through the note and left the learner's background in it.

**Changed.** The prompt: the note is how to teach this learner and nothing about their life or knowledge; in a
fresh chat the tutor knows nothing of what they have studied or built; never "you've met this" or "your"
anything of theirs outside this chat or a course's map. `.tutor_cache/prompt.md.backup-2026-11-29-profile` is the
prompt before.

**Checked.** The same question in a scratch copy, twice (opus/high): with the note as it is, and with its three
personal lines taken out. Neither lesson mentions neurons, networks, code or anything the learner is said to
know. One run each. The user's own note is untouched: whether to remove the three lines is asked.

## 2026-12-01: the working, small; a pointer the parser never read; the user's voice as the default

**Asked.** After two days of use: when the tutor calculates, it need not walk through every tedious step, but the
working should be on the stage, small, so the mind can see the step is true and move on; "this is only an example,
I don't want it to start spamming it left and right." Then: fix it, push to GitHub, and make the default voice
there the one in use now.

**Found.** In the user's hex lesson the stage showed the claims the voice made ("12 × 16 = 192") and not how they
come about. The stage could already show working small (a labelled brace under a term, a label at a cell); the
tutor had no habit of it. And, in a frame of the test lesson: `[M[0][2]]C` stood in the subtitle as written. The
parser of a pointer read one bracket inside it, so every pointer at a cell of a grid since the pointing habit
(which taught exactly that form) was left in the sentence as words, shown and spoken.

**Built.** The habit ("A calculation you skip is still there to check, small", with its reason and its limits:
once or twice an answer, often not at all) and the toolbox move "The working of a step you skip, small" (33
moves). The parser takes any number of brackets inside a pointer, with a test that plays the form in a sentence.
A new install starts on Tyler at 0.95.

**Measured.** The hex question asked again in a scratch copy, three steps, one run: 0, 1 and 2 small workings
("256 + 160 + 3", "120 + 72 = 192", "960 + 32 = 992"), none read aloud, 227, 184 and 253 words. Two of the three
appeared a sentence after the result was said: the wording was tightened and not run again. Tests: 89 -> 90
engine cases; golden 99.6 / 97.3 over 53 scripts, no row changed; check 127; toolbox 33; the node suites pass;
append the 4 known artefacts.

**Later the same day: for a friend's first run.** The user asked for the repo's link, whether it is public (it
is: checked without signing in), and for a place in the interface to put a key, since a friend is getting it.
Settings now has a Voice key field: the key is checked with Inworld, kept in `.inworld_key` for this user only,
and never sent back; the stage reads it when its voice is next set. Settings shows a line for each thing still
missing (Claude Code, ffmpeg) and the Settings row carries a dot until Claude Code and a key are there; the note
on the learner is titled "How the tutor teaches you". Tried in a scratch copy with made-up keys only: a refused
key is not kept, a request from another site is turned away, the saved and offline cases are tested with
Inworld's answer stubbed. A real key through the field, and a second Mac, are untried. No field for an
Anthropic key: the tutor answers through Claude Code's sign-in, and a billing path that cannot be tried here
was not shipped.

## 2026-12-04: a friend's first run: every question failed at once

**Reported.** A friend had the tutor running on their Mac, and every question failed instantly with
"error_during_execution", with a full diagnosis: their Claude Code has a plugin with a SessionStart hook, so it
sends events carrying a session id as it starts; the chat keeps any id it sees; the warm Claude is started
without the thinking level, never matches the first turn's, and is replaced by one started with `--resume` on
that id, under which nothing was saved; the failed result's id is kept too, so the chat stays broken.

**Checked.** All of it holds. The real Claude Code, asked to resume an id that does not exist, answers in a
moment with a failed result whose `errors` say "No conversation found with session ID …" and whose `result` is
empty, and which carries a session id. On this Mac nothing is sent before the first message (no such hook), which
is why it never showed here. With a stand-in for Claude Code that behaves as the friend's does
(`tests/fake-claude.mjs`), the tutor before the fix failed three questions of three on a first run.

**Fixed** (written from the diagnosis; the friend's patch file was not at hand). An id is kept only from an
assistant's message or a result that did not fail (`savedSession`); a resume that finds no conversation
(`lostSession`) drops the id and asks the same thing once more as a new conversation, in the chat, in the
lecture calls and in "pause and ask"; a failed result is reported in Claude Code's own words (`failure`); a
process's events write to the chat it was started for. The warm Claude is started with the thinking level, so it
is the one that answers.

**Measured.** With the stand-in: a first run answers three questions of three on one process, and the third
remembers the first two; a chat holding an id that is gone answers on its next message from one new process.
With the real Claude Code on this Mac, in a scratch copy: a first question answered by the warm process (first
text after 7 s on a two-sentence question), and a follow-up that says what was asked. `tests/claude-session.mjs`
(10 checks) is in `make test`; the other suites pass.

**On the way.** The scratch folder's build helper had been cleaned away by the system and a run tested a stale
copy of the server: the helper is now `tools/scratch-copy.sh`, in the repo.

## 2026-12-04, later: a second friend's run, on macOS 14

**Reported** (the summary their Claude wrote; the patches were not at hand). The guide got them a working tutor on
macOS 14 with two workarounds: Homebrew had no ready-made Node for that macOS and building one failed, so Node
came from nodejs.org; and the app's icon step failed, because the Swift compiler in their Command Line Tools did
not match its SDK. Two faults in the tutor's own code: questions failing (their Claude Code has a plugin that
runs at start-up: the session fault of the entry above, pushed the same day), and "Settings not saving, unless a
question is sent right after". On a copy every suite passed there; the notes test failed only because `pdfinfo`
was missing; and the README did not name the `npm install` in `tools/notes` and `chat/mcp`.

**Checked.** All of it holds.
- Settings: the model and the thinking level had no line that sent them. They went to the server with the next
  question (`/api/send`), and every `load()` of the page (another chat, a new chat, a restart) put the server's
  old ones back. In a scratch copy, a fresh install: choose Opus and "long" in Settings, ask the server: Sonnet
  and "quick", and no `settings.json`. The voice turned off was never written at all, so it was back on at the
  next start.
- The icon: `swift app/make-icon.swift` ran inside the install under `set -e`, so a failure there ended the
  install with the app in place but unsigned and unregistered.
- Lectures: `chat/lecture/package.mjs` imported the notes printer as it loaded, and through it `marked` and
  `puppeteer-core`; on a clone without `tools/notes/node_modules` every `tutor lecture` command, and every job
  the Lectures page starts, ended in "Cannot find package 'marked'". `tutor mcp install` already fetched its own.
- `pdfinfo` and `pdftotext` (poppler) are also what a course or lecture reads a PDF with: without them the page
  count is 0, and a PDF over 100 pages is sent whole instead of as its text.

**Fixed.**
- `chat/settings.mjs`: what a request may change (`choices`), read and written in one place. `POST
  /api/settings` takes the model and thinking level as they are chosen; `/api/voice` and `/api/send` go through
  the same `choose`. The voice turned off is kept (`mute`); `--mute` silences one run and is not written.
- The icon's picture is in the repo (`app/icon.png`, what the script draws) and the install only cuts it to
  size with `sips` and `iconutil`; if that fails the app gets a plain icon and the install goes on.
- The printer is imported when notes are written, before Claude is asked; a missing package is answered with
  "make notes", in the lecture command and in the MCP `notes` tool. `make notes` and `make mcp` fetch the extras.
- `tutor check` lists poppler and the notes printer as optional and names nodejs.org beside Homebrew; the README
  says what an older macOS needs, which installs are extras, and that settings are kept as chosen; the notes
  test counts pages in the PDF itself.

**Measured.** The same run of the hidden app in the scratch copy, before and after: "the server has sonnet/low"
and no file, against "opus/high" and a file; a second start opens on Opus and "long"; the voice turned off is
off at the third start; a run with `--mute` writes `mute: false`. The icon step alone against a scratch bundle
gives the same 398,978-byte file as the installed app's. New checks fail on the old code: the Settings dialog's
controls without a sending line (model, effort), and lecture mode loaded without the printer's packages. All
suites pass in the copy (90 engine cases, 127 scripts, golden 97.3 over 53, toolbox, lecture 14, courses 41,
notes 6, MCP 11 and 6, session 10, talk 18; `make append` with its four known differences).

**Not done.** `app/install.sh install` was not run here (it quits the running app, and the user was in a
lesson); nothing is confirmed on either friend's Mac. A friend who patched locally meets a conflict on pull.
