# The chat

The part of Dan that talks to Claude and to the stage: one Node server with no dependencies (`server.mjs`) and one
page with no build step (`index.html`). The app starts it; the engine is a separate program it writes Dan markup
to. What Dan is, how to install it and the language itself are in the [README](../README.md).

## By hand

```
make && make tex                 # once: builds ../tutor, installs MathJax for formulas
node chat/server.mjs             # the page in a browser, the stage in a window of its own, on the last chat
node chat/server.mjs --new --mute --port 4800
```

It answers through Claude Code (`claude -p`) with your own sign-in. If `ANTHROPIC_API_KEY` is set, Claude Code bills
the API instead, and the server warns you. The model is Opus with long thinking and is not a setting: every habit in
the prompt was measured on it.

## How an answer is made

1. A question comes from the page: typed, tapped, or spoken and written down (`hear.mjs`).
2. Each chat has one persistent Claude Code process: stream-json, no tools, no MCP servers, started in an empty
   folder with none of your Claude Code customisations (`claude.mjs`). Its system prompt is fixed
   (`system-prompt.mjs`: `prompt.md`, the worked examples in `examples/`, `toolbox.md`, and the language section of
   `../README.md`). With each message it is given what is on the stage, the lesson's map, a course's map and files,
   and the note on how to teach this learner.
3. It answers in fenced blocks: a hidden ```` ```plan ````, a ```` ```scene ````, and when they are needed
   ```` ```python ```` (data to compute), ```` ```map ```` and ```` ```course ```` (the parts of the lesson and of
   the course), ```` ```memory ```` (the note). Nothing else is shown.
4. Scene lines go to the stage while Claude is still writing, one beat (a sentence and the lines after it) at a
   time (`beats.mjs`). The engine speaks, draws and reports each word; the page lights the transcript and moves the
   bar under the stage.
5. The finished scene is checked by the engine (`--check`), and what it finds goes to Claude with the next message.

A word from you while it talks is an interruption: Claude is told what you had heard by then.

## What is yours

None of this is in git. From a checkout it lies here; in the installed app it is in
`~/Library/Application Support/Dan`, where an update never reaches (`paths.mjs`).

| where | what |
| --- | --- |
| `sessions/<id>/` | a chat: its transcript (`messages.jsonl`), Claude's session id (`session.json`), the scene of each answer (`turns/NNN.dan`), the stage as it stands (`state.dan`), files you attached |
| `courses/<id>/` | a course: its files, its map, its chats |
| `memory/learner.md` | the tutor's note on how to teach you (how to talk, which pictures work), read by every chat. Nothing about your life or what you know goes in it |
| `usage/` | what each call to Claude took, one line a call (`tutor usage`) |
| `settings.json` | the voice, the look, how fast a lesson plays |
| `library/` | scenes you kept for the tutor to reuse |

## Files

| file | what |
| --- | --- |
| `server.mjs` | questions in, a persistent Claude per chat, the fences and the beats, the stage's events to the page, interruptions, the player, covers, cards |
| `index.html` | the interface: courses and chats, the stage's pane with the bar under it, the Lessons page, Settings |
| `prompt.md`, `toolbox.md`, `examples/` | how to teach; the moves, each a complete checked scene (`tests/toolbox.mjs`); five whole scenes, each beat annotated with why |
| `system-prompt.mjs` | builds the system prompt the same way for the server and the eval |
| `claude.mjs` | how every Claude of the tutor's is started, one call outside a chat's own process, what went wrong in words |
| `beats.mjs`, `player.mjs` | what goes to the stage and when; a lesson's parts and spoken lines, and what each press of the bar means |
| `courses.mjs`, `course-prompt.md`, `chats.mjs` | courses and their maps; the chats as folders and what a chat's menu does |
| `aside.mjs`, `cards.mjs`, `ahead.mjs` | "Explain again"; a tool's card and its side lesson; the next part, made ahead |
| `lessons.mjs`, `covers.mjs`, `opening.mjs`, `openings/` | the Lessons page and its covers; what a new chat shows before anything is asked |
| `compute.mjs`, `ingest.mjs`, `hear.mjs` | python blocks in a sandbox; the files you attach; a spoken question written down |
| `settings.mjs`, `theme.mjs`, `voice-key.mjs` | what you chose; the look, for the page and the stage; the voice's key |
| `usage.mjs`, `paths.mjs`, `update.mjs` | the usage log; where the tutor's files are and where yours are; "Check for updates" |
| `icons/` | the interface's icons (Lucide, ISC) |
| `mcp/` | the tutor as tools for other Claude chats |
| `exemplars/` | nine earlier examples, kept as regression scenes (golden, append), not in the prompt |
| `idioms.md`, `idioms/` | moves mined from 3Blue1Brown's code (`tools/mine`), kept as data and checked scenes |

## Explain again

The button at the right of the bar under the stage (or a line starting with `?` typed in the question box or on the
stage: `?why is that 6`). The lesson stops at the sentence it is on; the stage writes down what you see and the scene
as of that moment; a fork of the lesson's Claude conversation, thinking quickly, writes a short scene that explains
that step another way and continues from that picture; it plays on the same stage, and the lesson then goes back to
the sentence it was cut at. The lesson's tutor hears of it with your next message. Code: `chat/aside.mjs`,
`explainAgain` in `chat/server.mjs`, `#!capture` / `#!pause` in `main.cpp`.

## The next part, made ahead

Between "Continue" and the first word there used to be most of a minute of thinking. So when a part has been
written and the lesson's map has a part still to come, a fork of the conversation is asked for the next one while
you listen. Press Continue, or tap one of the answers the part ended on, and it plays at once, and the chat goes on
in the conversation it was written in. Say anything else and it is thrown away and your words are answered as
before. It costs an answer whether or not it is played, so a guard holds it back when Claude Code reports that 80%
of one of your plan's limits is used, and when most of what was made in the last week was thrown away. Settings
shows the meter and the count; `tutor usage` prints them. Code: `chat/ahead.mjs`, `makeAhead` and `takeAhead` in
`chat/server.mjs`.

## Computing: python blocks

A reply may carry ` ```python id=walk seed=7 ` blocks that compute data (standard library only) and hand it back with
`out(key=value)`. The server runs each in a sandbox (macOS `sandbox-exec`: no network, no reading the home folder, no
other programs; CPU and time limits; results cached by code and seed) and writes the values into the scene lines that
use them (`items={walk.steps}`, `Say: "… {walk.end}"`, `each v in walk.steps: mark s{i} dot …`) before the engine sees
them, so the engine only ever gets literal data and every axiom holds. Marks made by one `each` share one category and
carry no names from their ids. Code: `chat/compute.mjs`; tests: `tests/compute.mjs`.
