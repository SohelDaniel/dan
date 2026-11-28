# Plan: the tutor as an app, with courses and a map (started 2026-11-27)

The user's call after `reports/Teaching method audit 2026-11-27.md`: build all of its proposals, and make the
tutor a real app: an icon in the Dock, one window with the stage inside it, courses (workspaces whose chats share
files and memory), standalone chats beside them with memory of their own, and lessons kept so they open fast.

Branch `tutor-app`. Each phase ends in something the user can see, with tests and a commit. Mark a phase done here
when it is; the handoff's "Open" points at this file.

## What it should be like to use

Click the icon. One window opens: a sidebar (Courses, Chats), the stage, and a line to ask on. No second window,
no browser tab, no command to remember: the app starts and stops everything it needs.

A **course** holds its material (files added once, for every chat in it), its **map**, and its chats. The map is
the picture on the box: the one question the course answers, the three or four questions under it, the parts and
which are done, the picture each idea is drawn in, the course's notation. The tutor is given the map with every
question, keeps it current, and says where each piece sits. A **chat** outside any course has a small map of its
own. An answer to a topic-sized question is a lesson planned whole and played in parts: each part ends by placing
its piece and asking one thing, and "Continue" plays the next. Every answer's scene is kept, so an old lesson
replays at once, and its video can be saved.

## Decisions (made; say so before changing one)

- **One process owns the window.** The engine binary is the app (`tutor --app`): its window holds a web view (the
  interface, served by the chat server) and the stage's own view placed over the page's canvas element. Proven by
  a spike on 2026-11-27: the stage scaled into its pane, clip rectangles scaled with it, the mouse mapped to stage
  coordinates within a pixel. Alternatives dropped: streaming frames to a page (soft, laggy), a WebAssembly port
  of the engine (months: voice, typesetting and files would all need new plumbing), Electron or Tauri (a large
  download for a window we can already make with the system's own frameworks).
- **The app starts the server**, as its child, and talks to it over two pipes (lines to the stage, events back):
  the protocol of `--stdin`, on different descriptors. The CLI (`tutor`, `tutor write`, lectures, evals) keeps
  working as it does.
- **One interface.** `chat/index.html` is replaced, not kept beside a new one. In a plain browser the same page
  works without the stage pane.
- **The look comes from the desktop's theme** when one is present (`~/.config/desktop-rice`), read at run time,
  with the stage's own palette as the fallback. No colours typed by hand.
- **Data stays where it is.** Chats remain in `chat/sessions/`; a chat in a course carries `course` in its
  `session.json`. New: `chat/courses/<id>/` (`course.json`, `map.md`, `files/`, `files.json`). All of it is the
  user's data and gitignored. Nothing existing is moved or rewritten.
- **The learner profile stays global** (who they are, how they learn). What they have covered in a course lives
  in that course's map.
- **Prompt changes are habits with a reason and an example**, on trial, never strict rules (the user's caution).

## Axioms

Nothing here gives Claude pixels or positions. The map is context, not markup. The canvas scale is one transform
around the whole frame: layout, the checker and saved videos still work in the 1280 x 830 frame. Identity and
continuity are untouched. Decodability: a replayed lesson is the same `.dan` that played.

## Where it stands (2026-11-27)

Phases 1 to 5 are built and committed, and the app is installed on the author's Mac. Of phase 6: each past
answer replays by itself; the MCP tools and `tutor` open the app; the Dock entry is in the desktop's own setup
script. Still open in phase 6: a picture per answer, videos per chat in the background. The user has used it
daily since 2026-11-28; what that turned up (typing that lagged, a list that did not scroll, a blank page when
opened from the Dock, a fresh chat that remembered) is fixed and in `docs/history.md`. See "Open" in the handoff
for what was and was not checked.

## Phases

1. **The stage in a pane.** A frame transform (scale and offset) around all drawing, clip rectangles and the
   mouse through it; scale 1 everywhere it is not asked for, so no baseline moves. *Test:* a scaled snapshot
   equals the unscaled one resized; unit test for the mapping.
2. **The app shell.** `--app`: the window (web view + stage view, full-height sidebar under a clear title bar),
   the server as a child on pipes, quit closes both; `tutor app install` builds `Tutor.app` (icon, ad-hoc
   signature) in `~/Applications`. The server learns "attached stage" (no spawn; voice changes without a restart).
   *See:* the present interface inside the app, the stage in its pane.
3. **Courses and maps on the server.** Stores and API for courses, their files and chats; the map (course or
   chat) given with every question and written back through a ```map block; a course planned from its files in
   one call (as lectures are). *Test:* `tests/courses.mjs` over a stub, as `tests/mcp.mjs` does.
4. **The interface.** Sidebar (courses, chats), a course page (map as parts with their state, files, chats), the
   chat with its parts strip and Continue, past answers with replay. Themed.
5. **Teaching.** The prompt: the question first and as the title, a guess, each piece placed, one home picture
   and a new angle inside it on a repeat, topic-sized questions as a lesson in parts. One worked example. Measured
   on Bayes against the video and on a few questions with profiles; frames looked at.
6. **Kept lessons.** A frame and a replay for every answer; videos rendered in the background per chat; the MCP
   tools open the app instead of a loose window; the Dock entry through `rice system`.

## Known gaps to close along the way

- "Pause and ask" opens a second stage window (`chat/explain.mjs`): it should use the pane.
- A lecture played from the browser opens its own window: same.
- Formulas are rasterised for the window's pixel density, not the pane's scale: check sharpness above scale 1.
