# Dan on Windows, and Dan with another assistant

2026-12-06. Research and a view; nothing built. The question: friends on Windows want to try Dan, how hard is an
identical version for Windows; and what if someone has ChatGPT (Codex) or Gemini instead of Claude.

How this was checked. The code was counted and read here. Every outside claim is a **search summary**: no page was
opened in full, and several sources are blogs. Where sources disagree, or a claim rests on memory of an API and
not on a page, it says so. Sizes of work are an engineer's judgement, not measurements.

## 1. What in Dan is the Mac's alone

About 23,500 lines make Dan (engine 17,700 of C++, server 2,900 of JavaScript, the page 1,500, the window 440,
the installer 240, the release tool 360, the launcher 130). What only a Mac can run is about 1,200 of them, 5%:

| piece | today | on Windows |
|---|---|---|
| the window (`app/shell.mm`, 18 `shell…` functions) | Cocoa and WKWebView; the stage's view laid over the page | written again on WebView2; the stage as a child window over it |
| the engine's calls to the system (about 15 places) | `_NSGetExecutablePath`, `posix_spawn` for the formula typesetter, `popen` of ffmpeg, `fcntl`, `SIGTERM`/`SIGPIPE`, `setenv`, `chdir`, three `#ifdef __APPLE__` blocks | each has a Windows counterpart; raylib, GLFW, libcurl and the audio are cross-platform already |
| fonts (`loadGlyphs`) | four macOS font files by path | Arial and Courier New are on Windows too; Andale Mono and Arial Unicode are not. Layout is measured in the stage's font, so "identical" means carrying the same font files or accepting moved labels |
| the stage's pipes | the server talks to the stage over descriptors 3, 4 and 5 | numbered descriptors do not pass between a C++ parent and a Node child the same way; named pipes or a local socket |
| python blocks (`chat/compute.mjs`) | `sandbox-exec`, and `resource.setrlimit` inside the runner | neither exists on Windows. A job object with a restricted token, or an AppContainer. Not Pyodide: see section 3 |
| small things in the server | `open` to reveal a file, `/usr/bin/which`, `~/Movies`, `~/Library/Application Support`, `pdftotext` | `explorer`, `where`, the Videos folder, `%APPDATA%`; Claude Code's own folder is its own on both |
| the install line (`install.sh`, bash) | `curl … | bash`, two renames, SIGTERM to an open Dan | a PowerShell script, `irm … | iex`: the form Claude Code's own Windows installer has |
| the release tool (`tools/release.sh`, zsh) | `codesign`, `lipo`, `vtool`, a Node and a Python for macOS | built on a Windows machine (GitHub's Windows runner), with Node's and Python's Windows builds |
| the tests | bash, and the hidden-window hooks that live in `shell.mm` (`TUTOR_APP_SHOT`, `TUTOR_TOUCH … ,window`) | Git Bash runs many as they are; the hooks are written again with the window |

Nothing in the design is in the way. The language, the layout, the checker, the voice, the page and the server's
logic are the same code on both.

## 2. What was found about Windows

- **Claude Code runs on Windows natively.** `irm https://claude.ai/install.ps1 | iex` in PowerShell, Windows 10
  1809 or later, no administrator, Git for Windows optional (an older page on Anthropic's own domain still says
  Git is required: the newer documentation is taken as right). So a Windows friend's first two steps are the
  Mac's: install Claude Code with one line, sign in.
- **WebView2 is part of Windows 11.** On Windows 10 most PCs have it; Microsoft's guidance is to carry its 2 MB
  bootstrapper for the rest.
- **The stage over the page.** In WebView2's ordinary ("windowed") hosting the web view is a child window. A
  second child window above it is plain Win32, and that is the arrangement Dan has on the Mac. The reverse, the
  page drawing over the stage, is the "airspace" problem there as here; Microsoft's way round it is "visual
  hosting" through DirectComposition, a larger piece of work. *Not found in any source: an OpenGL child window
  over a WebView2. Believed from how Win32 child windows work; nobody here has run it.*
- **The microphone could be simpler.** WebView2 is Chromium, so the page's own recorder (already written for a
  browser) should work with a permission handler, where the Mac's web view needed the window to record. *From
  memory of the API, not looked up.*
- **Signing is the wall, and it is higher than on the Mac.**
  - SmartScreen's warning hangs on the mark a browser puts on a download; a file fetched by PowerShell or curl
    carries none. So the line-in-a-terminal trick carries over.
  - **Smart App Control does not care how the file arrived.** It asks Microsoft's cloud whether the app is known;
    if not, it wants a valid signature, and an unsigned app is blocked, with no way to allow one app. It is on by
    default only on some new installs of Windows 11; how many friends' PCs have it on is not known. Sources
    disagree on whether it can be turned back on without a reinstall.
  - Microsoft's cheap signing service (about 10 dollars a month) takes individuals only in the US and Canada.
    Elsewhere an individual buys an OV certificate, 150 to 300 dollars a year.
  - **The Microsoft Store is free for individuals since September 2025** (nearly 200 markets) and signs an MSIX
    package itself: no certificate. Whether an app that carries Node and Python and starts another vendor's
    command-line tool passes its certification was not found.
- **Seeing it.** No Windows window can be seen from this Mac. VMware Fusion (free for personal use) runs Windows
  11 for ARM on Apple silicon and is reported to give the guest OpenGL 4.x (reports are from 2022 to 2024, and
  one disagrees on the version); Windows for ARM runs x64 programs by translation. UTM gives a Windows guest no
  3D. GitHub's Windows runner builds and runs headless tests for a public repository; whether the engine's
  hidden-window snapshots run there (software OpenGL) is not known.

## 3. The python sandbox is the one piece that needs care

A python block is code the model wrote, run on the learner's machine. On the Mac it runs under `sandbox-exec`
with CPU and file-size limits. The tempting cross-platform answer is Python compiled to WebAssembly (Pyodide)
inside Node. **It is not a sandbox**: a talk at DEF CON 34 showed seven products that relied on it, and two CVEs
(n8n's, rated 9.9, and Grist's) reached the host through `ctypes`. On Windows the sandbox has to be the system's:
a job object for time and memory, and a restricted token or an AppContainer for files and the network. Until that
exists, a Windows build would have to run python blocks unsandboxed or not at all, and neither is "identical".

## 4. How big, and in what order

Judged against this project's own history: the Mac app, its installer and the release tool took from 2026-11-27
to 2026-12-06 of daily sessions. Windows is roughly that work once more, in four steps that each end in
something a friend could run:

1. **The engine and the server on Windows, stage and page as two windows** (the plain mode the code already has:
   a browser beside the stage). No app window, no installer: a folder one tester unpacks. One to two weeks of
   sessions. This is the smallest honest "try it out".
2. **One window** on WebView2, with the hidden-window test hooks. One to two weeks, and most of the risk: the
   keyboard and pointer faults found on the Mac in December will come back in Windows' own shapes.
3. **The install line, updates and the release tool**, and the signing question settled. About a week, plus
   whatever Microsoft takes.
4. **The rest of identical**: the sandbox, the microphone, Save video, pinch and scroll.

After that the cost does not end: every feature is built and tried twice, every release is two packages, and
complaints arrive from a system the developer does not use. Hover and click were dead in the Mac app for a day
and no test saw it; on Windows there would be nobody at the screen at all.

## 5. Another assistant: what Dan asks of Claude Code

Read from `claudeArgs` and the server: a headless process with JSON events both ways, one per chat; the text as
it is written (sentences go to the stage while the answer is still being written); the tutor's own instructions,
no tools, no MCP servers, none of the user's customisations; a named model and thinking level; a conversation
resumed by id, and **forked** ("Explain again", the next part made ahead); images and PDFs in a message; token
counts and the plan's meter in the events (the guard on parts made ahead reads it); whether it is signed in.

- **Codex (OpenAI) can do all of it, on paper.** `codex exec --json` runs headless with JSON Lines events and can
  resume; `model_instructions_file` replaces the built-in instructions; `codex app-server` is a JSON-RPC
  interface with threads that start, resume and fork and a notification that streams an answer's text as it is
  written. *Whether `exec --json` itself streams text in pieces was not settled; the app-server does.* OpenAI is
  also the vendor inviting this: it made "Sign in with ChatGPT" an official way to use a Plus or Pro plan inside
  third-party developer tools, with named launch partners (secondary coverage; the dates disagree, and whether a
  small unlisted app qualifies was not found). Starting the Codex the learner installed and signed in to
  themselves is the same shape as what Dan does with Claude Code.
- **Google's side is moving.** Gemini CLI stopped serving personal accounts (free, AI Pro, Ultra) on 2026-06-18;
  they were moved to Antigravity CLI (`agy`). It has a headless mode with `--output-format stream-json`. Not
  found: a way to give it Dan's instructions; what its free plan allows (sources contradict each other); an
  answer to a forum question on whether starting `agy -p` from another program is within its terms. One open bug
  report: a large prompt in headless mode comes back empty and "successful", and Dan's prompt is about 38,000
  tokens. Not ground to build on this year.
- **The plumbing is the small part.** An adapter for one more command-line tool is days. The tutor is the large
  part: every habit in the prompt was measured on Opus with long thinking. This project's own record: a small
  open model fell far short (October); a friend's lessons on Sonnet with medium thinking were poor enough that the
  model left Settings (2026-12-04); the same questions on Sonnet came out thinner and read more algebra aloud.
  Another vendor's model is a third tutor, to be measured on the question sets and very likely taught with a
  prompt of its own, and from then on every complaint about a lesson has a "which model" in it.
- **What it costs to find out, with no product code:** six questions from the eval set, the system prompt as
  `chat/system-prompt.mjs` builds it, asked by hand of Codex and of Gemini; each scene through `./tutor F --check`
  and played. An hour or two, and it says whether the plumbing is worth a day.

## 6. The view

- **Windows: possible, and not now.** Nothing blocks it and 95% of the code crosses as it is. The price is not
  the port, it is a second system for good, a signing cost the Mac does not have, and a machine to see it on.
  Worth starting when three things are true: 1.0.x has been with Mac friends for a few weeks without a new
  class of fault; the verdict on the stage under the page is in (it decides how the Windows window is built);
  a Windows PC or a working VM is at hand. Then step 1 for one Windows friend who agrees to be the tester.
- **Another assistant: no, for now.** If ever, Codex first, only after the by-hand test shows it writes Dan
  that checks clean and teaches, and never as a choice in Settings: Dan would use what the learner is signed in
  to. Google waits until its tool settles.
- **Windows before another assistant.** Windows gives the same tutor to more people. Another model gives a
  different tutor to the same people.
- Both together are two systems times three assistants: six Dans for one developer.
- Today, for a Windows friend: a saved video of a lesson shows what Dan is. For a friend with ChatGPT only: a
  month of a Claude plan is the honest answer.

## 7. Not checked

An OpenGL child window over WebView2; WebView2's microphone permission; how many Windows 11 PCs have Smart App
Control on; the Store's verdict on an app like Dan; OpenGL in a Windows VM on Apple silicon in 2026; the
engine's snapshots on GitHub's Windows runner; Codex on Windows; whether `codex exec --json` streams text in
pieces; OpenAI's own terms for an unlisted app; Antigravity CLI's free plan, terms and instruction override;
any lesson written by a model that is not Claude's since October.

## Sources (search summaries, 2026-12-06)

- Claude Code on Windows: https://code.claude.com/docs/en/setup
- WebView2 distribution: https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution ;
  windowed and visual hosting: https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/windowed-vs-visual-hosting
- Mark of the Web and SmartScreen: https://textslashplain.com/2016/04/04/downloads-and-the-mark-of-the-web/ ,
  https://textslashplain.com/2024/11/15/best-practices-for-smartscreen-apprep/
- Smart App Control: https://support.microsoft.com/en-us/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions
- Signing options: https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/code-signing-options ,
  https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart
- The Store, free for individuals: https://blogs.windows.com/windowsdeveloper/2025/09/10/free-developer-registration-for-individual-developers-on-microsoft-store/
- Pyodide is not a sandbox: https://www.cyera.com/research/sandcastles-not-sandboxes-how-one-architectural-flaw-exposed-seven-products ,
  https://www.esecurityplanet.com/threats/def-con-34-one-pyodide-flaw-exposed-seven-products/
- Windows in a VM on Apple silicon: https://knowledge.broadcom.com/external/article/315609/features-of-windows-11-vm-on-vmware-fusi.html
- Codex: https://developers.openai.com/codex/noninteractive , https://developers.openai.com/codex/config-reference ,
  https://developers.openai.com/codex/app-server.md ; Sign in with ChatGPT: https://thenewstack.io/sign-in-with-chatgpt/
- Gemini CLI and Antigravity CLI: https://github.com/google-gemini/gemini-cli/discussions/27274 ,
  https://antigravity.google/docs/cli/reference/ , https://github.com/google-antigravity/antigravity-cli/issues/840 ,
  https://discuss.ai.google.dev/t/antigravity-cli-agy-is-non-interactive-use-p-launched-from-a-terminal-ai-coding-assistant-allowed-under-the-additional-terms/205902
