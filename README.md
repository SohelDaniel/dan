# Dan

**A small language for explanations, the engine that plays it, and a tutor that writes it.**

Dan is a declarative markup for explaining something by drawing and speaking, in the spirit of 3Blue1Brown. A
`.dan` file says what to show and what to say; a C++20 engine built on raylib draws it, animates it, narrates it
with streaming text-to-speech, and reads it back to check that the picture means what the words say. Whoever
writes Dan never gives a pixel: the engine owns layout, timing, colour, scales and the camera, so the picture
stays honest.

The app built on it is a tutor for the Mac. You ask a question, Claude answers in Dan, and the lesson plays while
it is still being written. [Install it with one line](#install), or read on for how it works.

<p align="center"><img src="docs/images/app.png" alt="Dan's window: a lesson on the derivative. A curve, a secant line through two points, the slope formula above them, the sentence being spoken underneath, and a player bar with the lesson's parts" width="100%"></p>

```
title "How a bank transfer works"
mark alice bar account balance=100 label="Alice" unit=$
mark bob   bar account balance=20  label="Bob"   unit=$

Say: "Alice has a hundred dollars. Bob has twenty."
Say: "Alice sends Bob thirty |go|."
@go link pay arrow alice -> bob amount=30
@go morph alice.balance 100 -> 70 1.5s
with morph bob.balance 20 -> 50 1.5s
Say: "Nothing was created or destroyed. Thirty dollars just moved."
```

Three things happen when this plays. The two bars share one zero and one scale, fixed before the first frame.
The arrow draws itself on the word *thirty* and both bars ease to their new heights together. At the end,
`--readback` prints the scene in the same vocabulary, with what changed, so a checker can confirm that the
picture is the one the markup describes.

<p align="center"><img src="docs/images/stage.png" alt="Six frames from the stage: a derivative as a limit, backpropagation through a graph, a saddle surface in 3D, gradient descent over a contour field, kinetic energy as a formula and two bars, an integral as accumulated area" width="100%"></p>

## Install

On a Mac with an Apple chip and macOS 13.5 or later, open Terminal, paste this line and press Return:

```sh
curl -fsSL https://danielsohel.com/dan/install.sh | bash
```

It downloads **Dan** from this repository's [newest release](https://github.com/SohelDaniel/dan/releases/latest),
checks it against its checksum, puts it in your Applications folder and opens it. Everything Dan runs is inside
the app (the engine, Node, Python, MathJax), except Claude: Dan asks Claude through
[Claude Code](https://claude.com/claude-code) on your own Claude plan (Pro or Max), and on its first start it
shows the two lines that install Claude Code and sign you in. A voice is optional (an [Inworld](https://inworld.ai)
key, pasted in Settings).

On Windows 10 or 11, open PowerShell, paste this line and press Enter:

```powershell
irm https://danielsohel.com/dan/install.ps1 | iex
```

It puts Dan in your own programs folder with a Start menu entry and asks for no administrator. This is Dan's
first version for Windows, for people who want to try it: saving a lesson as a video and python blocks are not
in it yet, and it is not signed, so a PC where Smart App Control is switched on will refuse it.

**To update, paste the same line again.** It replaces the app only when there is something newer, and your
lessons, courses and settings (in `~/Library/Application Support/Dan`, on Windows `%LOCALAPPDATA%\Dan`) stay as
they were. In Dan, Settings has "Check for updates". [danielsohel.com/dan](https://danielsohel.com/dan) has all
of it step by step: the first start, the voice key, what leaves your computer, how to remove it.

To work on Dan, or to run it on a Mac the app is not built for, [build it from source](#build-from-source).

With another AI than Claude, or on Linux? [Say what you would use Dan on](https://danielsohel.com/dan#poll):
three questions, no account.

## What it does

| | |
|---|---|
| **Ask anything** | Type a question, or speak it. Claude plans the explanation, writes Dan one beat at a time, and the stage plays each line while the next is still being written. Formulas are typeset with LaTeX, with one step per sentence and a rest after it. |
| **A lesson you can steer** | A lesson comes in short parts on a bar like a video's: back a sentence, pause, a timeline with a chapter for each part. A tool the lesson leans on comes up as a card that opens a deeper lesson on it and brings you back to your sentence. When a part ends on a question, its answers are there to tap. The next part is written while you listen, so Continue does not wait. |
| **Lessons** | Every lesson is kept as its script and shown as a cover: a picture of its stage under the question it answers. The ones with a part still to come are on top, then a shelf for each course and subject. A click plays the script again on the stage. |
| **Explain again** | One button under the stage. The lesson stops at its sentence, that step is explained another way on the same picture, and the lesson goes on from the sentence it stopped at. |
| **The board** | Every formula the stage writes is kept beside it, with the lines it held before the stage replaced them. A line lights up when the tutor comes back to it, a click plays the sentence that wrote it, and you can take a card off or keep one on top. The engine keeps the board from the script: the tutor writes nothing extra and is never shown it. |
| **From any Claude chat** | The tutor is also an MCP server. In Claude Code or the Claude desktop app, say "show me this on the stage" and the chat's Claude hands a brief to the tutor, which explains it the way it always does. |
| **Save a video** | One click renders the lesson to mp4 with the narration. |
| **Write Dan yourself** | `tutor write` opens an editor beside the stage. What you type plays as you type it, with the lints and the readback alongside. |

## The axioms

The engine enforces six rules, so that a picture can never lie about the words.

1. **Identity.** There is no delete. A re-mark updates in place, and a morph from a wrong value animates from the real one. Nothing jump-cuts.
2. **Structure.** Baselines and scales are shared and fixed for the whole script by a prescan. They never jump mid-explanation.
3. **Zero.** Nothing in the picture without a meaning. Unrelated things never share a colour, and two things touch only when the script relates them.
4. **Continuity.** Every change is an eased morph. Things grow in, links draw themselves, focus fades.
5. **Bounded focus.** `focus` lights one thing for one sentence, then everything returns. `stress`, a part's one moment, a beat longer.
6. **Decodability.** `--readback` prints the scene as markup, and `--check` re-parses it to the same scene.

The rule that follows from them: **position comes from structure.** There are no placement words. Columns come
from links, order from declaration, lanes from groups, and a layered flow, a label placer and an exact overlap
checker decide where everything goes. See [Axioms, enforced](#axioms-enforced) for how each one is kept.

## How it works

```
 you ─── question ───▶ Claude (plan, then Dan, one beat at a time)
                            │
                            ▼  lines, streamed
                      ┌───────────┐   readback + lints   ┌─────────┐
                      │  engine   │ ───────────────────▶ │ checker │ ──▶ fed back to Claude next turn
                      │ (raylib)  │                      └─────────┘
                      └───────────┘
                        │       │
                 stage window   Inworld TTS (word timings drive the cues)
```

- **Prescan.** Before the first frame, the whole script is run instantly in a shadow engine, so every scale and
  baseline is known, and values that are computed later are already counted.
- **Layout per frame.** Ranges, then the band of formulas, then the schema layout of bodies (free, number line,
  axes, timeline, graph, 3D space), then pointers and attachments, easing, and finally labels placed map-style with
  hysteresis. Drawing only reads the results, and the checker sees the same boxes.
- **Voice.** Inworld's streaming TTS returns word timestamps. `|cue|` words in a `Say` line fire the next drawing
  line on the word itself, and a spoken number or name gets a pointer on the thing it names.
- **MCP.** `chat/mcp/server.mjs` exposes `show`, `ask` and `stage` over stdio (Claude Code, the desktop app).
  The chat's Claude writes only a brief; the
  tutor's own Claude writes the scene, so the 100K-character teaching prompt never loads into the chat.

## Build from source

This is how Dan is worked on, and how it runs where the app is not built for (an Intel Mac is untried). From
source the app is called **Tutor** and lives beside an installed Dan without touching it: it keeps its chats in
this folder, and `git pull` updates it. You need about ten minutes and four things:

- **Xcode Command Line Tools**, for the compiler. `xcode-select --install` (skip it if you have them).
- **[Homebrew](https://brew.sh)**, to install the libraries.
- **[Claude Code](https://claude.com/claude-code), installed and signed in.** The tutor asks Claude through it, on
  your own Claude plan: a lesson uses your plan's usage like any other chat with Claude.
- Optional: an **[Inworld](https://inworld.ai) key** for the voice. Without one the tutor still teaches, silently,
  with subtitles and the same timing.

```sh
# 1. the libraries
brew install raylib pkg-config node
brew install ffmpeg poppler    # optional: ffmpeg for "Save video", poppler for long PDFs in a course

# 2. Claude Code: install it from its page, then run it once and sign in
claude

# 3. the tutor
git clone https://github.com/SohelDaniel/dan.git
cd dan
make && make tex            # the engine (a few minutes), and MathJax for formulas
./bin/tutor check           # lists anything still missing, with the line to run for it
./bin/tutor app install     # puts Tutor.app in ~/Applications
```

**On an older macOS** (tried on macOS 14): Homebrew may have no ready-made Node for it, and building one can
fail. The installer from [nodejs.org](https://nodejs.org) works as well.

Then open **Tutor** from Spotlight or Launchpad, type a question ("explain Bayes' theorem", or drop in a photo of
a problem) and press return. The first answer takes up to a minute to start: Claude plans the lesson first.

**Under the stage is the lesson's bar**: back a sentence, pause, on a sentence, and a timeline with a tick for
every sentence and a name for every part. Click a tick or a part to hear the lesson from there. While the question
box is empty, Space pauses and plays and the arrow keys step a sentence (with Shift, a part).

**The voice.** Get a key at [inworld.ai](https://inworld.ai) (the long "Basic" key in its portal), open **Settings**
in the tutor and paste it into **Voice key**. It is checked, saved on your Mac only (in `.inworld_key`, which git
ignores), and the tutor speaks from its next sentence. Settings is also where you pick the voice and the look
(each is kept as you choose it), and where it says so if Claude Code is missing. How fast a lesson plays is the
speed button under the stage, as on a video: 0.75× to 2×, the voice's pitch kept.

**Speaking a question.** The microphone in the question box records one question (press it, speak, press Enter)
and the same Inworld key writes it down; the words land in the box for you to read before you send them. The
lesson stops while you speak. macOS asks once whether Tutor may use the microphone. Without a voice key, the
button starts the Mac's own dictation instead.

**Your hand on the picture.** Rest the pointer on a thing and the stage names it; click it and your next question
is about that thing. Where the tutor gives a slider, drag the thing the slider moves. Drag a 3D picture to turn
it. Pinch (or hold Command and scroll) to look closer, and drag or scroll to move about; double-click the empty
stage to get the tutor's view back.

**The look.** Settings has one more choice, **Look**: Folio, Instrument or Slate. A look is a whole theme for the
window and the stage together, with a day and a night version that follow your Mac's appearance. Its colours are
not yours to mix: each look's ten colours are checked to stay apart for colour-blind eyes too
(`python3 tools/palette/check.py themes/*.theme`).

**The model is not a setting.** The tutor teaches with Claude Opus and long thinking, the one it was built and
measured on, so the Claude plan you sign in to has to include Opus.

**`tutor` from any folder** (optional): `mkdir -p ~/bin && ln -s "$PWD/bin/tutor" ~/bin/tutor`, with `~/bin` on
your `PATH` (`echo 'export PATH="$HOME/bin:$PATH"' >> ~/.zshrc`, then open a new terminal).

```sh
tutor                 # open the tutor on your last chat (builds first if the code changed)
tutor new             # a fresh chat
tutor check           # what this Mac still needs
tutor restart         # after an update, or a new key
tutor stop | log      # stop it; follow its log
tutor write           # the Dan playground: an editor beside the stage
```

**Updating:** `git pull && ./bin/tutor restart`.

**Releasing** (for whoever publishes Dan): `tutor release status` says what the published app has, what has
been committed since and how often each release was fetched (GitHub's own count of each file: the installer asks
for one small file that says whether it was a first install or an update, and on a day Dan is used the app
asks for one small file too, with nothing in the request that says who; Settings has the switch);
`tutor release publish 1.2.0 "what changed"` builds the app with everything it runs inside
it, tries it in an empty home folder, and puts it on GitHub as the newest release, which is what the install line
fetches (`tools/release.sh`; the installer itself is `install.sh`, tested by `tests/install.sh`).

**If something is off:**
- `./bin/tutor check` says what is missing.
- The window says "The tutor could not start" with a reason: usually `node` or `claude` was installed after the app,
  or the folder was moved. Run `./bin/tutor app install` again.
- An answer says "Claude Code was not found": install Claude Code, run `claude` once to sign in, then
  `./bin/tutor app install` again.
- An answer says "Claude Code would not run the tutor's model": the Claude plan you are signed in to does not
  include Opus (`claude`, then `/model`, shows what it offers).
- Formulas do not appear: `make tex`.
- No sound: there is no voice key yet (Settings says so), or voice is off in Settings.
- Anything else: `./bin/tutor log` shows what the tutor is doing.

**Your chats stay on your Mac.** Chats, courses, the tutor's note on how you like to be taught and your settings live in
the `chat/` folder, are ignored by git, and go nowhere except to Claude (your questions) and Inworld (the
sentences to speak, and a question you speak with the microphone button, which is not kept on your Mac).

Built and used on Apple silicon with macOS 26. A friend runs it on macOS 14, where every test passes; Intel Macs
are untried. The Windows app is built and tested in a Windows 11 virtual machine, and no PC of its own has run it
yet. Linux does not work at the moment. Without the app, `tutor` opens the same interface in a browser with the
stage in a window of its own.

### The app, courses and the map (macOS)

`tutor app install` builds `~/Applications/Tutor.app`: one window with a sidebar, the stage, and a line to ask on.
The app is the engine itself (`tutor --app`); it starts the chat server and stops it when you quit, and once it is
installed `tutor` opens the app. In a browser the same interface works with the stage in its own window.

A **course** keeps its files (added once, there for every chat in it), its chats, and its **map**: the one
question the course answers, the questions under it, the parts and which are done, the picture each idea is drawn
in, and the course's notation. The tutor is given the map with every question and keeps it current; you can edit
it, or have it built from the course's files. A chat outside a course has a small map of its own. A topic-sized
question ("explain Bayes' theorem") is planned as a lesson in parts and played one part at a time: each part ends
by saying what it did for the question and what is still missing, and **Continue** plays the next.

The engine by itself:

```sh
./tutor scripts/derivative.dan                 # play a script, narrated (edit it while it runs: it hot-reloads)
./tutor scripts/derivative.dan --mute          # no voice
./tutor scripts/derivative.dan --record out.mp4
./tutor scripts/derivative.dan --check         # decodability and axiom lints, exit 1 on failure
./tutor scripts/derivative.dan --readback      # the final scene as markup
./tutor scripts/derivative.dan --snapshot out --at 3,8,end    # PNG frames from a hidden window
./tutor scripts/derivative.dan --layout-report -              # JSON: layout score every 0.5 s, the timeline
./tutor scripts/derivative.dan --layout-report - --trace t    # and what changed, ten times a second (tools/transitions.mjs counts it)
./tutor scripts/derivative.dan --layout-report - --written 3.5   # the script arriving a beat at a time, as in a lesson being given
./tutor scripts/derivative.dan --feature names,ahead,terms   # with the changes the app plays with switched on (the engine by itself plays without them)
./tutor scripts/derivative.dan --theme folio:day              # another look: a name in themes/, then :day or :night
./tutor live.dan --stdin                       # live mode: lines piped in continue the running scene
```

Keys on the stage: `space` pause, `→` skip, `←` back a sentence, `shift ←/→` previous or next part, `R` restart,
`D` the dictionary caption, `S` screenshot. Any other key opens the prompt bar.

### From another Claude chat

```sh
tutor claude --tools      # Claude Code with the tutor's tools, this session only
tutor mcp install         # Claude Code and the Claude desktop app (once; then quit and reopen the app)
```

`tutor mcp install` fetches the tools' packages itself (`make mcp` fetches them and registers nothing).

## Layout of the repository

| path | what |
|---|---|
| `main.cpp` | the CLI: play, `--check`, `--readback`, `--snapshot`, `--layout-report`, `--board`, `--record`, `--stdin` |
| `markup/script.*` | the parser: verbs, kinds, schemas, `[id]` pointers and `{expr}` in `Say` |
| `markup/engine.*` | model and timeline: steps, cues, morphs, history, readback, lints, the prescan, the shadow engine |
| `markup/layout.cpp` | per-frame layout: ranges, the formula band, schema layouts, pointers, easing |
| `markup/place/` | pure C++, unit-tested: layered graph flow, VPSC-style separation, the label placer, springs, the exact checker |
| `markup/placement.cpp`, `binding.cpp`, `annotate.cpp`, `area.cpp`, `fields.cpp`, `trails.cpp`, `camera.cpp`, `controls.cpp` | the engine's side of placement; words vs picture lints and pointing; notes, areas, fields, trails, the 2D camera, learner sliders |
| `markup/space.cpp`, `markup/viz/` | 3D: one CPU projection, shapes, a camera in words, painter's order |
| `markup/render.cpp` | drawing only, reads layout results |
| `markup/trace.*`, `tools/transitions.mjs` | a trace of a played script, ten samples a second, and the count made from it: collisions that last a quarter of a second, names stood on, things the layout moved that the script did not touch, the whole stage drawn at another scale in the middle of a scene. `--written PACE` plays a script as it arrives while a lesson is being given (a sentence and the lines after it at a time, the tutor writing PACE times as fast as the voice speaks): what a first hearing looked like, where a script played whole says what a part played again does |
| `Features` in `markup/engine.hpp`, `tools/beside.mjs` | a change to how the stage lays out and moves has a name, measured against a bar written beforehand, and the engine by itself plays without it (`--feature NAME`, `#!feature NAME on` live): its tests and baselines are of the engine underneath. `beside.mjs` draws one script without and with a change, side by side. `names`: names that stand clear of what is on the stage. `ahead` (`markup/ahead.cpp`): the stage looks ahead: an instant copy of it is played to the end of the part being shown, and the room that part will need, and the place each thing ends in, are taken from the start, so nothing is pushed when the next thing arrives. `terms`: a formula that changes moves term by term (the typesetter reads each formula's terms off its own tree: `tex::pairing`, `tools/tex/tex2paths.mjs`), so a term that changes sides keeps its glyphs. The app plays with all three from release 1.6.0: `chat/features.mjs` hands what is released (`RELEASED`), or the list in `"developer": { "features": [...] }` of settings.json (`[]` for none), to every engine the server starts and to the app's stage |
| `markup/tts.*`, `markup/stretch.*`, `markup/tex.*`, `tools/tex/` | Inworld streaming TTS (48 kHz, word timings, disk cache); a recording played faster or slower with its pitch kept (the speed button); LaTeX through MathJax to glyph outlines |
| `rm/raymanim.*` | a small Manim-style animation library on raylib: mobjects, `Create`, `Transform`, rate functions, trackers and updaters |
| `rm/bidi.*` | the order a line with Hebrew in it is seen in: the Unicode Bidirectional Algorithm for what the stage writes, tested against Core Text |
| `chat/server.mjs`, `chat/index.html` | the chat: one persistent `claude -p` per chat, fences to beats, SSE transcript, interrupts, background `--check`; the interface (courses, chats, the stage's pane, a lesson's parts) |
| `chat/player.mjs` | the lesson's bar under the stage: the parts and their spoken lines, where the stage is among them, what each press means |
| `chat/courses.mjs`, `chat/course-prompt.md`, `chat/chats.mjs` | courses (files, the map, planning a course from its files); the chats as folders, and what a chat's menu does to one |
| `themes/`, `chat/theme.mjs`, `tools/palette/` | the looks: one theme file for the stage and the page, the page's colours made from the engine's reading of it, and the check that a look's colours stay apart |
| `app/` | the app: the window that holds the interface and the stage (`shell.mm` on a Mac, `shell_win.cpp` on Windows, one `shell.h` for both), the bundle and its installer |
| `install.sh`, `tools/release.sh`, `tools/release/` | Dan as an app anyone installs: the script behind the install line (it installs, updates and repairs), and the command that builds the package, tries it in an empty home and publishes a release |
| `rm/os.*`, `chat/system.mjs`, `install.ps1`, `tools/windows/` | Dan on Windows: one codebase, and these are the pieces a system has to itself. What the engine asks of the system (`os_posix.cpp`, `os_win.cpp`) and what the server does (how a program is started and stopped, what the page calls things); the script behind Windows' install line, with its test (`tests/install.ps1`); the tools that build and try it from a Mac in a Windows virtual machine (`vm.sh`), set that machine up (`setup.ps1`), and build the package and try it from an empty profile (`release.sh`) |
| `chat/paths.mjs`, `chat/update.mjs` | where the tutor's own files are and where the learner's are (one place from a checkout, two in an installed app); "Check for updates" |
| `chat/prompt.md`, `chat/toolbox.md`, `chat/examples/`, `chat/system-prompt.mjs` | the teaching protocol, 35 checked moves, annotated examples, and the prompt builder (the language section of this README is part of it) |
| `chat/mcp/` | the MCP server (stdio) and its registration with Claude Code and the desktop app |
| `chat/aside.mjs`, `chat/compute.mjs`, `chat/ingest.mjs` | "Explain again"; sandboxed python blocks; files the learner uploads |
| `chat/lessons.mjs`, `chat/covers.mjs` | the Lessons page: a chat read as a lesson, what goes on top and on which shelf; a lesson's cover, drawn by the engine in the background |
| `markup/board.cpp`, `chat/board.mjs`, `chat/tex.mjs` | the board beside the stage: the engine says what every formula held and in which sentence (`--board`), the server makes rows of it and the page draws them with the stage's own typesetter |
| `chat/opening.mjs`, `chat/openings/` | a new chat's opening: a question and its picture, playing silently on the stage until the learner asks their own |
| `chat/cards.mjs`, `chat/ahead.mjs`, `chat/usage.mjs` | a card and the side lesson it opens; the next part, written while this one plays, and the guard on it; what every call to Claude took (`tutor usage`) |
| `tools/write.*`, `tools/eval/`, `tools/mine/` | the playground, the evaluation harness (Claude writes, a judge scores frames), mining 3Blue1Brown's code for idioms |
| `tests/` | doctest units (place, viz, parser, right-to-left writing, engine), golden layout scores, streamed-equals-whole, and Node tests for the toolbox, the chat's pieces and MCP |
| `scripts/*.dan` | 40 example explanations |
| `docs/` | `guide.html`, a guide to the language with pictures; the pictures on this page |
| `reports/`, `research_notes/` | research write-ups with sources: the axiom audit, overlap, pacing, spoken-but-not-shown, the learner's interface, the look, distribution |

## Testing

```sh
make test        # unit tests: place, viz, parser, right-to-left writing, engine; then the Node tests of the chat's own pieces
make check       # --check over every script in scripts/
make golden      # layout score per script against tests/golden/*.json
make transitions # what happens between the report's looks: brief collisions, names stood on, things the layout moved
make append      # streamed playback == whole playback
make mcp         # once: the packages the next line's last test needs
node tests/toolbox.mjs && node tests/mcp.mjs
make test-fonts  # text measured without a window is as wide as text drawn in one (opens a hidden window)
/bin/bash tests/app-hand.sh   # the app's window, hidden: a pointer's move reaches the stage, a click asks about the thing
tutor release build --local && tutor release try   # the whole app as a package, tried from an empty home
```

`make append` reports four differences on two 3D scripts (`space-saddle`, `space-downhill`): a known artefact of
one stale comment in the streamed readback (the model lines are identical).

Measuring with Claude in the loop (`tools/eval/`): Claude writes scenes for a question set, a judge scores
frames 1 to 5 on picture and teaching, and `sentences.mjs` asks whether each spoken claim is shown. `student.mjs`
is a simulated student: an exam written without seeing the lesson, answered closed-book by a model that watched
it, graded blind, and held by its controls (no lesson scores nothing; it cannot see what the picture adds:
`research_notes/simulated-student/notes.md`); `symbols.mjs` asks, for each symbol a formula brings, whether the
lesson had said what it stands for by then. The judge's
noise is about ±0.15, so changes are run twice before being believed. Numbers from the history: on 20
derivations, sentences with two or more formula changes went from 15-21% to 0-4%; on spatial questions the 3D
schema raised the picture score from 2.88 to 3.46.

## Status

Working, used daily by its author, and installed by friends. Built in research-first sessions with Claude: every
feature started as a write-up with sources (`reports/`, `research_notes/`), got a baseline, a test that failed on
the old engine, and a look at the frames.

## License

Free for any noncommercial use, under the [PolyForm Noncommercial License 1.0.0](LICENSE): read it, run it, change
it and share it, with the notice in `LICENSE` kept. Using it commercially needs the author's permission: ask
through [danielsohel.com](https://danielsohel.com). Releases up to and including 1.0.0 were published under the
MIT licence and stay under it.

`third_party/` holds nlohmann/json and doctest (MIT) and `chat/icons/` Lucide's icons (ISC), each under its own
licence. Narration uses Inworld's TTS API under its own terms. The app a release packs also carries raylib, Node,
Python and MathJax, each under its own licence (`tools/release/THIRD-PARTY.md`).

## The language

The language is called Dan; its files end in `.dan`. One line, one statement. `#` starts a comment.

### The six verbs

```
mark  <id> [kind] [category] key=value ...          a thing and its properties
link  <id> [kind] <a> -> <b> key=value ...          a relation: arrow (cause, maps-to), line (connected), similar, equals
group <id> part-of=[a,b,...] label="..."            a relation: part-of
morph <id>.<prop> [from] -> <to> [1.5s] [ease=..]   a change; the only way anything moves
focus <id> | none                                   what the voice is about (everything else dims, for one sentence)
Say: "text with |hook| markers"                     the voice
```

Pointing and visibility:

```
indicate <id> | <array>[k]     the pointer goes to it and circles it: point at what the voice names (not part of the model)
send <from> -> <to> [1s]       a copy travels from one thing (a cell a[2], a formula part f[x], a thing) to another,
                               which pulses as it lands: where a value comes from and where it goes
send x -> y via=<link>         the copy travels along that link (a token through a network)
indicate a[0:4] stagger=0.4s   the pointer goes from cell to cell: counting, going through items in order
send a[0:3] -> t stagger=0.3s  each cell's copy goes in turn (parts poured into a total); onto a span as long
                               (send a[0:3] -> b[0:3] stagger=0.3s) each goes to its own cell
stress <id>                    this is the moment the part was built for, and the thing it happens to. On the line
                               before its sentence: everything else steps back, what happens to <id> in that sentence
                               runs slowly (half speed; what is drawn from it follows), and the stage holds still for
                               a beat afterwards before the voice goes on. One a part; a second is read as `focus`
hide <id> [0.6s]               fade it to a faint ghost (it stays a thing: opacity=0.12); a note (brace, enclose,
                               cross, …) fades out completely: a faint cross would still say "wrong"
show <id> [0.6s]               bring it back (opacity=1)
```

Modifiers:
- `with <line>` runs alongside the previous line.
- `@hook <line>` waits until the voice reaches `|hook|`.
- `[id]` glued to a word points at that thing as the word is spoken: in `Say: "each [w11]weight is learned"` the pointer (one dot, the teacher's finger) is on `w11` on "weight", circles it, and stays on it until the next thing you point at, or a moment after that sentence ends. It runs along an arrow or a curve and under a formula, and goes round anything else; a cell of an array is `[a[3]]`, of a grid `[M[1][0]]`, a column `[M[:][2]]`. A group is pointed at by its name, and all the things of one category by the category (`mark s3 dot game …`: `[game]these`): the pointer goes round them all. It is the cheapest way to point; use it whenever a sentence names something on stage.
- **A thing brought right before the sentence that names it arrives on its word.** Put the lines of new things (marks, links) between two `Say:` lines with no cue; when the next sentence points at two or more of them (`[id]`, or their name or number said as they show it), each waits and comes in on its word, and a link or label that hangs on a waiting thing comes with it. One new thing, or things the sentence does not point at, come in as the sentence starts. A scene's opening picture (what stands before its first `Say:`) is the same: it comes in with its first sentence, never ahead of the voice, and when nothing else is on the stage the things wait only if the first is named within the sentence's first few words (otherwise the voice would talk over an empty stage).
- `{expr}` in a Say speaks a value off the stage: `Say: "That gives |h|{h}, so cat goes in slot {h}."` says the value `h` has when the word is reached (after the lines cued on that word; a morph counts at its end value), and pulses `h` on that word. `{h.y}` reads a property, `{a + b}` an expression, as in properties and `\val{}`. The voice can't say a number the stage doesn't hold, so speak stage values this way rather than typing them. A value read off the stage still has to be readable on it: a label or a value on the thing.

### Annotations: point at a part

An annotation is a thing about other things. It sits where its target is (below something wide, beside something tall, on the side its arrows don't use) and moves with it.

```
mark s brace of=f[wx] label="weighted sum"      # a brace under the part of formula f written \textcolor{wx}{…}
mark n brace of=[x1,x2,x3] label="3 inputs"     # along several things
mark r enclose of=a[2] label="pivot"            # a box around a thing, a cell, or a part
mark u underline of=a[1:3]                      # a line under cells 1 to 3
mark c cross of=guess                           # wrong (red)
mark k check of=answer label="right"            # right (green)
```

A target is a thing, an array cell or span (`a[k]`, `a[i:j]`), or a named part of a formula (`f[id]`, the glyphs inside `\textcolor{id}{…}`; the name needs no thing of its own). Mark the annotation on the word that names the part (`@sum mark s brace of=f[wx] …`), and `hide` it when the sentence moves on.

A bare `|go|` fires where it sits in the sentence. A marker attached to a word, like `thirty|go|`, fires when that word is spoken. A marker belongs to its sentence: it fires the `@go` lines between that `Say` and the next one, so the same name can be reused sentence after sentence. Names are one word and match regardless of case.

Re-marking an existing id updates it in place, with numbers easing to their new values. It never errors. There is no delete verb (axiom 1).

### Links carry names and values

A link is a thing too: give it a name, a value, a colour, and point at it like any mark.

```
link w11 arrow x1 -> h1 label="w₁₁"                 # a name on the arrow
link w11 arrow x1 -> h1 label="w₁₁" w=0.5           # name and live value: reads "w₁₁ = 0.5"
@learn morph w11.w -> 0.8 1s                         # the number on the arrow changes as it learns
link c1 arrow x1 -> y1 color=yellow                  # same colour = the same thing (a shared weight)
mark f tex tex="y = \textcolor{w11}{w_{11}}\,x_1"     # a symbol coloured like its link
```

Colours by name: blue, orange, green, red, yellow, purple, teal, pink, brown, lime, white, grey. `\textcolor{yellow}{…}` works in formulas too.

### Mark kinds

- Data: `dot` `bar` `box` `label`.
- On axes or plane: `line` `arrow` `path` `region`, plus the world shapes below.
- Blocks: `tex` `card` `code` `array` `table`.
- `param`: an invisible number that drives others (a clock, a constant). With `set=learner` (and `range=[a,b]`) the learner sets it: a slider under the stage, and what it drives follows as they drag.

If you leave the kind out, the schema picks one: a bar if the thing has a magnitude, otherwise a dot. Graph scenes use boxes.

### World shapes (schema `plane`, or `axes`)

`schema plane x=[a,b] y=[c,d]` is a 2D world where one unit is the same length across and up. Circles are round, angles are true, and things move by morphing their `x`/`y`. Options: `grid=false`, `axes=false` (a clean world). A scene that only uses world shapes gets `plane` on its own. For motion, give the ranges, so moving things stay in view.

```
mark c  circle x=3 y=2 r=1 label="r = 1"
mark k  rect cart x=2 y=1 w=1.4 h=0.9 shape=cart label="1 kg"      # shape=block (default) | cart
mark t  polygon pts=[0,0, 4,0, 1,3]                                 # x,y pairs; each may be {expr}
mark A  angle pts=[0,0, 4,0, 1,3]                                    # vertex, then a point on each ray; shows degrees
mark F  vector force at=k side=right dx=1.5 label="F"                # from a thing (centre or side=left|right|top|bottom)
mark u  vector x=0 y=0 dx=4 dy=1 label="u"                           # or from x y; to: dx dy | to=[x,y] | to=<id>
```

A vector anchored with `at=` rides along when its thing moves.

```
mark G grid space m=[1,0,0,1]                                        # the plane's grid under a 2x2 matrix [a,b,c,d]
@go morph G.m -> [1,1,0,1] 2s                                        # the whole plane shears, smoothly
```

**Say how a thing stands to what is there, not where it is.** Type the few points a figure starts from. Everything after that has a name to lean on: the engine works out the place, nothing can be a hair off, and when a point moves, whatever was built on it follows.

```
link side line A -- B                             # a segment between two things is a link: it ends at them and follows them
mark M dot between=[A,B] label="M"                # the point halfway between two (t=0.25: a quarter of the way from A to B)
mark c circle at=O through=A                      # centred on O and passing through A (or at=O r=3)
mark P dot meet=[c,side] side=top label="P"       # where two strokes cross: links, lines, circles, curves, a polygon's edge.
                                                  # They cross twice? Say which: side=top | bottom | left | right
mark H dot foot=[P,side] label="H"                # the point of a stroke nearest P: on a line, the foot of the perpendicular
mark b line from=O through=P                      # a ray: from O through P and on to the edge
mark T polygon pts=[O,A,P]                        # a name wherever a point is asked for (polygon, angle); names and numbers mix
```

A point's name is its letter. A ray, circle or polygon built from named points is known by them and is named only if you give it a `label`.
A circle built on a point (`at=O`, with `r=` or `through=`) is a compass's line, drawn as its outline; a circle given by numbers (`x= y= r=`) is a disc.
The same goes for every stroke: a `line` or an `arrow` carries a name only when you write its `label`. Anything else with no `label` is named by its id (`mark sun circle` reads "Sun"), so a helper shape that should stay silent gets `label=""`. `{P.x}` and `\val{P.y}` read a built point like any other. If the two strokes do not cross, or a name is not on the stage, the thing has no place and `--check` says so.

**Lists morph too.** `morph sq.pts -> [...]`, `morph G.m -> [...]` and `morph u.to -> [...]` glide number by number (same length). Re-marking an `array` with new `items=` sends each value travelling from its old cell to its new one (a swap visibly swaps).

**Motion with a clock.** Drive positions from a hidden `param` and morph it linearly. This is how physics plays out:

```
mark clock param value=0
mark k rect cart x={1 + 0.5*3*clock^2} y=1 w=1.4 h=0.9 shape=cart     # x = x0 + ½·a·t²
@go morph clock.value 0 -> 2 2.5s ease=linear
```

### Trails: where something has been

Add `trail=` to anything that moves on `axes` or `plane`: `trail=1.5s` leaves a fading tail (a faster thing leaves a longer one, so speed shows); `trail=all` keeps its whole path. Orbits, projectiles, pendulums, the steps of gradient descent.

```
mark p dot x={2*cos(clock)} y={2*sin(clock)} trail=1.5s label="planet"
mark gd dot x=-2.6 y=1.4 trail=all label="you"                       # re-mark x= y= step by step: a zig-zag with exact corners
```

### Fields: a function of x and y, everywhere at once (schema `plane`, or `axes`)

Write fields in terms of `x` and `y` (and any `param`, so they morph). Use `*` between letters: `x*y`, not `xy`.

```
mark E field vx={-y} vy={x} label="flow"                 # arrows: the vector at each point (zero vectors vanish)
mark E field vx={-y} vy={x} style=lines                  # streamlines: the paths things follow (best for reading a flow)
mark E field vx={-y} vy={x} style=flow                   # streamlines with motion along them
mark G field fn={x^2 + 4*y^2} style=lines                # fn= instead of vx/vy: the gradient of a function
mark S slope fn={x - y}                                  # a slope field for dy/dx = f(x, y) (schema axes, x across)
mark s1 solution of=S from=[0,1]                         # the solution curve through a point (also of=<field>: a particle's path)
mark L heat fn={x^2 + 4*y^2}                             # colour for value: dark low, bright high (blue/red if it changes sign)
mark C contour fn={x^2 + 4*y^2}                          # level curves, labelled; levels=log for valleys, levels=[1,2,4]
mark L heat fn={x^2 + y^2} label="f(x, y) = x² + y²"     # label= on a field is its legend: name the function you talk about
```

Heat and contour together make a landscape (a loss, a potential, a height map). A dot with `trail=all` walking downhill on it is gradient descent. `solution from=` morphs (`morph s1.from -> [0,2]`), so you can drag the starting point and watch the curve follow.

### The camera (axes and plane)

Say what to look at; the engine picks the path and the timing. Text and lines stay the same size on screen, and curves are redrawn for the view, so zooming into a curve really shows it becoming straight.

```
camera zoom=8 on=p                    # eight times closer, centred on p
camera zoom=50 on=f x=1               # on the curve f at x = 1 (the derivative, seen)
camera on=q                           # pan to q, same zoom
camera fit=a,b                        # frame these things
camera follow=p                       # keep p in view as it moves (camera follow=none to stop)
camera reset                          # back to the whole scene
```

One camera move per sentence, cued on the word (`@in camera zoom=8 on=p`), then let it rest. Zoom in to show a detail, then `camera reset` to give the context back.

### Space: three dimensions (schema `space`)

Only for ideas that live in three dimensions: a surface z = f(x, y), a gradient or tangent plane, the cross product,
a determinant as a volume, a 3x3 matrix moving space, rotations, solids, molecules, lattices, a loss over two
weights. Anything a flat picture shows stays flat: depth costs the learner (things hide, sizes deceive).

`schema space x=[a,b] y=[c,d] z=[e,f]` is a 3D world, z up. Give ranges that hold everything. Where a point or a
line of the script still goes past one (a dot riding a surface that a number slides down), the box grows to hold it; a
surface is cut at the box. Units are equal (spheres round, right angles right) unless one range is far from the others (then
each axis is scaled to the same length; `units=equal|box` decides). Options: `grid=false`, `axes=false`,
`xlabel= ylabel= zlabel=`.

```
mark p dot x=1 y=2 z=1 drop=true label="p"               # drop=true: a dashed line to the floor and a shadow (height, seen)
mark v vector dx=1 dy=2 dz=2 label="v"                    # from x y z (default the origin), or at=<id>; to=[x,y,z] | to=<id>
mark L line pts=[0,0,0, 2,1,3]                            # a segment (arrow: with a head)
mark h path xt={cos(t)} yt={sin(t)} zt={t/4} range=[0,12]  # a curve in space; it draws itself
mark S surface fn={x^2 - y^2} label="z = x² − y²"          # over the x, y range, cut where it leaves the box
mark T surface xt={cos(u)*sin(v)} yt={sin(u)*sin(v)} zt={cos(v)} u=[0,6.28] v=[0,3.14]   # parametric
mark p dot on=S x=1 y=1 drop=true label="p"               # on the surface: its z comes from S; morph p.x and it stays on it
mark B sphere x=0 y=0 z=0 r=1
mark P plane normal=[1,1,1] d=1                           # a x + b y + c z = d, the part inside the box
mark F polygon pts=[0,0,0, 1,0,0, 0,1,0]                  # a flat face (x,y,z triples): build solids face by face
mark G grid space m=[1,0,0, 0,1,0, 0,0,1]                 # the lattice and the unit cube under a 3x3 matrix; morph m
mark E field vx={-y} vy={x} vz={0.5}                      # arrows on a sparse lattice
```

The camera is said in words, never angles: `camera view=top|front|side|default`, `camera orbit=90` (turn around
the vertical), `camera tilt=20` (look more from above), `camera zoom=3 on=p`, `camera spin` (a slow turn that goes
on through the narration; `camera spin=off`), `camera reset`. **A surface needs motion**: a still picture of a
surface is ambiguous, so `camera spin` (or an `orbit`) while it is the subject. `view=front` or `view=top` to show a
right angle or a projection plainly.

Everything else works as on a plane: `morph p.z -> 3`, lists morph (`G.m`, `pts`, `to`), `trail=`, param clocks,
`indicate`/`send`/`focus`/`hide`, notes (`enclose of=p`), pointers (`at=p`), `[id]` and `{expr}` in a Say. Names and
numbers stay upright and readable; formulas stay in the band. **A height can't be read off a 3D picture**: a
number you say must be written on stage (a label with the value: `mark h label at=p label="height" value={p.z}` reads "height = 1.5").

### Blocks: text, code, data

Blocks stack in a band at the top, under formulas. With nothing else on a free stage, they are centred. On-stage text should be key terms and short statements, never the narration itself.

```
mark key card text="Each look halves what's left" label="Key idea"       # wrapped, max ~12 words
mark src code text="lo = 0\nhi = n - 1\nwhile lo <= hi:" line=1 label="search.py"
mark a   array items=[2,5,8,12,16] label="sorted"                        # cells a[0] … a[4]
mark lo  label text="lo" at=a[0]                                         # a pointer under a cell; re-mark at= to move it
mark win label text="window" at=a[1:3]                                   # a bracket under cells 1 to 3 (a span)
mark a   array items=[1,2,3,4] colors=[teal,-,teal,-]                     # cells that belong together share a colour
mark M   array cols=3 items=[1,2,3,4,5,6]                                  # a grid (a matrix, a DP table): rows of 3
mark d   area parts=[3,7] labels=[rain,dry] colors=[blue,-]               # a whole split by proportion: area is the quantity
mark d   by=[[8,2],[1,9]] bylabels=[umbrella,none,umbrella,none]          # each strip split again (d[i], d[i][j])
mark r   enclose of=M[1][:]                                               # M[r][c] a cell, M[r][:] a row, M[:][c] a column
mark t   table cols=3 cells=[step,lo,hi, 1,0,4]                          # first row is the header
```

- `\n` in `code` text starts a new line. `line=` highlights a line; `morph src.line 1 -> 3` glides the highlight.
- `focus a[3]` lights one cell and dims the others. `indicate a[3]` points at it.
- `at=<id>` on a label makes it a pointer to any thing.

### Properties

- A number is a **magnitude**. The first non-positional numeric property is drawn as size: bar length or dot area. One scale per property, fixed for the whole script (every value it will reach, computed ones too); `max=`/`min=` on a bar name a larger extent up front, for a value only a later turn will bring.
- A word is a **category**. The bare word after the kind (`mark alice bar account …`) or the first text property (`status=overdue`) is drawn as color.
- **Data on one plot shares one color.** Dots and bars placed by their data on a number line, timeline, axes, plane or space with no category are one series (twelve samples, twelve events: one ink). Give groups category words, or their own views, to tell them apart. Off a plot an uncategorized thing has its own color.
- Positional keys: `x y` (axes), `t` (timeline), `x1 y1 x2 y2` or `x y slope` (lines), `from to of` (regions; `n=6` draws the area as 6 slices, the Riemann picture), `fn` (paths), `domain=[a,b]`.
- Axis titles: `schema axes xlabel="time (s)" ylabel="speed (m/s)"`. Name what each axis means.
- Text keys: `label` (display name), `text`, `unit=$`, `color=blue` (overrides the palette).
- Look: `shape=circle|square|triangle|diamond|star|hexagon|ring` (dots; a second category channel), `r=` (fixed dot radius), `bend=40` on links (two-way links bend on their own).
- Parametric paths: `mark orbit path xt={2*cos(t)} yt={sin(t)} range=[0,6.2832]`.
- `{expressions}` make a value depend on others. Available: `{1+h}`, `{f(1+h)}` (calls path `f`), `{alice.balance - bob.balance}`, `{mean(score)}` (also `total` `maxof` `minof` `median` `count` `mode` `sd` `variance`), `{deriv(f, 1)}`, `{integral(f, 0, a.to)}`, plus `sin cos exp log sqrt abs min max pow pi`. A bare id means that thing's magnitude.

### Values the stage works out

Say what a value is and the stage computes it, live: move a number it leans on and everything drawn from it follows. Never work a number out yourself when the stage can.

- Whole numbers: `floor(x)` `ceil` `round`, `mod(a, n)` `div(a, n)` `gcd` `lcm` `fact(n)` `choose(n, k)` `isprime(n)`. A count has to be whole: `fact`, `choose`, `gcd`, the bit functions and the number of a draw have no value at 2.5. Morph a count from one whole number to another and they step with it; a slider over a count stops at whole numbers.
- Tests are 1 or 0: `{x > 2}`, `<` `<=` `>=` `==` `!=`, `and(p, q)` `or` `not`; `if(test, a, b)` picks one.
- Bits: `band` `bor` `bxor` `shl` `shr`, `bit(n, i)` (bit i, counted from 0), `ones(n)`, and with a width `unsigned(x, 8)` (wraps), `signed(x, 8)` (reads two's complement), `bnot(x, 8)`. `\val{bin(n, 8)}` writes 00001101 (also `oct`, `hex`): show a pattern on the stage, say what it means.
- Chance: `binompmf(k, n, p)` `binomcdf` `poissonpmf(k, mean)` `poissoncdf` `geompmf(k, p)` `normalpdf(x, mean, sd)` `normalcdf` `exppdf(x, rate)` `expcdf`.
- Draws: `rand(i)` in 0 to 1, `randint(a, b, i)`, `coin(p, i)` (1 with chance p), `randn(i)`. Draw number i is the same number whenever it is asked, so a picture never reshuffles; one more index is another stream (`randint(1,6,k,2)`: the second die of roll k). A draw follows what it is given: slide `p` and the same flips come up heads more often.
- Forms that bring a name of their own: `sum(k, 1, n, 1/k^2)`, `prod(k, 1, n, k)`, `root(x, 0, 3, x^2 - 2)` (where it crosses zero in that stretch), `argmin(x, a, b, …)` `argmax`, `iter(x, x0, n, x - f(x)/deriv(f, x))` (a rule applied n times from x0: step n of an iteration), `integral(t, a, b, …)`, `deriv(t, at, …)`.
- Small linear algebra: `det(a, b, c, d)` (by rows; nine numbers for 3 by 3), `eig1(a, b, c, d)` `eig2` (the larger and the smaller eigenvalue), `eig1x` `eig1y` `eig2x` `eig2y` (the direction each belongs to, a unit arrow; none when the matrix turns every direction), `sv1` `sv2` with `sv1x` `sv1y` `sv2x` `sv2y` (the ellipse the matrix makes of the unit circle: its half-axes and where they lie), `solvex(a, b, e, c, d, f)` `solvey` (where `ax + by = e` and `cx + dy = f` meet; twelve numbers and `solvez` for three equations; no value when they never meet), `dot(x1, y1, x2, y2)`, `norm(x, y)`. An eigenvector, a crossing point or a half-axis is never typed from your own arithmetic: from these, a matrix or a line on a slider keeps its picture true.
- A count over a property (`mean(total)`, `mode`, `sd`, `count` …) reads values the stage worked out too. It counts the things: not a label that stands at a value, not a slider, not writing placed at a point (a formula, a card), not the thing that shows the count.
- A line fitted to dots: `slope(x, y)`, `intercept(x, y)`, `corr(x, y)` and `fit(x, y, at)` are the least-squares line through the dots that have both numbers (any two properties: `slope(hours, score)`), how closely the dots keep to it, and its height at a place. Draw it as `path fn={fit(x, y, x)}`; a dot's miss is `{d1.y - fit(x, y, d1.x)}`. Move a dot and the line follows. A dot whose own x or y asks the line (a guess standing on it) is not one of its points.

`each k in 1..40: line` writes the line once for every whole number from 1 to 40 with the number filled in: in an id (`r{k}`, `h{k-1}`), a value (`x={k/10}`), an expression (`total={randint(1,6,k)}`), a name inside one (`{h{k}.height - mean(height)}`). At most 200 lines. Cued (`@word each …`) they all arrive on that word; an `each` in an `each` makes rows of columns (400 lines at most, three deep). The things are one kind, so one colour, and carry no names unless the line gives a label.

```
schema numberline prop=total range=[2,12] bin=1
each k in 1..40: mark r{k} dot roll total={randint(1,6,k) + randint(1,6,k,2)}   # forty rolls of two dice, piled by their sum
mark avg label total={mean(total)} label="mean"
Say: "After {count(total)} rolls the tallest pile is at {mode(total)}."            # say what the stage worked out, not a guess

mark p param value=0.5 range=[0,1] set=learner label="chance of heads"
each g in 1..120: mark g{g} dot game heads={sum(i, 1, 10, coin(p, i, g))}        # 120 games of ten flips: slide p and the piles move
each k in 1..100: mark q{k} dot sofar x={k} y={sum(i, 1, k, randint(1,6,i))/k}      # the average after k rolls: a running total is a sum up to k

each k in 0..4: mark s{k} dot step x={iter(x, x0, k, x - (x^2 - 2)/(2x))} y=0     # Newton's steps from x0: move x0 and they all re-flow
each k in 0..3: mark c{k} box bit value={bit(unsigned(a + b, 4), 3 - k)} label="2^{3 - k}"   # the bits of a sum, live

mark best path fn={fit(x, y, x)} label="best line"                                # the least-squares line through the dots on the plot: drag one and it follows
mark meet dot answer x={solvex(1, 1, 5, -m, 1, -1)} y={solvey(1, 1, 5, -m, 1, -1)}  # where x + y = 5 and y = m x - 1 meet: slide m and it moves
```

### Formulas

A `tex` mark is a typeset LaTeX formula (math mode, via MathJax). It is a thing like any other, so it can be focused, linked to, and morphed.

```
mark ke tex tex="E_k = \frac{1}{2}\textcolor{mass}{m}\textcolor{speed}{v}^2"
morph ke.tex -> "E_k = \frac{1}{2}mv^2 = \val{0.5*mass*speed^2}\,\text{J}" 1.5s
mark tag tex tex="E = v^2" x=4 y=30 size=30
```

- Write the formula in a quoted `tex=`, with single backslashes. Double quotes can't appear inside it.
- **A formula's letters are Latin and Greek.** A word in another script (Hebrew, Cyrillic, an accented letter) inside `\text{…}` is left out of the formula and linted `tex:`. Such a name goes in a label, a title or a block's text, which are written in Latin, Greek, Cyrillic and Hebrew letters: `label="closed system (מערכת סגורה)"`. Write it as it is read; the stage sets a right-to-left word the right way round.
- **Placement:** formulas stack in a band at the top of the stage and the schema lays out the rest below them. On axes, `x= y=` puts its centre at a data point. `size=` is the font size in px (default 38).
- **`\val{expr}`** shows a value now, with the same expressions as `{…}`: `\val{price}`, `\val{alice.balance - bob.balance}`. It updates live while the value morphs.
- **`\textcolor{id}{…}`** paints a term in the color of the thing `id` and keeps that term lit while `focus id` dims the rest, so the formula and the picture point at the same thing. Plain color names work too (`\textcolor{orange}{x}`). Don't use `\color`: it is a switch that colors everything after it.
- **Changing a formula** (`morph f.tex -> "…" 1.5s`, or re-marking with a new `tex=`) moves the symbols the two formulas share to their new places and fades the rest; what the change brings in is lit for a moment. Build an equation up step by step this way instead of making new marks.
- **A formula read aloud is written by the voice.** Put the line that brings it (`mark f tex …`, or a `morph f.tex -> "…"` that adds terms or a line) right before the `Say:` that reads it, with no cue, and read it by its numbers and symbols in the order they stand ("a times x, plus b times y"). What arrived then waits, and each term comes in on the word that says it, lit for a moment; a second sentence can read on where the first stopped. A formula no sentence reads writes itself in at once. Anything that points at a waiting part (`indicate f[part]`, a `brace of=f[part]`, a `send` landing on it) brings it in.
- **A derivation is one formula that grows.** Write the steps as `\begin{aligned} 2x + 3 &= 11 \\ 2x &= 8 \end{aligned}` (the `&` lines the `=` signs up) and morph it to add each line; annotate the move on the part it changes (`enclose of=eq[three] label="take it away"`). Separate formulas side by side read as one run-on line.
- A formula is ink (foreground color) unless it has a category, `color=` or `of=`. It doesn't use up a color.
- `--check` typesets every formula and reports TeX errors and `\textcolor` names that are neither a thing nor a color.

### Layout comes from structure

You never say where a thing goes. Position is a channel of the dictionary, like color: the engine derives it from what the script already says.

- **Data** stays where its data puts it: axes, number line, timeline, plane.
- **Links** make a flow (schema `graph`): cause on the left, effect on the right, in columns. A link that skips columns is routed through the gaps; one that runs back (a cycle, a gradient) arcs. A hierarchy (every thing has at most one parent, and something branches: a call tree, a probability tree, a taxonomy) reads top-down instead.
- **Links with no direction to flow in** make no columns. When every link is a plain connection (`link b line c1 -- c2`: a bond, a wire, a road, a friendship), or the arrows make one loop with no first step (a cycle: water, blood, the seasons), things stand by how they are joined: neighbours next to each other, a ring as a ring. So a molecule, a cycle or a network can be just marks and links under `schema graph`, with no coordinates at all.
- **Groups** (`group g part-of=[…]`) are lanes in a flow: their parts stay together in a box, and the stages of two lanes line up, so two processes can be compared side by side.
- **Order** of declaration is order on stage: left to right in a row, top to bottom in a column.
- **Formulas, cards, code, arrays and tables** stack in a band at the top.
- **Names and values** are placed beside their things by the label placer, clear of everything else.

Two words still place a thing, because they are relations:

```
mark lo  label text="lo" at=a[0]          # a pointer naming a thing (or a cell, or a span a[1:3])
mark tag label text="hot" on=sun          # touching on purpose: on= (on its top edge), in= / over= (on its centre)
mark k array items=[1,1,1] on=x[0:2]      # a row of cells seated over another's cells, aligned (a kernel on its input);
                                          # re-mark on=x[1:3] and it slides one step
mark q dot on=f x=2 label="Q"             # riding: a dot (or a label, or a vector's tail) on a curve, a line or a surface.
                                          # Give the free coordinate (x; t on a parametric path; x and y on a surface) and
                                          # the rest comes from the curve: morph q.x and Q walks along f, {q.y} and
                                          # \val{q.y} read its height, a vector at=q and a camera follow=q ride with it
```

`region= below= above= left-of= right-of= near= align= pos=` are retired: old scripts still play, the words are ignored, and `--check` says so.

### Setup lines (not part of the model)

```
title "..."
scene "Part 2"             # fade the stage out and start a fresh one (ids, colors, schema reset)
schema free | numberline [prop=score range=[0,100] bin=5] | axes [x=[a,b] y=[c,d] zero=false] | timeline | graph | sequence
wait 2s                    # a beat: nothing moves, nothing is said, the last words stay up (after a step that matters)
pause                      # wait for space / →
part "Count who tests positive"   # what this part of a lesson is called on the learner's timeline (a scene's first line)
tool "The dot product"     # after the sentence that leans on it: a card comes up there, for a lesson on that tool
answer "It stays level"    # after the question a part ends on: an answer the learner can tap instead of typing (two to four)
```

`part` and `tool` are what a lesson says about itself: they draw nothing, and whoever plays the script (the bar under
the stage, the library) reads them from it.

**Views: two pictures of one thing.** Name a schema and it becomes a view: the marks after it are laid out together, by that schema, in their own part of the stage. Views sit side by side in the order they are declared (stacked when one is a number line or timeline). A bare `schema net` selects a view again, for marks added later.

```
schema net graph label="the network"                       # boxes and links on the left …
mark x box input label="x"
schema loss axes x=[0,10] y=[0,4] label="its loss"          # … and the loss curve they produce on the right
mark L path fn={3*exp(-0.35*x)+0.3}
```

Each view has its own schema, so two plots can sit side by side with their own ranges (a signal in time beside its spectrum, two distributions). Formulas and cards still stack in the band above all of them.

**Conversations.** `schema sequence` puts its things (the parties) across the top, each with a lifeline, and draws every link as a message on its own row, in the order written: a handshake, a protocol, a request and its reply, who said what to whom.

**Histograms.** `bin=` on a number line drops each value into its bin (centred on multiples of `bin`), and a bin's samples stack into a column of dots: mark samples one by one or a beat at a time and the histogram grows (the central limit theorem, a die rolled sixty times). A column always fits above the line: as it grows its dots shrink, and past about fifty in a bin they close up into a solid bar whose height is still the count. Samples have no names unless given a `label=`.

If no schema is given, one is inferred. Paths, regions or `x=` give `axes`. `t=` gives `timeline`. Boxes, or links between things with no magnitudes, give `graph`. Anything else is `free`.

## The dictionary, as implemented

| model | channel | where |
| --- | --- | --- |
| thing | a mark with a stable id | `doMark`; there is no delete |
| magnitude | bar length / dot area, from a shared zero | `layoutFree`: one scale per property, fixed by pre-scanning every literal and running the script ahead for the values it computes |
| category | color | `colorOf`: one palette slot per category; an uncategorized thing gets its own slot, except dots and bars placed by their data on one plot, which share that plot's slot (data on one plot is a relation, axiom 3) |
| order | position | the schema's axis; in a graph, the column a thing's links give it, then declaration order within the column (`place/flow`) |
| part-of | enclosure | `drawGroup`; in a graph, a lane: its parts stay together, and stages line up across lanes |
| connected / cause | line / arrow | `drawLink`: an arc over bars; in a graph, routed through the gaps between columns (never through a box), against the flow as an arc |
| equals / similar | dashed link marked `=` / `≈` | `drawLink` |
| name, value | short text | labels; the voice carries sentences |
| change | motion | `Active` morphs; categories cross-fade color |
| voice subject | focus | everything else eases to 20% |
| the moment of a part | stress | the rest eases to 40%, the change runs at half speed (stretched to 3.5 s at most), then a beat with nothing moving; `tickStress` |

## Axioms, enforced

1. **Identity.** There is no delete verb. A re-mark updates in place. A `morph … from X` that doesn't match the real value is warned about and animated from the real value, so there are no jump cuts.
2. **Structure.** Bars share a zero baseline. Scales are per property and never jump mid-script, because the whole script is pre-scanned and run ahead: the values it computes (`{expr}`, what a morph drives through one) count as much as the ones it writes. Live, where a later beat can bring a value outside the scale, the scale moves once, eased, at the next sentence start, and the stage says so (`structure:`).
3. **Zero.** Unrelated things never share a color. Two things share ink only when the script relates them (`of=`, `on=`/`in=`/`over=`, `at=`, a name and its thing, data placed on one plot), because touching reads as a relation. Everything else is kept apart by construction where it can be (the band of formulas never reaches into a plot; a note's name never sits on another part of a formula), pulled apart in graph layouts, and otherwise reported by the checker, which sees every view's plot, ticks and title too. Where position is data (axes, number line), an overlap is reported as a lint, because coinciding reads as "equal".
4. **Continuity.** Every change is a morph with easing. New marks grow in, links draw themselves, and focus fades.
5. **Bounded focus.** `focus` lights one thing (or a group and its parts) and dims the rest, for one sentence: the one it is cued in, or the next one if it stands between sentences. Then everything is at full strength again. `stress` is the same light for the one moment a part was built for: it outlasts its sentence by one beat of stillness (at most eight seconds in all), once a part, and a second one in the same part is a `focus` and a lint (`stress:`).
6. **Decodability.** `--readback` prints the final scene in the same vocabulary, plus derived facts (max, mean, order), overlaps, recent changes and lint. `--check` re-parses that readback and confirms it rebuilds the same scene.

Readback looks like this:

```
mark alice bar account balance=70 label=Alice unit=$
mark bob bar account balance=50 label=Bob unit=$
link pay arrow alice -> bob amount=30
# derived balance: max=alice min=bob mean=60 total=120 order: alice > bob
# since: morph alice.balance 100 -> 70 done; morph bob.balance 20 -> 50 done
```

## raymanim directly

```cpp
struct MyScene : rm::Scene {
  void construct() override {
    auto c = rm::Circle({640, 360}, 100, rm::col::blue);
    play(rm::Create(c));
    play(rm::Transform(c, rm::Square({640, 360}, 180, rm::col::orange)));
    auto k = rm::Tracker(1);
    // updaters = manim's always_redraw
    c->addUpdater([k](rm::Mobject &m, float) { /* rebuild from k->value */ });
    play(rm::ChangeValue(k, 3, 2));
  }
};
```

raylib also defines a `Transform` struct, so write `rm::Transform` (or qualify everything with `rm::`, as above).
