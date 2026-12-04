# Handoff: a map of the visual tutor

Read this first. It describes the project as it is now: where things are, the rules, how we work, what bites, and
what is open. The dated story of how it got here (what was tried, measured, kept or dropped) is `docs/history.md`.

**Keep this file current.** Each session ends by updating it (see `CLAUDE.md`): change the map where the code
changed, add gotchas, move finished items out of "Open", and add a dated entry to `docs/history.md`.

Last updated: 2026-12-04, later (a second friend's run, on macOS 14: a model chosen in Settings was gone at the
next chat, because it was only kept when a question was sent: every choice is now kept as it is made; the app's
icon is a picture in the repo, so installing needs no Swift compiler; lecture mode loads without the notes
printer's packages; `tutor check` and the README name the extras). Before it, the same day (a friend's first run failed on every question: their Claude Code has a start-up hook, and
the chat kept a session id nothing was saved under; only saved ids are kept now, a chat whose session is gone
starts a new one and asks again, and the warm Claude is started with its thinking level, so it is used). Before
it, 2026-12-01, later (for a friend's first run: Settings takes the voice key, says what is still missing
and carries a dot until it is set up; pushed). Earlier that day (after two days of the user's own use: the working of a calculation the voice skips is shown
small on the stage, on trial; a pointer at a cell of a grid, `[M[1][0]]`, was never parsed and stood in the subtitle
as words: fixed; a new install starts on the user's voice, Tyler at 0.95; all of it pushed, `main` included).
Before it, 2026-11-29, later (a fresh chat told the user "you've met this sum … your neurons": the profile held
that they are building a neural network, and the prompt said to go by their background; the profile is now only
how to teach them, and the tutor is told it knows nothing of what they have studied or built). Before it (everything is on GitHub and `main` there is the current tutor: a friend clones, builds and
runs it from the README's "Getting started"; `tutor check` says what a Mac still needs; a Mac without Claude Code is
told so instead of the server dying). Before it, small hours (the tutor is taught to point as it talks, on trial: a habit in the prompt, the
worked example and the toolbox's first move, and a pile or a group can now be pointed at by its name; on two real
questions the sentences it points in went from 13% and 19% to 38% and 47%). Before it, past midnight (the pointer, second build: the user's first lesson with it was "completely
off"; it now goes only where the voice plainly is: a grid by its cells, a guess only into a thing that is new or
being read aloud, and it lets go a moment after its sentence; `markup/finger.cpp`; the audit, the research and
both builds are in `reports/Pointing audit 2026-11-28.md`).
Before it that night (a lesson on expectation said "that's too many dots to draw": three defects of
ours were behind it and are fixed: computed text inside quotes was quoted twice and thirteen lines of the answer were
dropped; a marker under a number line shrank the whole stage to 0.6; a pile of more than fifty samples ran off the
top. What the tutor should do when there is more than the stage can hold is proposed and waits for the user's
yes; the branch is on GitHub). Earlier that evening (the app opened from the Dock or Spotlight showed a blank page: macOS gives it a
bare `PATH`, so it now sets its own from `TUTOR_PATH`, and it says in its window why it cannot start; the lesson
talks plainly, on trial: "Talk like a person" and the frame said out loud in the prompt, a worked example,
`tools/eval/talk.mjs` to count it; a fresh chat starts clean: the profile holds who the learner is, never past
lessons; the interface redone with real icons and a chat list that scrolls). Earlier the same day (the user's
first day with the app: typing lagged, fixed, 62 ms to 1 ms a round trip; and the lesson "didn't talk like a
normal person": audited and researched, `reports/Plain talk audit 2026-11-28.md`). Before that, 2026-11-27 (the tutor as an app: one window with the stage in it, courses whose chats share files and a map,
the map given with every question, lessons planned whole and played in parts; branch `tutor-app`, plan and what is
left in `docs/plan-app-courses.md`. The same day, before it: the research behind it, `reports/Teaching method audit
2026-11-27.md`); before: 2026-11-23 (the HTTP tool server answers an unknown session with 404 and is kept running by launchd; before: 2026-11-17 (what the voice names arrives on its word, for every kind of thing: a formula is written
term by term, and boxes, arrows, labels, code come in on the word that points at them; the opening picture comes
in with its first sentence, never ahead of the voice; `markup/pace.cpp`, `chat/beats.mjs`, the prompt's "say a
thing only while the stage is showing it arrive", safer pointing; branch `followable-lessons`, not merged).
Before that, 2026-11-16: the follow-along audit (`reports/Follow-along audit 2026-11-16.md`).

## 1. What it is

A live AI tutor in the spirit of 3Blue1Brown. The learner asks a question in the browser, and Claude answers by
speaking (Inworld text-to-speech) while drawing on a stage window (`./tutor`, C++20 + raylib 6).
- Claude writes a small declarative markup called **Dan** (files end in `.dan`): `mark`, `link`, `morph`, `focus`,
  `Say:` with `|cue|` words, schemas, formulas, a camera, fields, 3D.
- **Claude never gives pixels.** The engine owns layout, timing, colour, scales and the camera numbers.
- The stage plays the lines while Claude is still writing them, one beat at a time.
- The chat server (`chat/server.mjs`) runs one persistent `claude -p` per chat on the user's subscription.

## 2. Running it

```
tutor                 # build if needed, open the tutor on the last chat (bin/tutor, linked from ~/bin)
tutor new             # a fresh chat
tutor claude          # the tutor in the background + Claude Code in the repo (--dangerously-skip-permissions)
tutor restart | stop | log
tutor check           # what this Mac still needs (compiler, raylib 6, Node 22+, Claude Code, MathJax; optional: key, ffmpeg, poppler, the notes printer, the app)
tutor app install     # the tutor as an app in ~/Applications (Tutor.app): one window, the stage inside it
tutor app             # open it. Once installed, tutor, tutor new, restart, stop and the MCP tools all mean the app
tutor write [f.dan]   # a playground: an editor in the browser, the stage beside it; what you type plays as you type
tutor lecture new F… [--minutes N] [--ask "…"]   # plan a lecture from files (PDF, md, JSON, code, images)
tutor lecture build|notes|voice|play|show|list [ID] [--parts 3,5]   # also: Lectures in the browser (/lectures)
tutor claude --tools              # Claude Code with the tutor's MCP tools, this session only
tutor mcp install [-y]            # Claude Code (every session) and the desktop app get the tools, locally
tutor mcp web on|off|status       # the tools for claude.ai in the browser: Tailscale Funnel + a secret URL
```

- **The app** (`tutor --app`, `app/`): the engine binary is the app. Its window holds a web view (the interface,
  `chat/index.html`, served by the chat server) and the stage's own view placed over the page's `#canvas`
  element; it starts the chat server as its child (`node chat/server.mjs --app`, which talks to the stage over
  descriptors 3, 4 and 5 instead of starting one), starts it again if it dies, and stops it on quit. `Tutor.app`
  is the engine copied into a bundle whose `Info.plist` carries `TUTOR_HOME` (this repo) and `TUTOR_PATH`, the
  `PATH` of the terminal it was installed from, which the app makes its own `PATH` as it starts (so `node` and
  `claude` are found from the Dock). `make`/`tutor` keep the app's copy of the engine current (`app/install.sh
  refresh`); a running app gets a new engine at `tutor restart`. The window is never blank: while the server
  comes up it says "Starting…", and when it cannot start (no `node`, the port held by something else) or dies,
  it says so with the reason and the end of the server's log (`.tutor_cache/server.log`, kept across starts). In a plain browser the same page works with the stage in its own window, as before.
- **Courses** (the sidebar): a course holds its files (added once, there for every chat in it), its **map** and
  its chats; a chat outside any course has a small map of its own. A map is the one question, the parts and
  which are done, the picture each idea is drawn in, the notation. Both maps go to Claude with every question
  and come back through ```map and ```course blocks. A course page builds the map from the files in one call
  (`chat/course-prompt.md`), and the learner can edit it. Data in `chat/courses/<id>/` (gitignored).
- In Settings: model, thinking level, voice on/off, which voice (Inworld's 166 English voices) and speed.
  Each is sent and written to `chat/settings.json` the moment it is chosen (`chat/settings.mjs`; the model and
  thinking level through `POST /api/settings`, the voice through `/api/voice`). The voice turned off stays off
  at the next start; `--mute` silences one run and is not written.
  A new install starts on the voice the user teaches with: Tyler (`markup/tts.hpp`), at 0.95 (`chat/server.mjs`).
  **Voice key**: pasted in Settings, checked with Inworld, kept in `.inworld_key` for this user only (mode 600),
  never sent back to the page (`chat/voice-key.mjs`, `POST /api/key`, which answers only this page's own origin);
  the stage reads the key again when its voice is set (`Engine::setVoice`), so the app speaks without a restart.
  Settings also shows a line for each thing a new user still lacks (Claude Code, ffmpeg; `setup` in `/api/info`)
  and the sidebar's Settings row carries a dot until Claude Code and a voice key are there.
- **Save video** (browser header): the whole lesson as an mp4 with the narration, in `~/Movies/Tutor`, named after the
  chat. `tutor F --record out.mp4` renders in a hidden window as fast as it can (no key hints, no dictionary caption);
  the voice comes from the disk cache when the lesson was spoken before.
- **Lectures** (`chat/lecture/`, page `/lectures`): plan (one call: outline + bible) -> the learner reads/edits it ->
  build each part (write, `--check` fixes <=3, a separate reviewer call on frames, rewrite below 4/5 <=2, keep the
  best) -> `lecture.dan` + `index.json` -> `--prepare-voice` -> notes (`notes.md` -> `notes.pdf`). Everything in
  `chat/lectures/<id>/` (the user's data, gitignored). Play: `tutor lecture play` runs `chat/lecture/player.mjs`:
  typing asks, an answer after a part's closing question is checked; both become an aside on the same stage.
  Keys: `←` back a sentence, `shift ←/→` parts. Unfinished lectures play as a preview of the parts built.
- **From any Claude chat** (`chat/mcp/`): an MCP server over stdio, thin over the running tutor's HTTP API
  (it starts `chat/server.mjs --no-open` if needed). Tools `show` (brief → `/api/send` with `handoff: true`,
  returns at the first spoken sentence: clients time a call out at 60 s), `ask`, `stage`, `notes`, `lecture*`.
  The chat's Claude writes a brief, never Dan; `.claude/skills/tutor/SKILL.md` tells Claude Code when and how.
  On this Mac they need no network: Claude Code has them at user scope (`claude mcp get tutor`; the user's call
  on 2026-11-23, replacing "on demand only"), the desktop app through `claude_desktop_config.json`, both written
  by `tutor mcp install`. Only claude.ai in a web browser needs the public path below. The browser: `chat/mcp/http.mjs` (Streamable HTTP with sessions, only `/mcp/<token>` answers; token in
  `.tutor_cache/mcp-token`) shared by Tailscale Funnel (`chat/mcp/web.sh`); the URL is added once in claude.ai
  as a custom connector (authless is allowed; the token path is the secret). `tutor mcp web on` is said once: the
  server is a launchd agent (`com.tutor.mcp-http`, KeepAlive, starts at login), not a nohup'd process. A request
  naming a session the server does not know (dropped after 12 h quiet, or from before a restart) is answered
  **404**, which is what makes an MCP client start a new session by itself; it was 400, and the connector then
  stayed dead until reconnected by hand. Every request leaves one line in `.tutor_cache/mcp-http.log` (time,
  method, session known/unknown/new, status; never the token), so "the connector stopped working" can be read off:
  no line at all means claude.ai never reached this Mac.
- **Notes to print**: `node tools/notes/notes-pdf.mjs notes.md [out.pdf]`: LaTeX (MathJax) + mermaid, printed by
  Chrome via puppeteer-core (`cd tools/notes && npm install` once).
- **Images, PDFs and text files**: paste, drop, or 📎 in the browser. They are kept in the chat's `attachments/` folder and sent
  to Claude with the message as image / document blocks (photos scaled to 1600 px in the browser), with an
  `<attachments>` note in the context.
  The choices are remembered in `chat/settings.json` (gitignored); flags given to `tutor` win.
- **After changing the engine, the prompt or the server, run `tutor restart`.** `bin/tutor` rebuilds the engine
  first, and the server relaunches the stage.

The engine by hand:

```
make                                  # ./tutor
make tex | notes | mcp                # npm packages, each once: MathJax (needed); the notes printer and the MCP SDK (extras)
./tutor scripts/zoom.dan [--mute]      # play a script
./tutor F --check                     # decodable? lints (layout:, binding:, zero:, tex:, hook:, pointing:) + score
./tutor F --readback                  # the scene as markup
./tutor F --snapshot OUT --at 3,8,end # PNG frames from a hidden window
./tutor F --layout-report -           # JSON: layout score every 0.5 s, worst moment, label flips, the timeline (say/end/tex)
```

Regressions, run after every engine change:

```
make test       # unit tests: place, viz (incl. 3D maths), script parser, engine; python blocks; beats; courses; talk
make check      # --check over scripts/*.dan (prints ok/FAIL)
make golden     # layout score per script vs tests/golden/*.json (--save re-baselines, only on purpose)
make append     # streamed playback == whole playback
node tests/toolbox.mjs   # every toolbox move in chat/toolbox.md still plays clean
node tests/compute.mjs   # python blocks
node tests/courses.mjs   # courses, the map as the interface reads it, course files, planning over a stub, the theme
node tests/claude-session.mjs   # which session ids are kept, a session that is gone (over tests/fake-claude.mjs)
node tests/lecture.mjs   # lecture mode without Claude: outline checks, packaging, the joined lecture plays
node tests/notes.mjs     # notes to PDF
node tests/mcp.mjs       # the MCP tools over a stub of the tutor's API
node tests/mcp-http.mjs  # the HTTP tool server's sessions: an unknown session is 404, and a new one then works
```

Measuring with Claude in the loop (`tools/eval/`):

```
node tools/eval/run.mjs --variant full --prompts prompts-broad.json --out DIR   # Claude writes scenes
node tools/eval/judge.mjs --out DIR --variants full --rubric v2                  # a judge scores frames 1-5
node tools/eval/sentences.mjs --out DIR                                          # is each spoken claim shown?
node tools/eval/pacing.mjs --out DIR --variants full-opus-xhigh                  # the beat after a formula step (rests, gaps)
node tools/eval/talk.mjs FILE…                                                   # does it talk like a person? a chat's messages.jsonl or a scene
node tools/audit-sessions.mjs [--last 8] [--frames DIR]                          # replay the user's real chats
```

Question sets: `prompts-broad` (44, every subject), `prompts-types` (question types), `prompts-3d` (24 spatial,
12 that only tempt 3D), `prompts-compute` (python), `prompts-novel`, `prompts-algebra` (20 derivations, for pacing). The judge's noise is about ±0.15, so run twice
before believing a small difference.

## 3. The axioms

The project's founding rules. Every change must keep them; say so when a proposal bends one. They are enforced in
code and listed in `README.md` ("Axioms, enforced").

1. **Identity.** No delete. A re-mark updates in place; a morph from a wrong value animates from the real one.
2. **Structure.** Shared baselines and scales, fixed for the whole script by a prescan; they never jump.
3. **Zero.** Nothing in the picture without a meaning: unrelated things never share a colour, and two things share
   ink only when the script relates them (`of=`, `on=/in=/over=`, `at=`, a name and its thing, data on one plot).
4. **Continuity.** Every change is an eased morph; things grow in, links draw, focus fades.
5. **Bounded focus.** `focus` lights one thing for one sentence, then everything returns.
6. **Decodability.** `--readback` prints the scene in the same vocabulary; `--check` re-parses it to the same scene.

And the rule that follows from them: **position comes from structure.** Placement words (`region`, `below`,
`left-of`, `pos`, ...) are retired and ignored with a lint. Columns come from links, order from declaration,
lanes from groups. Anything new is generated *before* the engine sees it (python blocks write plain lines), so the
engine stays the only author of pixels.

## 4. The code

| where | what |
|---|---|
| `main.cpp` | CLI: play, `--check`, `--readback`, `--snapshot`, `--layout-report`, `--stdin` (the live mode the chat uses), voice flags |
| `markup/script.*` | the parser: verbs, kinds, schemas, `[id]` pointers and `{expr}` in Say |
| `markup/engine.*` | model and timeline: steps, cues, morphs (`Active`), history, readback, lints, the prescan, the instant **shadow** engine (values known before they are spoken), key sets `kPositional`/`kTextKeys`, the **rest** after a formula step (`kRest`, `quiet_`, `restDue_`) and the `timeline` log |
| `markup/layout.cpp` | per-frame layout: ranges, the formula band (`layoutBand`, `bandFit`), schema layouts, pointers and attachments, easing, `fitStage` |
| `markup/placement.cpp` | engine side of placement: `picture()` (all ink for the checker, with regions and view frames), labels, link geometry |
| `markup/place/*` | pure C++, unit-tested: `flow` (layered graph layout), `qp`, the label placer, the exact checker (`check.*`), springs |
| `markup/space.cpp`, `markup/viz/space.*` | 3D: one CPU projection (`viz::Space::project`), shapes, the camera in words, painter's-order drawing |
| `markup/render.cpp` | drawing only, reads layout results |
| `markup/annotate.cpp`, `area.cpp`, `fields.cpp`, `trails.cpp`, `camera.cpp`, `controls.cpp` | notes (brace, enclose, ...), area diagrams, fields, trails, the 2D camera, learner sliders |
| `markup/pace.cpp` | **a formula read aloud is written by the voice**: what arrives waits for the word that says it (`wantPace`, `planPace`, `readOn`, `tickPace`), a late cue fires where the reading starts (`cueWhereRead`), and which spoken numbers and letters are algebra being read (`readsAlgebra`) |
| `markup/finger.cpp` | **the pointer, the teacher's finger**: one dot with a short tail that leaves for a thing a moment before its word (`leadFinger`), draws it once or twice and stays on it, moving slowly, until the next pointing or a moment after its sentence ends (`pointTo`, `tickFinger`); the way it keeps to on a thing, by the thing's shape (`fingerPath`, `roundLoop`); the cells a re-mark changed (`cellsChanged`); which guesses do not take it (`inPassing`) |
| `markup/binding.cpp` | "words vs picture": `binding:` lints and **pointing ahead** (a spoken number or name gets a pointer) |
| `markup/expr.*` | expressions, compiled for fields |
| `markup/tts.*`, `markup/tex.*` | Inworld streaming TTS (48 kHz, sentence context, disk cache); LaTeX through `tools/tex` (MathJax) |
| `chat/server.mjs` | the chat: settings, fence parser (```plan / ```scene / ```python / ```memory), beats to the stage, SSE transcript, interrupts, background `--check` fed back next turn |
| `chat/beats.mjs` | what goes to the stage and when, as a scene is written: a sentence is announced (`#!voice`) the moment it is written, its beat (the sentence and the lines after it) is sent when the next sentence is written, and the opening picture goes with the first beat (`tests/beats.mjs`) |
| `chat/courses.mjs`, `chat/course-prompt.md` | courses: the store (`chat/courses/<id>/`: `course.json`, `map.md`, `files/`, `files.json`), `parseMap` (the question and the parts with their state, for the interface), course files a question names, what a turn is given (`courseContext`), and planning a course from its files in one call |
| `chat/settings.mjs` | what is chosen in Settings: read at start, which fields a request may change (`choices`), written when one does |
| `chat/voice-key.mjs` | the voice key: read from `.inworld_key` or `$INWORLD_API_KEY`; saved from Settings after Inworld has taken it (a refused key is not kept; offline it is kept and said to be unchecked) |
| `chat/theme.mjs` | the interface's colours: the desktop's theme when it has one (`~/.config/desktop-rice`), else the stage's own |
| `chat/icons/` | the interface's icons: Lucide (ISC, its `LICENSE` beside them), one SVG each, put into the page by the server (`"__ICONS__"` in index.html; `ic(name)` draws one). A new icon is a new file there, never a drawn shape or an emoji |
| `tools/eval/talk.mjs`, `tests/talk.mjs` | how a lesson talks, counted from its spoken sentences: the share that read symbols or an equation aloud and where the first one is, "you/we/I" and contractions per 100 words, questions; for a scene also how much it points as it talks (`pointStats`: sentences with a pointer the tutor wrote, pointers at a part, "this" and "here" said with no pointer) |
| `app/shell.mm`, `app/shell.h` | the app's window: the web view, the stage's view over the page's canvas element (the page says where through a script message), an Edit menu (a web view copies and pastes only through one), file and confirm panels, and the server started as a child with its pipes on the stage's stdin, stdout and stderr |
| `app/install.sh`, `app/Info.plist`, `app/icon.png`, `app/make-icon.swift` | `Tutor.app`: built around the engine, signed for this Mac, its icon cut from the picture in the repo (the script draws that picture: run it and commit the result when the drawing changes); `refresh` after a rebuild, `uninstall` |
| `chat/system-prompt.mjs` | builds the system prompt (shared with the eval): `chat/prompt.md` + README's language section + `chat/examples/` + `chat/toolbox.md` |
| `chat/compute.mjs` | sandboxed python blocks (`sandbox-exec`), output written into scene lines |
| `chat/explain.mjs` | pause and ask: `?...` answers about the paused frame in a second window |
| `chat/ingest.mjs` | the learner's files: kind, Claude content blocks (text files as `<file>` text, PDFs as documents), PDF text by page, a lecture length from the size |
| `chat/lecture/` | lecture mode: `store` (folders), `plan` (+`plan-prompt.md`), `build` (+`part-prompt.md`, `critic-prompt.md`), `package` (join, notes via `notes-prompt.md`), `player` (live play, asides), `routes` (browser API; jobs run as detached `cli.mjs` processes with `job.log`/`job.pid`), `cli` |
| `chat/lectures.html` | the Lectures page: upload, plan, edit, build, play, notes |
| `chat/mcp/server.mjs`, `http.mjs`, `install.mjs`, `web.sh` | the tutor as MCP tools for other Claude chats (stdio, and HTTP for the browser); desktop app registration; Funnel on/off |
| `tools/notes/notes-pdf.mjs` | markdown notes -> PDF (math lifted past markdown, MathJax SVG, mermaid, A4) |
| `chat/index.html` | the interface (one page, no build step): sidebar of courses and chats, the chat with the stage's pane, the lesson's question and parts, Continue; a course's page; the transcript as a pane (the app) or the page (a browser); settings |
| `tools/write.mjs`, `tools/write.html` | `tutor write`: the Dan playground. Whole lines go to `tutor --stdin` as typed (appended at the end; an earlier edit reloads the unchanged prefix, `#!interrupt`s it and plays the rest); a panel shows `--check` lints, the score and the readback; examples and toolbox moves load into the editor. Files in `playground/` (gitignored) |
| `README.md` | the language reference. **Between "## The language" and "## The dictionary" it is part of the prompt**: editing it changes what Claude writes |
| `tools/eval/`, `tools/audit-sessions.mjs`, `tools/compare-commit.sh`, `tools/mine/` | measuring, replaying real chats, A/B against an old commit, mining 3Blue1Brown's code |
| `reports/`, `research_notes/`, `docs/plan-*.md` | research write-ups with sources, per topic |

Layout per frame (`Engine::layout`): ranges, then the band of formulas, then the schema layout of bodies, then
pointers and attachments, then easing, then labels. Drawing only reads the results, and the checker sees the same
boxes. The window is the video frame (1280x720) plus a caption band under it (`kCaptionBand`, 110 px: subtitles,
the typing bar, the dictionary line), so 1280x830 in all, in snapshots and saved videos too. Stage
`{40,66,1200,614}`, slider row at y 700. With a plot on stage the plot keeps at least 60% of the stage's height
(`kPlotShare`, layout.cpp): a taller band of formulas has the whole stage drawn smaller instead.

The frame in a pane (`rm::fitFrame`, `beginFrame`, `beginClip`, `inFrame`, rm/raymanim.cpp): everything is still
laid out, checked and recorded in the 1280 x 830 frame. In the app the whole frame is drawn through one transform
(scaled to fit the pane, centred), clip rectangles go through `beginClip` (never `BeginScissorMode` directly) and
the pointer through `inFrame`. Outside the app the scale is 1 and nothing changes.

A formula read aloud (`markup/pace.cpp`): when a line brings a formula (a new `tex` mark, or new glyphs of one that
stands) and the sentence that follows (or the rest of the one speaking, for a cue) says two or more of its numbers
and symbols, in order, within four words of each other and with the signs it says between them, what arrived is
held back and each term comes in on its word, lit for a moment; what the sentence does not read comes in when it
ends, unless the next sentence reads on. The formula's place is kept from the start (layout and the checker's
boxes do not change). Anything that points at a waiting part brings it in (`revealRef`: `indicate`, an annotation's
`of=`, `focus`, a `send`'s source at once and its target on landing); `skip` and `interrupt` bring everything in.

The same for every other thing (`wantWord`, `decideWords`, `waitsForWord`): a mark or link brought by an un-cued
line between two sentences is undecided until the next sentence is known; if that sentence points at two or more
of the new things (`[id]`, a pointer ahead for a name or number said, `{id}`), each waits at `appear` 0 and
arrives when its pointer fires (`revealRef`), or when the sentence ends. What hangs on a waiting thing (a link's
ends, `at=`/`on=`/`in=`/`over=`/`of=`) waits with it. One new thing, and things the sentence does not point at,
come in as the sentence starts. **This is the user's rule (2026-11-17): what the voice says arrives on its word
for everything on the stage, not only algebra.** Build and check follow-along changes on a non-formula case too.

The opening picture is no exception (the user's call, 2026-11-17: "hold it"). Live, the chat server keeps the
lines before a scene's first sentence and sends them with that sentence's beat (`chat/beats.mjs`), so the stage
shows the question and the breathing dot until the voice starts, never a finished picture waiting for it. The
engine then treats the opening like any other new things: what the first sentence names (two or more) arrives on
its word, the rest as the sentence starts. One guard (`nothingToSee`, `kLead`): when nothing else is on the stage
and the first name comes more than six words into the sentence, nothing waits, for a formula read aloud too; the
voice would otherwise talk over an empty stage ("every layer does exactly this ... for A times x").

The pointer (`markup/finger.cpp`; the user's rule, 2026-11-28: "it cannot just be a static box, because it leaves
the eyes open"). One dot with a short tail. What sends it: `[id]`, `{expr}`, `indicate`, a `send` landing; one
thing that arrives or changes on a cued word (for an array, the cells a re-mark changed: `cellsChanged`; a
slider does not, and a crowd of things on one cue makes it let go); a group by its name and all the things of
one category by the category (`[game]`: `manyBox`, the pointer's alone to show, no pulse); and a guess (pointing ahead), but only when
the voice is plainly on the thing: it is new with the sentence (`fresh_`, in the shadow), or is being read aloud,
or already has the pointer in this sentence (`inPassing`). A name said in passing gets a quiet line under it and
the pointer does not move. The script writes nothing new. It sets off `kLead` (0.32 s) before its word, from the
voice's own word times, and is there on the word. Its way is the thing's shape (`fingerPath`): along a link, an
arrow or a curve; round a drawn shape's outline; under one long line of writing; round anything that is its box,
whole (a cell, a card, a grid by its cells: `roundLoop`); and only for a thing whose box is not its shape (a
plane or a surface in space) a hand-sized loop in its middle. "X" said of `X = 1` is the letter, "A" said of
`A = (a matrix)` the matrix (`pointRef`). It draws the thing quickly once or twice, then moves on it slowly,
rides along if the thing moves, and lets go `kAfter` (1 s) after the last word of the sentence it was sent in (a
Say line can hold several sentences), when the next pointing takes it, or when its thing goes. It is not ink:
nothing for the checker, nothing in the readback, none on an instant engine. The pulse (`Mark::pulse`, 1.1 s) is
still kept as state: tests read it (`pulsing`), and it draws the two quiet marks (`drawPulses`).

Timing between sentences (`Engine::update`): a sentence that changed a formula rests `kRest` (1 s); a line that
changed the picture after the talk began holds the next sentence until the stage has been still for `kSettle`
(0.6 s), for at most `kSettleMax` (1.6 s). A change that landed while the voice was still speaking holds nothing.
The real voice already leaves about 0.56 s between sentences (0.37 s of silence at the end of each Inworld clip,
0.15 s from the engine): muted runs (`--layout-report`, tests) have no such gap, so never read pacing off them.

## 5. How we work

The user's process, and what has worked:
1. **Research before building, widely.** Papers, docs, real source code (3Blue1Brown's repo, manim, Graphviz/ELK),
   forums, and other fields: linguistics, cartography, typesetting, film, perception, chemistry depiction. Write it
   up in `reports/` or `research_notes/<topic>/` with sources. Mark claims not checked against a source.
2. **Plan, and say which axioms the plan touches.** For big changes, present the plan and wait for a yes.
3. **Measure first.** Get a baseline on the right question set before changing anything. Pre-register the bar for
   adopting a prompt change (`reports/Idioms A-B preregistration.md` is the model).
4. **Build small, test, iterate.** Each fix gets a test that fails on the old engine. Run the regressions (§2).
5. **Look at frames.** `--snapshot`, then read the PNGs (contact sheets: `montage a.png b.png -tile 2x -geometry
   800x450+3+3 out.png`). **The checker's score is not the user's judgement**: once it said 99.9 while the user saw
   a bad layout.
6. **Commit each milestone** with what was measured in the message, then update this file.
7. **Report plainly.** What improved, what didn't, numbers with their noise. Don't oversell.

Clean, readable code: match the surrounding style (short comments that say why, small named functions), no dead
code, no stubs left behind.

## 6. Gotchas

- **The stage's view lies over the page** in the app: anything of the page that overlaps it is hidden behind it.
  So the stage steps aside while a dialog is open or another page loads (`place()` in index.html, and
  `didStartProvisionalNavigation`), and menus must not drop over the canvas. The top 28 px of the window is its
  (clear) title bar: nothing to click may sit there (`--strip`).
- **Nobody can see the app's window from a shell** (screen capture is refused, and it is two views).
  `TUTOR_APP_SHOT=DIR:SECONDS ./tutor --app --mute --port N` writes the interface (`web.png`), the stage's frame
  (`stage.png`) and where the stage sits (`place.txt`), then quits; composed, they are the window.
  `TUTOR_APP_PAGE="#course/<id>"` opens on a course's page. Clicks and typing in the real window are the user's
  to try. Such a test run keeps its window hidden (it once landed on the desktop of the user at work, who closed
  it); `TUTOR_APP_SIZE=WxH` gives it a size, `TUTOR_APP_JS` a line of JavaScript whose result is written to
  `js.txt`. To look inside the app that is already running, write a folder's path (and a line of JavaScript on
  the next line, if wanted) to `.tutor_cache/look`: within a few seconds it writes the same files there and
  carries on.
- **The app is told where things are when it is installed**: `LSEnvironment` in its `Info.plist` holds the repo's
  path and the installing terminal's `PATH`, the second under the name `TUTOR_PATH`. **A `PATH` written there
  does not arrive**: an app opened from the Dock, Spotlight or Finder gets `/usr/bin:/bin:/usr/sbin:/sbin`
  whatever the plist says (other variables do arrive), so `node` was not found and the page stayed blank; opened
  with `open` from a terminal it worked, which is why the fault could not be reproduced from a shell. To start
  the app the way the Dock does: `osascript -e 'tell application id "com.tutor.app" to activate'`; to test the
  start-up in a copy: `env -i HOME=$HOME PATH=/usr/bin:/bin:/usr/sbin:/sbin [TUTOR_PATH=…] TUTOR_APP_SHOT=… ./tutor
  --app`. If `node` or `claude` move, or the repo does, `tutor app install` again. `GLFW` is inside raylib with
  hidden symbols: `shell.mm` reaches the window through `GetWindowHandle()`
  and tells GLFW about a moved view by calling its delegate's `windowDidResize:`.
- **The app's main thread must never sleep.** A web view needs it for every key and every repaint: sleeping
  between frames of the stage made typing lag (62 ms a round trip; 1 ms once the pause is spent in `shellWait`,
  which keeps dispatching events). The app paces its own frames (`SetTargetFPS(0)`, `frameGap`). The self-test
  is `pump.txt` in a `TUTOR_APP_SHOT` folder: "median worst" in ms; a few ms is healthy.
- **A sleeping display gives no window** (`IsWindowReady` false): the app says so and exits. `caffeinate -u -d`
  before any run that opens one.
- **A fresh chat knows how to teach the learner, and nothing else about them.** The note in
  `chat/memory/learner.md` goes to Claude with every question in every chat, so anything in it is "known"
  everywhere. Twice it leaked: first past lessons ("we did this last time", 2026-11-28), then the learner's
  background: it held "is building a neural network by hand" (from their own questions a month before), the
  prompt said "in a fresh chat … go by their background in `<memory>`", and a lesson on orthogonality said "You've
  met this sum … the same multiply-and-add your neurons do" (2026-11-29; the user: "how the fuck does he know
  about that? He should not know anything"). The prompt's Memory section now keeps the note to how to teach
  (how to talk, which pictures work, how much reminding, what has not worked), says nothing about their life or
  knowledge goes in, and that the tutor never says "last time", "you've met this" or "your" anything of theirs
  outside this chat's own messages or a course's map; a comparison is offered as a comparison. What was covered
  belongs in a map. Do not put "background" back to make lessons more personal. The user's note from before the
  first fix is beside it (`learner.before-2026-11-28.md`).
- **Text a python block computes is written into the scene as the line needs it** (`chat/compute.mjs`,
  `substitute`): bare (`label={sim.note}`) it is quoted, inside quotes that are already there
  (`label="{sim.note}"`, `tex="{sim.sum} per game"`) it goes in as it is. It used to be quoted in both places:
  `label=""1 to 5: 51 games""`, which the engine cannot read, so the line was dropped; the stage then showed
  nothing of what the voice said, and the learner heard "each pile shows its count" over piles that did not.
  When a lesson "shows nothing", read the chat's `stage.log` for `parse:` lines first.
- **`fitStage` asks where each body is going** (its bounds moved by `tpos - pos`), which is only right for bounds
  that follow `pos`. A marker under a number line (`lineMarker`) is drawn at the line's height whatever its `pos`:
  on its first frame (`pos` 0,0) it counted as 500 px below the stage, the scale dropped to 0.6, and the scale
  never grows back within a scene: every label 8 px tall for the rest of the lesson. Any new kind whose bounds
  are absolute needs the same care there.
- **A histogram's column always fits above its line** (`binR_`, `binStep_`, layoutNumberline): the dots shrink to
  2.5 px, and past that (some fifty in a bin) they close up into a solid bar whose height is still the count; the
  checker lets one bin's samples overlap. An empty name (`label=""`, which every mark made by a python `each`
  line gets) takes no room: empty names used to lift each other, each with a white leader line up through the
  title. A python list is still capped at 200 marks (`LIMITS.eachMax`), and each sample is a mark of its own:
  thousands of samples cannot be drawn one by one.
- **Markers under a number line keep their names apart**: a name that would run into an earlier marker's drops a
  row (22 px, up to four), by declaration order so the rows do not swap as markers slide; it reuses `labelLift`,
  which for a marker counts downward.
- **Do not restart the tutor while it is speaking** (`speaking` or `busy` in `/api/info`): the user may be in the
  middle of a lesson. `tutor restart` stops the app, then builds, then opens it: it is away for the whole build.
- **The app's server takes port 4747 back from an old tutor server** (it stops it and tries again); anything
  else on the port is left alone, and the window says which process holds it.
- **A word from the learner while the tutor talks is an interruption** (the model is told what was heard, and
  starts the part over). Continue is hidden until the stage is idle (`speaking` in `/api/info`).
- **Make skips rebuilds after `git stash`/`pop`** (same-second mtimes). Use `make -B` or `touch` the sources.
- **Never rebuild `./tutor` while an eval is running**: the eval runs the binary, and a half-written one fails.
- **Nor while the live tutor runs it.** Build and run the regressions in a copy: `tools/scratch-copy.sh DIR`
  (what git tracks and does not ignore, rsynced; `node_modules` and the key linked in; `make` there; every test
  finds the binary beside itself). A scratch folder under the system's temp is cleaned after a few days, file by
  file: a helper kept only there was gone on 2026-12-04 and a "synced" copy was stale; check the copy has the change. `tools/audit-sessions.mjs --tutor BIN` replays the real chats with any build.
- **Snapshots fail when the display sleeps.** `caffeinate -u -d -t 900 &` first.
- **Never take full-screen screenshots** (one once caught a private window). Use `--snapshot`.
- **`--snapshot` renders offscreen without high-DPI.** Anything about the drawing transform must also be checked in
  the real window: `TUTOR_SHOT=out.png:3 ./tutor f.dan --mute` (a `BeginMode2D` bug once showed only on Retina).
- **An unknown string property becomes a colour category** (`kPositional`/`kTextKeys` in engine.cpp). A new
  positional key must be added there, or it silently turns into a category.
- **The prompt includes part of README.md.** A wrong example there teaches Claude the mistake. Example: `height=`
  and `z=` are positional, so a height is shown with `value={p.z}`, not by itself.
- **Eval caches:** a run that hit a session limit can leave junk. Scan outputs for "session limit" before trusting.
- **Layout feedback loops:** anything that sizes the band from the zoom and the zoom from the band will oscillate.
  The band's need only grows within a scene (`bandNeed_`).
- **`bandFit` must be infinite when no plot is on stage**, or every scene shrinks and the corpus "improves" falsely.
- **raylib's `CheckCollisionLines` writes to its output pointer even when given null.**
- **Name clashes with raymanim globals** (`H`, `W`, ...) in engine code: pick other names for locals.
- **3D:** labels, the placer and the checker all go through `Space::project`; never compute a 3D screen position
  any other way. The fit has a 0.96 margin; an exact fit fails tests on rounding.
- `ANTHROPIC_API_KEY` in the environment makes `claude -p` bill the API; the server warns.
- **The label font is several files** (`loadGlyphs`, rm/raymanim.cpp): each character comes from the first file
  that has it, a later file scaled and shifted to the first one's capital H. Arial Unicode has no ᵀ (it drew as
  "?": "x?Kx"); Arial does. A character no file has still draws as "?": add its Unicode block to `fontCodepoints`
  only if some candidate file has it.
- **Only a session id a conversation was saved under is kept** (`savedSession`, `lostSession`, `failure` in
  chat/lecture/claude.mjs). Claude Code puts a `session_id` on every event. With a SessionStart hook (a plugin's,
  say) events arrive as it starts, before any message is saved, and a failed result carries the id of a session
  that never was. The chat kept any id it saw; the next process was then started with `--resume` on it and failed
  in a fifth of a second with "No conversation found with session ID …", for every later message too (a
  friend's first run, 2026-12-04; this Mac has no such hook, so it never showed here). An id is kept from an
  assistant's message or a result that did not fail. A resume that finds nothing (also a chat older than Claude
  Code keeps sessions) drops the id and asks the same thing once more as a new conversation: the tutor then has
  the map and the stage, not the earlier talk. The text of a failed result is in `errors`; `result` is empty.
  To try it without such a hook: `tests/fake-claude.mjs` first on the `PATH` under the name `claude`, with
  `FAKE_SESSIONS` naming a file.
- **A choice in Settings is kept when it is made, and each control needs its own line for that.** The model and
  the thinking level had no `onchange`: they went to the server only with the next question, and any `load()`
  (another chat, a new chat, a restart) put the old ones back (a friend, 2026-12-04; the user never met it
  because a question always followed). `tests/courses.mjs` reads the Settings dialog and fails if a select or
  checkbox in it has no `onchange` that posts, or posts to a route the server lacks. A new control there gets one.
- **Installing must need nothing a bare Mac lacks.** The icon was drawn at install time by `swift`: on a Mac
  whose Command Line Tools' compiler did not match its SDK that failed, and `set -e` ended the install half-way
  (the app there, unsigned, unregistered). It is now `sips` and `iconutil` on `app/icon.png`, and a failure
  there leaves a plain icon and says so. Never run `app/install.sh install` to test it: it quits the running
  app. Try a piece of it against a scratch bundle instead.
- **What only one feature needs is loaded by that feature.** `chat/lecture/package.mjs` imported the notes
  printer (and through it `marked`, `puppeteer-core`: `tools/notes`, 100 MB, not in the guide) as it loaded, so
  on a fresh clone every `tutor lecture` command and every job from the Lectures page ended in "Cannot find
  package 'marked'". The printer is imported when notes are written, before Claude is asked, and a missing
  package is answered with `make notes`. `tutor mcp install` has always fetched its own packages.
- **Homebrew drops old macOS versions.** On macOS 14 (2026-12) it had no ready-made Node and building one failed;
  the installer from nodejs.org worked. `pdfinfo` and `pdftotext` are poppler's, which the guide did not name:
  without them a PDF's page count is 0, so one over 100 pages is sent whole instead of as its text.
- **Every place that starts `claude` needs an `'error'` handler** (`startError` in chat/lecture/claude.mjs): a
  spawn that fails raises 'error', and unhandled it ends the server. A new Mac without Claude Code, or an app
  installed before it, is the first thing a friend meets. The chat turn then ends with the message as the
  answer's error (`start: true` on the closed event).
- **The servers listen on 127.0.0.1 only** (chat 4747, playground 4748, MCP over HTTP 4749); Tailscale Funnel
  reaches 4749 through the loopback. Over HTTP the MCP tools refuse `files` (`makeServer({ localFiles: false })`):
  a remote caller naming a path would have any file on this Mac read and handed on.
- **A child started while a video records must not inherit the recorder's pipe.** The formula typesetter is
  spawned on a lesson's first formula; when that came after the first frame it held the writing end of ffmpeg's
  input, ffmpeg never saw it close, and `Recorder::stop()` waited forever (Save video never finished: one hung
  2.5 hours on 2026-11-16). The pipe is close-on-exec now; any new `popen`/spawn near a recording needs the same.
- **A way of writing taught to the tutor is tested as the tutor writes it.** The pointing habit told it to write
  `[M[1][0]]one` and `[M[:][3]]`; the parser of a Say read one bracket inside a pointer (`[a[3]]`), so for two days
  a pointer at a cell of a grid stood in the subtitle as words and was spoken (found 2026-12-01 in a frame, not by
  a test: the tests of that habit used one-row arrays). Any form put into the prompt, the README or the toolbox
  gets a test that plays it in a sentence.
- **The pointer goes only where the voice plainly is; "constant" is not the engine's to give.** The first build
  let every guess take it and held it for a whole Say line: on the user's first lesson it was wrong or stale in
  about half the sentences ("completely off": the middle of a grid circled while two of its cells were named; a
  formula sat on for 18 s because its letter was said in passing). Do not loosen `inPassing` or lengthen `kAfter`
  to make it be there more: being there more is the script's to do, by pointing (`[id]`), and the tutor's habit
  for that is still to be taught. Judge any change on a lesson it was not tuned on, sentence by sentence, from a
  recording with the voice (`--record`), not from stills of the lessons used while building.
- **The pointer is live-only and goes by what a thing is.** Test it on a live engine (`live()`, `untilSaid`,
  `untilPointerOn` in tests/test_engine.cpp); an instant one has none. A new kind that is a stroke or has an
  outline needs its line in `fingerPath`, or it is gone round by its box. A loop must clear its box: with 8 px of
  room a corner rounder than 27 px cuts the box's own corner (`roundLoop`). A thing brought on a cue has no place
  until the next layout, so `pointTo` keeps it as wanted for half a second and goes when it has one.
- **A formula part a sentence points at is a part** (`[f[win]]` with `\textcolor{win}{…}` in the formula): it was
  linted `tex:` as an unknown colour and failed the check of every answer that pointed into a formula. `--check`
  still prints that lint on stderr from the engine that re-reads the readback (a scene has no sentences); the chat
  server reads only the indented list on stdout, so the tutor is not told.
- **What is new with a sentence is kept by the cell** (`noteFresh`): a re-mark that recolours or refills cells of
  an array makes those cells new, not the array, and "already has the pointer" means that very reference. "Those
  two are home, so X is two" took the pointer to the cell holding a 2 until both were so.
- **A guess keeps to the thing the voice is on** (`pointNear_`, `nearest` in binding.cpp): of several things that
  show the number or letter said, the one the last pointer was on (the script's or a guess), so reading a formula
  "b" is that formula's b and not the arrow named b. It lives in the shadow engine, across sentences, and is
  cleared with the stage. Also: a small whole number said in passing ("two left", "below zero") is not found in a
  label's words, only in a cell, a value or a formula; a single letter names a thing only from the part of its
  label before the first "=", ":" or "(" ("b = (6, 0, 0)" is b; "y = c + d·t" is not c); names are not looked for
  in `code`. A wrong guess used to cost a glance at a box; now it would take the pointer across the stage.
- **Pointing goes inside a formula.** A pulse rings the part it points at (`pulseBox` -> `refBox`; it used to ring
  the whole formula even for `indicate f[part]`). Pointing ahead targets the glyphs of a spoken number or symbol:
  `f[#3@1]` is the second 3, `f[~x1@0]` the first x₁ (`texPlaces`, annotate.cpp; the n-th time a sentence says
  it, its n-th place), with quieter rings where the same symbol stands elsewhere (`texTwinBoxes`). The pulse is
  up within a tenth of its time and held: a slow swell was replaced by the next word's pointer before it showed.
  "a" and "I" are words unless arithmetic stands next to them, or it is a capital A inside a sentence. It only
  works for what the narration says by name: "first times first" points at nothing (the prompt asks for names).
- **A formula written by the voice** (pace.cpp) is live-only: instant engines (`--check`, the shadow, tests with
  `instant()`) never hold anything back, so test it on a timed engine with the formulas typeset first (`timed()`
  in tests/test_engine.cpp). It decides only when ink arrives, never where the eye is sent. Things that bite:
  the matching transform pairs glyphs by character, so the index of a new x₁ may be a glyph the old formula lent
  (a token counts when its letter arrives, and an index is held with its letter); MathJax writes a power before
  an index, and a symbol's index search stops at anything on the line ("a x₁": the 1 is x's); "one" is never a
  number said, and a verb ending in s after a small number makes it unpointable ("two x comes"); a formula read
  across its columns ("four plus one is five" over column vectors) is matched in the order it is written.
  Offline runs (`--record`, `--snapshot`, `--layout-report`: `opt.offline`) wait for the typesetter where the live
  window waits a frame: without that, seconds of the lesson passed before the answer and the plan was dropped.
- **A thing held for its word** stays at `appear` 0 with its place kept: it is not in `picture()`, does not count
  as changing (the next sentence does not wait for it), and anything that acts on it (a morph, a re-mark, a
  `send`, `focus`, a pointer) brings it in. Live, the next sentence's step may not have arrived when the line
  runs: the thing stays undecided while a sentence is announced (`sayAhead_`, counted from `#!voice`; `prefetched_`
  misses sentences with `{expr}`). Lines that arrive with no sentence announced show at once (the playground
  types them one by one; the chat never sends them that way: `chat/beats.mjs`). The timeline logs `onword id`
  and `texread id`.
- **The first beat leaves the server when the second sentence is written** (or the scene ends): the opening
  picture and the first sentence reach the stage together, a little after the first sentence's audio was asked
  for. An answer whose first sentence is followed by many lines starts later; nothing is lost if the model stops
  mid-scene (`scene.end` sends what is left).
- **Pointing ahead does not guess a lone number or letter.** Said next to arithmetic or another symbol it is
  algebra being read and goes to its n-th place; said alone, a number that stands in several places of its
  formula rings nothing ("above zero" over three 0s), and a capital the formula defines rings what it is said to
  be (`f[=l]`: the matrix after "L =", not the letter in "LDLᵀ"). A guessed place that isn't found rings nothing.
- **`interrupt()` and `skip()` end staggered animations too** (`a.delay = 0`): at dt 0 a delay never runs out, and
  interrupt's loop to the end used to spin forever (the stage froze when the learner typed during a stagger).
- **Subagents cost the user's weekly limit.** Eleven max-effort agents at once used up the Fable credits mid-run
  (2026-10-24) and the user had to stop the second wave. Launch few at a time, make them write notes to disk early,
  and say what a fan-out will cost before starting one.
- **Patches made in worktrees are against the commit they started from.** After other merges, `git apply --3way`;
  appended tests conflict at the end of `tests/test_engine.cpp`: keep both blocks and check the closing brace.
- **A cue line belongs after its sentence.** Written before the sentence that says it, it is held for its word (and
  linted `hook:`); fireHook never reaches forward to a later sentence's line.
- **`draw:` lints are axiom warnings** (`--check` exit 1): a curve, field or world shape under free/graph/numberline/
  timeline/sequence. They are static (analyze); `reset()` clears runtime `zero:`/`identity:` lints, so a load-time
  lint must not use those prefixes.
- **Scales come from literals and from running the script** (`sampleValues`, the shadow when live). A live beat that
  widens a scale waits for a sentence start and lints `structure:`.
- **Changing the engine's timing shifts the golden samples.** A 1 s rest moved every later sample; one 3D script
  then caught a transient overlap with the old placer. Re-baseline (`--save`) only when the shift is the intent.
- **A lecture build runs `./tutor`** (check, snapshots, layout report): don't rebuild the engine while one runs (as
  with evals). Build engine changes to a scratch binary meanwhile (`make -n tutor -B`, change `-o`).
- **`--layout-report` printed `nan` for an empty stage's composition** (not JSON): the lecture builder then saw
  no timeline, took one frame, and the reviewer scored a good part 1/5 (part 6 of the first lecture). Fixed in
  main.cpp (0 when not finite) and the builder also tolerates it.
- **The lecture reviewer sees the window's chrome** (key hints, dictionary line) in `--snapshot` frames; the prompt
  tells it to ignore them. In the first test it scored part 1 3/5 three times: rewrites fixed some problems and
  made others, so the build keeps the best version, not the last.
- **Live control lines for lectures**: `#!load F LINE` (what comes before LINE is already on stage), `#!seek STEP`;
  `#!capture` also writes `step.txt` (where to come back); events `part N`, `seek N`, `waiting N` (a `pause` held).
- Chats from before 2026-10-23 keep `.txt` files (`state.txt`, `turns/*.txt`); newer ones write `.dan`. The server
  and the audit tool read both.

## 7. Rules from the user

- API keys are shared on purpose (`.inworld_key`). Use them; no warnings about it.
- **Chat sessions (`chat/sessions/`), learner memory (`chat/memory/`), the library (`chat/library/`) and
  `chat/settings.json` are the user's data.** Never commit, delete or overwrite them without asking.
- Commit progress in git. Commit messages end with a `Co-Authored-By: Claude …` line naming the model that worked.
- **The repo is public** (github.com/SohelDaniel/dan, `origin`). Nothing personal goes into tracked files: no
  absolute paths from this Mac, no tokens or tailnet names, no chat content. `README.md` is written for readers;
  its language section (between "## The language" and "## The dictionary") is still part of the prompt.
- Plain, direct answers. Admit what's wrong. They judge by what they see on the stage.
- **The tutor may swear the way the learner does** (the user, 2026-11-28: "keep it", after a lesson said "it sounds
  like a shit game"). It comes from the profile's line that they type casually and swear, read by "talk like a
  person". Not a defect: do not edit the profile or the prompt to stop it unless they ask.
- Ask before big or hard-to-undo changes. Small fixes the user asked for: just do them, then report.

## 8. Where things stand

Done and measured (details in `docs/history.md`):
- 2D: graphs as layered flow; annotations, views side by side, derivations, grids, area diagrams, histograms, trees.
- Teaching: a decide-first prompt, the toolbox of 32 checked moves, 4 annotated examples, `{expr}` in Say,
  pointing ahead, python blocks, pause and ask.
- Voice: 48 kHz, sentence context, a picker in the browser.
- Pacing: one formula step per sentence and a 1 s rest after it (engine); a digest sentence and `wait 2s`/`3s`
  after subgoal and crux steps (prompt). On 20 derivations: 2+ changes per sentence 15-21% -> 0-4%, rest >= 0.8 s
  1-2% -> 98-100%, gaps >= 2 s 0-2% -> 14-16%; judge's teaching 4.05 -> 3.88 (noise ±0.15).
- Algebra the voice writes (2026-11-17): a formula read aloud arrives term by term on its words, a late cue moves
  to where the reading starts, lone numbers and letters are no longer guessed at, and the prompt asks for a step
  said to be a step written. On the sentence that started it (eight look-ups in ten seconds: 3 ringed right, 3
  not at all, 2 in the wrong place) the two wrong rings now ring the matrix meant, and the same question
  regenerated has one matrix a sentence and its steps written; whether it is followable at the real voice's pace
  is the user's to say.
- Overlap needs a relation: the checker sees views; the band never spills onto a plot.
- 3D (`schema space`): chosen right for 34/36 questions; on spatial questions picture 2.88 to 3.46, teaching
  3.12 to 3.58.

- The axiom audit (2026-10-24): scales see computed values, riders on curves, cues on their word, function morphs
  blend, re-marks ease, one data ink, path-as-link, slips spoil one word, the `draw:` lint. `reports/Axiom audit
  2026-10-24/README.md` is the map of the audit and of what is still unmerged.
- The chat takes images and PDFs (paste, drop, 📎) and saves a lesson as a video (`Save video`, `~/Movies/Tutor`).
- Playground: `tutor write` (an editor beside the stage). The markup is called Dan; files are `.dan`.
- Lecture mode (2026-10-27/28): files -> planned, built, reviewed parts -> a lecture on the stage with asides, and
  notes to print. First whole lecture: the Transformer paper, 8 parts, 35 min of lecture, 33-page notes; parts at
  xhigh took 27-37 min each (~7 min of build per lecture minute; ~4 at high), reviewer 3-4/5 on every kept part.

- The follow-along audit (2026-11-16, branch `followable-lessons`, not merged to main): why lessons are harder to
  follow than a 3Blue1Brown video, a second pass that corrected the first report, and the engine and server
  changes it led to (the caption band, the plot's 60%, the picture landing before the next sentence, the font
  fallback, the interrupt freeze, the server crash, loopback-only servers). On the last 12 real turns: samples
  with an overlap 231 -> 62 of about 4,700, worst moment 82.9 -> 88.3 on average. `reports/Follow-along audit
  2026-11-16.md`.

- The app, courses and the map (2026-11-27, branch `tutor-app`): `tutor --app` and `Tutor.app`, the new
  interface, courses with shared files and a map, lessons in parts. One real run (opus/high, a demo course whose
  map names the unit square): "explain Bayes theorem" became a five-part lesson, 138 to 215 words a part, the
  question as its title, the square as its one picture, a guess after part one, every part ending by placing
  its piece. The same question on the old prompt: one answer of ten sentences with five ideas in it, titled
  "Bayes' theorem". Both are recorded for the user to watch (`.tutor_cache/app/bayes-before.mp4`, `-after.mp4`).
- Plain talk (2026-11-28, on trial): the prompt's "Talk like a person" (words first and the stage carries the
  algebra; a symbol is a nickname for something already said; everyday words; what the learner owns is a bridge,
  not the vocabulary), the frame said out loud in the first breath and the parts as a ladder from the simplest
  whole case ("The map"), a plain register for `new` and `some`, and one worked example (`chat/examples/
  lesson.dan`). The user's least-squares lesson regenerated with their real profile, four parts, counted by
  `tools/eval/talk.mjs`: sentences that read algebra aloud 36% -> 10% (part one 0%, part four still 22%), the
  first of them in sentence 2 -> 29, "you/we/I" 1.6 -> 2.9 per 100 words, contractions 1.3 -> 2.7. One lesson,
  one run: the direction is clear, the size is not. `.tutor_cache/prompt.md.backup-2026-11-28` is the prompt
  before it.
- A number line that keeps its size and its piles (2026-11-28, night): text a python block computes is no longer quoted twice (thirteen lines of one answer had been dropped), a marker under the line no longer shrinks the stage to 0.6, a pile of any size stays on the stage (200 in a bin: layout score 0 -> 100).
- The app after a day of use (2026-11-28): typing no longer lags; the interface was redone (Lucide icons, the
  lesson's question in full with its steps above the stage, chats grouped by day in a list that scrolls); a
  fresh chat starts clean; the app opens from the Dock and Spotlight, and says why when it cannot start.
- The pointer (2026-11-28, late night): in place of the one-second box, one dot that arrives on the word, circles
  the thing and stays while the voice is on it. Counted on the newest 26 real answers: of 511 guessed pointers
  about four in five landed on the thing meant (my reading of 97 sampled); with the guesses keeping near the voice,
  about nine in ten (44 sampled), and guesses that left a formula being read fell from 86 to 34. One real lesson
  recorded with the voice (`.tutor_cache/app/pointer-expectation.mp4`); the user has not judged it yet.
- The pointer, second build (2026-11-28, past midnight), after the user's first lesson with it: read in frames
  from recordings with the voice, the shuffle lesson went from wrong or stale in about 8 of 16 sentences to none
  seen (40 frames), with the pointer there in 10 sentences and away in 6; two earlier lessons read the same way
  showed one wrong guess. Of 584 guesses over 27 real answers, 171 are now said in passing and move nothing.
- Pointing as it talks (2026-11-29, on trial): the prompt's "Point as you talk: your finger is free", the worked
  example and the toolbox's first move; `[name]` may be a group or a category. Counted with `tools/eval/talk.mjs`
  (`pointStats`): in 27 real answers before, the tutor wrote a pointer in 21% of sentences and never at a cell or
  a part, and said "this/these/those/here" in 55 sentences, 39 of them with no pointer. Two real questions after,
  one run each (opus/high, the user's profile): the shuffle question 13% -> 38% of sentences, 38% of those at a
  part, 296 words against 305; expectation 19% -> 47%, 183 words against 172. One run each: the direction is
  clear, the size is not. `.tutor_cache/prompt.md.backup-2026-11-29-finger` is the prompt before it.
- The working, small (2026-12-01, on trial; the user: "he doesn't need to stop and tell me how every tedious
  calculation happens but he should add it on screen visually, in small … I don't want it to start spamming"). A
  habit under "Take nothing for granted" and one toolbox move: the working of a step the voice skips goes on the
  stage small, attached (a brace under the term with the working as its label, or a label at the cell), unspoken
  and unpointed, hidden when the step is behind. The user's hex lesson asked again, three steps, one run: 0, 1
  and 2 such workings (0 in the lessons they got), the words about the same. Two of the three came a sentence
  after the result was said; the wording now asks for the line before that sentence, not run again.
  `.tutor_cache/prompt.md.backup-2026-12-01-working` is the prompt before.

The newest working session's notes are the last entry of `docs/history.md`.

## 9. Open

Next candidates, roughly by value:
- **The pointer and the pointing habit: on trial, for the user's eye** (2026-11-29; report sections 9 and 10).
  The engine points only where the voice plainly is; the tutor is taught to point as it talks, and does: cells
  (`[p[0]]One`), formula parts (`[rules[win]]six`), a pile by its category (`[game]five games`). Two new lessons
  with the voice: `.tutor_cache/app/pointer-habit-shuffle.mp4` and `-expectation.mp4`; before and after of the
  lesson that was "completely off": `pointer-shuffle-before.mp4`, `-after.mp4`. Nobody but the user can say
  whether it is now easy to follow, and whether the dot is calm or busy. What is next, in order: (1) the user's
  verdict; (2) "from this to that" in one gesture and a stretch of a curve, the markup shown first; (3) a guess
  from a thing's name. To tune by eye, in the head of finger.cpp: the lead (0.32 s), the stay after a sentence
  (1 s), the quick and slow laps, the tail, the dot's size. Seen in the two runs and left: with more pointers a
  sentence can hop three or four times ("a one, another six, and a two"); a pile of dots that each carry a
  label overlaps its names (`layout:` lints, an older weakness of labelled dots in one bin); the tutor still says
  "this" once in each lesson with no pointer. Known and left in the engine: a guess that is read aloud can land
  on the wrong one of two equal numbers when the right one is still being written; after a staggered `indicate
  a[0:4]` it rests on the last cell, not on the span; a `send` is not followed in flight; an annotation arriving
  on a word does not take it; the first sentence's words may come before the voice's times are known; a bin of a
  number line ("the pile at zero") has no name to be pointed at by. Seen in recordings, not from this work: a
  long title on the empty stage is cut off at both sides until the first thing arrives.
- **Writing ahead, offered, not started** (2026-11-29, the user asked whether sub-agents writing the rest of a
  scene in the background would help). Measured from `meta` in the chats' `messages.jsonl`, 28 real answers: the
  first text arrives a median 45 s after the question (12 to 219 s: thinking), the voice starts at 56 s, and the
  whole answer is written a median 17 s after the voice starts, while it takes 75 s to speak. So the scene is
  already streamed (a sentence and its lines go to the stage as the next sentence is written), writing runs three
  to four times ahead of the voice, and parallel writers would speed up the one thing that is not slow; they
  would also split one picture and one notation between writers who cannot know what the part before left on the
  stage (lecture mode is that design, at 4 to 7 minutes of build a lecture minute). What the numbers do point at:
  (a) the wait before the first word is thinking: the thinking level in Settings (the warm Claude that was
  thrown away at start-up is used since 2026-12-04); (b) each Continue waits 25 to 55 s: the next part could
  be written while the current one is spoken, checked and repaired before it is shown, and played at once on
  Continue, at the price of a discarded part when the learner says something else instead (the weekly limit) and
  of a part that cannot answer the learner's guess. Propose (b) with its design before building.
- **Three lines of the user's own note still say who they are** (2026-11-29): "Computer science student; … building
  a neural network by hand", "Taking university courses in …", "Interested in how their own tutor is built". The
  file is the user's: asked whether to take them out, not done. With the new prompt the same question, asked
  twice in a scratch copy (once with the note as it is, once without those lines), mentioned nothing of the
  learner's past either time; the tutor is also told to drop such lines when it next rewrites the note. One run
  each. Pushed with the rest on 2026-12-01.
- **"Zoom out" is on trial** (2026-11-28, the user: "kinda lazy… 3Blue1Brown would zoom out or represent it in a
  different way"; then "yes, add it"). The prompt's "Show what you say" has one more habit ("when there is more than
  the stage can hold, zoom out": keep the picture and let it shrink, then change what one mark stands for and say
  so; what settles is seen settling) and the toolbox one more checked move, "More than the stage can hold: zoom
  out"; `.tutor_cache/prompt.md.backup-2026-11-28-zoomout` is the prompt before it. One real run on the user's
  question (opus/high, their profile): six dots, then 200 real games that close up into two columns while the
  average slides, then "20000 games, each dot = 100" written on the stage, the average at rest; no "too many",
  nothing dropped, layout 100 over both steps. One run: whether it holds on other topics (a huge matrix, a long
  list) is unseen, and the user has not watched it. What is left: from 206 games to 20,000 nothing moves but the
  marker (the unit is said and written, not drawn); a closed-up column is 5 px wide and reads as a line, not a
  bar; a pile given by its count (one line, morphable) would let the columns themselves keep moving, but it
  changes the language and bends "scales never jump" the way a camera does: propose it before building it. Also
  seen and left: a marker's name has its value appended even when the name already says it ("5 in 6: 5000 games
  -1"); a `bar` placed on a number line draws as a small card (the larger of two showed no bar at all) instead of
  a column standing on the line.
- **Plain talk: the later steps of a lesson are still heavy** (built 2026-11-28 on the user's yes, on trial;
  `reports/Plain talk audit 2026-11-28.md` has the audit, the research and the seven things tried). On the one
  lesson regenerated, step one reads no algebra aloud and steps three and four still do (22% of step four's
  sentences) and bring several names in one step: the ladder gets steep at the top. The video it is measured
  against reads algebra in 1% of sentences, so 10% is better, not there. Not built on purpose: a `talk:` line
  fed back to the tutor after an answer that reads too much (it would be a rule, and the user asked for habits);
  if the heavy last steps stay, try a second worked example that is a *last* step of a lesson before any rule.
  Nobody has heard a plain-talk lesson at the voice's pace but the user: their ear decides whether it stays.
- **A friend's first run, what came back** (2026-12-04). A friend got it running on their Mac, hit the session
  fault above on every question, and sent a diagnosis and a patch; the patch file was not at hand, so the fix
  was written here from the diagnosis and checked against a stand-in for their Claude Code and against the real
  one on this Mac. Not confirmed on the friend's Mac. Pushed on 2026-12-04, on the user's yes.
- **A second friend's run, on macOS 14** (2026-12-04, later; what their Claude reported, not seen here). The
  guide got them a working tutor with two workarounds (Node from nodejs.org; the icon step skipped), and on a
  copy every suite passed there: the unit tests, 127 of 127 scripts, golden 97.3 over 53, toolbox, lectures and
  MCP; `make append` with its four known differences; the notes test failing only for want of `pdfinfo`. They
  fixed two things locally, the session fault above (already pushed here) and "Settings not saving"; their patch
  was not at hand, so both fixes here were written from the description. Pushed on 2026-12-05, on the user's
  yes. Not confirmed on either friend's Mac,
  and a friend who patched locally will meet a conflict on `git pull` (their change and this one do the same:
  `git stash`, pull, drop the stash).
- **A friend's first run, what is not tried** (2026-12-01; the user is giving the repo to a friend). Not done by
  anyone here: a real key saved through Settings (only made-up keys were sent: refused by Inworld, and the stubbed
  cases in tests/courses.mjs), and the app speaking right after it without a restart; `app/install.sh install`
  itself since the icon change (only its icon step was run, against a scratch bundle: the same 398,978-byte
  file as the installed app's); an Intel Mac. The tutor has no place for an Anthropic API key: it answers
  through Claude Code's own sign-in, and a
  field that makes `claude -p` bill an API key was left out because it could not be tried here. Add it only
  with a key to test it on.
- **On GitHub, for anyone to clone** (2026-11-29, the user: "push everything to GitHub and update everything
  there, so any one of my friends … can clone and run it on their MacBook"). `origin/main` was fast-forwarded to
  `tutor-app` (the first public release was its ancestor), so a plain `git clone` gets the app; both branches are
  the same commit. Before the push every unpushed commit was scanned for paths, addresses, keys and chat ids, and
  what had been read out of a program installed on this Mac was taken out of the unpushed history. The README's
  "Getting started" is written for a friend's Mac and was followed in a fresh clone on this one: `make` builds,
  a script with formulas checks clean, the app opens on an empty chat, and a question with no Claude Code on the
  path now answers "Claude Code was not found … install it …" (it used to end the server, which the app then
  started again, for ever). Two friends have since set it up on their own Macs, one on macOS 14 (the entries
  above); not tried by anyone: an Intel Mac. Linux no longer builds (the Makefile links Cocoa and
  WebKit for the app) and the README says so. What a friend trips over is the next thing to fix here.
- **The app, courses and the map: what is left** (built 2026-11-27, branch `tutor-app`, not merged; in daily use
  by the user since 2026-11-28). `docs/plan-app-courses.md` has the phases; of phase 6, every past answer can be replayed by
  itself ("again" in the transcript, `/api/replay-turn` with `turn`), and what is open is a picture of each
  answer to browse by and videos per chat rendered in the background (Save video still writes one file for
  the whole chat to `~/Movies/Tutor`). The installed app was opened, restarted and stopped through `tutor`, and
  looked at on the real chats; the window manager gave it a tile 720 px wide, where the sidebar puts itself
  away and the stage is small until the window is widened. Not checked by anyone's eyes or hands: clicks, typing
  and focus in the real window (the interface was looked at through `TUTOR_APP_SHOT` only), a course planned
  from real files (the planner is tested over a stub), dropping files on a course page, behaviour under the
  tiling window manager at small sizes. "Pause and ask" and a lecture played from the page still open a second
  window. The lesson in parts was run once: whether five parts of a minute each follow better than one answer is
  the user's to say from the two videos, and by delayed questions, not by how clear it felt. Known from that
  run: a `\textcolor{part}` used only for pointing is linted `tex:` and fails the check though it plays; the stage
  keeps its own dark ground inside the themed window.
- **The opening picture, what is left** (held for the voice since 2026-11-17; the user is trying it). Only the
  first sentence is looked at: what it does not name comes in as the voice starts, even if the second sentence
  is the one that names it (live, later sentences are not known yet). What depends on a waiting thing through an
  expression (`x2={1+h}`) does not wait with it: in `scripts/derivative.dan` the secant line stands before P and
  Q arrive. On four regenerated lessons only one opening named two things, at the end of its sentence, so the
  guard brought them in at once: with the model's present habits the gain is that nothing stands ahead of the
  voice, more than a build word by word. Not heard at the real voice's pace, and not run through a real chat
  turn (a probe fed a live stage the way the server does; `chat/server.mjs` itself has no tests).
- **Algebra the voice writes: what is left** (built 2026-11-17; the user is trying it). Not verified at the real
  voice's pace: every frame checked was from a silent replay, where word times are estimates. The tutor's model
  still cues a new term on the last word of its phrase (`cueWhereRead` moves such a cue only for a line that does
  nothing but change that formula; a `send` with the change as its `with` line stays where it is): if that habit
  holds, teach the un-cued line in an example (`chat/examples/`), not only in prose. A formula read across its
  columns comes in out of step with the words. The moment a new formula lands, the plot under it takes about
  0.3 s to move away (an old transient; the exemplar `vectors.dan` now samples it, re-baselined on purpose).
  A count per reference over real lessons (new on its word / marked by the script / guessed right / nothing /
  wrong) would turn "better" into a number: one sentence was counted by hand, nothing more. Slowing the voice for
  a sentence that reads algebra (188 words a minute leaves half a second a term) is untried.
- **The lesson's shape (from the follow-along audit).** Held back on purpose: the evidence does not support
  "longer answers with a wrong first attempt" as a rule (the prompt's triggers for those moves already match it,
  and added length alone gained nothing in Muller's study). What it supports testing: an opening sentence that
  says why the question matters (the SoME 30-second criterion), and fewer ideas per answer rather than more
  words; also formulas of at most two or three lines while a plot is on stage (replace a line instead of growing
  the block). Test as two prompt variants on a handful of questions, rendered as videos the user watches side by
  side: the judge scores frames and cannot see time. `reports/Follow-along audit 2026-11-16.md` §4.
- **Subtitle style.** The user wants the subtitles (they stay, in the caption band). One study found word-by-word
  highlighting distracting and of no benefit; a static phrase, or words that appear as they are spoken instead of
  the whole sentence ahead of the voice, are the variants to try if reading still pulls the eye.
- **The prompt's two new sections are live on trial** (2026-11-16, the user's call: "full creative freedom, I'll
  test it as I study"): "Following along" (say why first; one idea and stay on it; the picture leads) and "Take
  nothing for granted" (the plan's `needs:` line marks what an answer leans on as owns / rusty / new from
  `<memory>`; a rusty thing gets a reminder in passing where it is used, an owned picture is built on, a word or
  symbol is glossed as it arrives, at most one check question, the closing offer names what may be missing). The
  user's verdict decides whether they stay: `.tutor_cache/prompt.md.backup-2026-11-16` is the prompt before both.
  Known cost on four test questions with profiles (`tools/eval/prompts-needs.json`): words +14%, `binding:` lints
  about double (reminders said but not shown), one "assume nothing" answer crowded its plot. The blind A/B pairs
  for "Following along" alone are still in `.tutor_cache/followable/ab/` (never watched).
- **Merge `followable-lessons`** once the user has watched it (`.tutor_cache/followable/before.mp4` and
  `after.mp4` are the same lesson on both engines).
- **From the code audit, not done:** no watchdog on a voice stream that stalls mid-sentence (the stage waits up to
  curl's 120 s; read in tts.cpp, not reproduced); an interrupted answer is generated to its end before the next
  question is sent (the warm Claude being thrown away at start-up was fixed on 2026-12-04); the
  python sandbox is a deny-list (reads outside the home folder, memory and forked children are not limited);
  `--record` paths and the chat title reach a shell string; model output could write `#!` control lines to the
  stage's stdin; `chat/server.mjs` has no tests; commits b89c781 and ca4ffe6 still contain a home-folder path
  (rewriting public history is the user's call).
- **MCP tools, the public path is off (the user's call, 2026-11-23: `tutor mcp web off`).** Nothing on this Mac
  needs it; `tutor mcp web on` brings it back for claude.ai in a web browser. What was found before it was closed: Measured from this Mac through Tailscale's public
  entry (`curl --resolve <host>:443:<funnel ingress ip>`): every request takes ~8 s, ~6 s of it the TLS handshake
  and ~2 s per round trip after; the same server over the tailnet address answers in 0.04 s, DERP latency is 82 ms.
  A tool call made from a Claude session in that state never reached the server (no line in the request log) and
  showed as "the connector's server isn't responding". Not yet measured from a machine outside this network, so
  the hairpin may be part of it. Next: open the root URL from a phone on cellular (a fast 404 = the path is
  fine); if it is slow there too, look at how the Funnel ingress reaches this node (direct or relayed).
  The desktop app and Claude Code do not depend on it: they use the stdio server (registered 2026-11-23).
  `claude mcp list` showed what Anthropic's side sees: `HTTP 502 ... dialing <the Funnel address>`.
- **MCP tools, next:** the browser path worked when first set up (Funnel enabled, the connector saved in
  claude.ai). The desktop app is untried (`tutor mcp install`, quit and reopen the app). `show` with files from
  the desktop app or browser needs local paths (uploads aren't on disk). The HTTP server could also take the token
  as a header (claude.ai offers "request headers") instead of in the URL. Over HTTP `files` is now refused, so
  `show` and `lecture` with files work from local sessions only.
- **Lecture mode, next.** The first lecture (`chat/lectures/20261027-060748-attention`) is built; the user has not
  yet tried an aside or a check answer in the real window. Then: part 6 was built with the nan bug (below) and
  could be rebuilt (`--parts 6`, then `notes`); the reviewer gives the first clean draft 3 and the second rewrite
  often 4 (parts 2, 4, 5), but parts 1, 3, 7, 8 never passed 3: look at whether its problems are the same ones each
  time (small boxes, axes from zero, stale things) and teach them in `part-prompt.md` instead of rewriting; `send`
  copies stay drawn over their originals (part 1, 66 s: an engine issue); a browser Play opens a second stage
  window beside the chat's; the suggested length overshoots (20 min asked, 35 made: parts run 3.5-5.7 min against
  the 2-3 planned, so the writer ignores `minutes`).
- **Finish the axiom audit.** Seven tested patches are ready but not merged: D2 the cut, D3 colour stability,
  D6 `focus a,b hold`, D7 trails across turns, D8 a gloss of `mark`, D10 `morph f.tex += "…"`, D11 the camera on
  timelines. Each is in `reports/Axiom audit 2026-10-24/decisions/` with its engineer's notes; the README there has
  the table (verdict, what it does, which files conflict). They were made against commit 6038197: apply with
  `git apply --3way`, resolve (keep both sides of appended tests; drop HANDOFF/history hunks), rebuild, run every
  regression, look at frames, commit one at a time. The user agreed to the plan but has not seen each design: show
  them what each changes in the markup before merging the ones that change the language (D2, D6, D10, D11).
  Then the audit's tier 2-4 fixes (`merged findings.md` §3).
- **3D view still modest when formulas stack above it.** It has more room now (a taller stage, the plot's 60%);
  formulas beside a square plot instead of above it would give it the whole height.
- **Tangent planes are drawn as big clipped sheets.** A local patch at the point would read better.
- `flux` and `gradsurf` still stay flat though they need 3D.
- Names crossing shapes' outlines in geometry and plots (the largest class of overlaps in real lessons, ~110).
- Overlaps that last only during a transition (the graph re-layout glides nodes when links arrive).
- The "flicker": keep the mental map between turns.
- A lint for the invisible-plane loophole (`schema plane axes=false` used as a free canvas).
- Ideas offered, not started: "prepare like Grant" (plan the whole lesson first), a taste judge trained on the
  user's clicks.
- **Pacing, next:** the share of gaps >= 2 s (14-16%) is above the 4-10% bar set from 3Blue1Brown; watch real
  lessons before tuning "one step in six". The judge can't see time: a pacing criterion needs the timeline.
- **`make append` reports 4 DIFFERS on `space-saddle`/`space-downhill`**: an artefact, not a decodability break. The
  streamed readback carries one stale `# lint: space: … camera never moves` comment; the model lines are identical.
  Fix: re-derive that lint on append like the hook lints, or compare model lines only in `tests/append.sh`.
- **Housekeeping:** one throwaway chat, `chat/sessions/20261024-194917`, came from testing attachments (the user's
  data: ask before deleting). The 27 audit worktrees were removed on 2026-10-28; their uncommitted diffs are in
  `.tutor_cache/worktrees-archive-2026-10-28/` (gitignored) if a patch ever turns out to be missing from `reports/`.
- Small: no camera pan for long arrays or timelines; contour labels and field legends aren't in the checker;
  `scripts/*.readback` files are generated junk.
