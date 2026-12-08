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

(Section 8, later the same day: no real answer has ever had a python block, so Windows starts without them and
this piece leaves the first version's list.)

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

## 8. A second look, the same night: two friends on Windows want it

The user's questions after reading the above: what "the python blocks need a new sandbox" means; whether Windows
really forbids a line in the terminal, and whether Dan could be packaged some other way; an API key, a
subscription, or neither; how demand for a Windows version is measured. Nothing built. Outside claims are search
summaries again.

### The python blocks: leave them out on Windows

The tutor may write a few lines of Python before a scene to work numbers out (two hundred dice rolls, a sum over
many terms). That is a program written a second ago by a model, run on the learner's computer, so on the Mac it
runs locked in: no files, no network, four seconds (`sandbox-exec`, chat/compute.mjs). Windows has no such
command; "a new sandbox" is that room built again.

**Counted in the user's real chats: no answer has ever had a python block** (0 of 155 answers in 87 chats here,
0 of 3 in the one chat in Dan), though the prompt offers them. So Windows starts without them: the prompt's
section on computing is left out there, and the sandbox leaves the list of what a first Windows version needs.

If they are wanted later: Windows' own lock is AppContainer. A child process is started with a security
capabilities attribute (`UpdateProcThreadAttribute`, `PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES`); with no
capabilities it has no network, and reaches only the files its container's identity was granted. A job object
limits time and memory. Nothing was found on Python inside one: the interpreter must at least read its own
folder, which is a grant to write. And Pyodide inside a browser's worker is locked in by the browser; the two
CVEs of section 3 were Pyodide on Node.

### The install wall, more exactly

Windows allows the line. PowerShell has `irm … | iex`, Claude Code's own install is such a line, and a file it
fetches carries no Mark of the Web, so SmartScreen (the blue "Windows protected your PC") says nothing. The wall
is the second guard, Smart App Control, and it is a wall only where it is on:

- **On**: an app runs if Microsoft's cloud model trusts it or it is validly signed. Nothing allows one app.
- **Evaluation**: where a newly installed Windows 11 starts. It blocks nothing, and Windows turns it on or off
  by itself after watching the PC.
- **Off**: a PC that was upgraded from Windows 10, a managed device, and whoever switched it off (since 2026
  without installing Windows again, by secondary sources).

Where to read it: Windows Security, App & browser control, Smart App Control. **For two friends the first
question is their own PC's state.** Not found stated anywhere: that an unsigned program started from PowerShell
is blocked when it is on (believed: it is a rule about what may run, not about where a file came from); whether
it looks at scripts at all (App Control's script enforcement leaves alone what a host like Node runs: an allowed
host runs any script).

### Four ways to package it

1. **Unsigned, by the line.** Runs wherever Smart App Control is not on. Free. Right for testers.
2. **A certificate.** For an individual about 149 to 219 dollars a year from resellers (an identity check; the
   key on a hardware token or in a signing service; at most 458 days a certificate since 2026-03). Runs
   everywhere. It is Windows' Developer ID.
3. **The Store.** Free for individuals, and an MSIX package is signed by the Store itself (an exe or MSI
   handed in must come signed). Installing and updating become "get it in the Store". Not known: whether an
   app that starts another program (Claude Code) and carries a Node and a Python is certified.
4. **No program of ours at all: the stage in the browser.** The engine built for WebAssembly (raylib has a web
   target), the stage a canvas in the page; what runs natively is Node, signed by its makers, and Claude Code,
   signed by Anthropic. Nothing unsigned to block. It costs most of the engine's edges: the voice through the
   browser's audio, formulas typeset in the page, fonts carried (a page cannot read the system's, and layout
   is measured in the stage's font, so every golden moves), covers and saved videos (a headless engine has no
   browser). It gives: the stage as an element of the page (what `tutor trial` asks of the Mac app is simply
   so), Linux, and the first half of any hosted Dan.

The view: 1 for the two friends, 2 on the day Windows is for everyone, 3 worth one submission once a package
exists, 4 only if a hosted Dan becomes the plan (below), because then it is needed anyway.

### Building with no Windows machine

GitHub's hosted Windows machines are free for a public repository: every push can compile the engine and run
the unit tests and `--check` there (no display: whether a snapshot can be taken is not known). The window needs
a friend's eyes. A virtual machine on an Apple silicon Mac is Windows on ARM; the friends' PCs are x64.

### Who pays for the AI

What a learner needs today is a Claude plan whose Claude Code runs Opus. Whether the 20 dollar plan does, in
late 2026, secondary sources disagree (two say yes, one older says Opus is billed apart there): to read on
Anthropic's own page before a friend is told what to buy.

- **Their own plan** (today). Costs the author nothing, and is no business.
- **Their own API key.** Works already (`ANTHROPIC_API_KEY` in the environment); a field in Settings is small.
  About a dollar a lesson of five parts and 15 to 20 cents of voice, so past some sixteen lessons a month a
  plan is cheaper. The usual way of small AI tools ("bring your own key").
- **A paid Dan on the author's key.** The key cannot be inside the app, so: a server with accounts, a meter and
  limits; the Claude side rebuilt on the API (a plan's sign-in may not be resold); payments (Stripe does not
  serve sellers in every country; a merchant of record such as Polar or Lemon Squeezy pays out to more and
  handles sales tax, for about 5% and 50 cents a payment); a tax registration, refunds, support, and lessons
  that pass through the author's server. At 20 dollars a month it breaks even near sixteen lessons, and a
  learner who studies daily costs more than they pay unless capped. Its natural shape is Dan as a website
  (way 4 above with this): no install, any system, no AI subscription of the learner's. Months of work.

The view: the first stays. The key field when a friend says they have no Claude plan and will not get one: it
is the bridge, and the first evidence that anyone pays by the lesson. The paid Dan not at five users: first
evidence that strangers want it. Another assistant stays behind the by-hand test of section 5.

### How demand is measured

What is usual, weakest evidence last:

- **A pre-order**: money before the thing exists.
- **A waitlist behind a button** (a "fake door"): "Windows: tell me when it is ready", sign-ups counted against
  visitors (the bar usually quoted is 5 to 10%), and an honest "not yet" behind the click.
- **What visitors run**: the share of each system among a page's visitors, from web analytics.
- **Talking to users** about what they did, never what they would do ("The Mom Test").
- **A board or an issue to vote on**, for people who already use it.
- **A survey of users** (Sean Ellis's question: 40% "very disappointed" without it), which means something
  from some dozens of answers on.

For Dan now, with a handful of users: ask them. Three questions for the two friends: which Windows and what
Smart App Control says; which AI they pay for; whether they have half an hour to be the first tester. For
strangers, one line on the page with a place to leave an address or a thumb (a public issue keeps nobody's
address), on the user's word; the website has no analytics today.

### Not checked, this time

Smart App Control against an unsigned program fetched by PowerShell, on a real PC; Python in an AppContainer;
the Store's verdict; what the 20 dollar Claude plan runs in Claude Code; whether the merchants of record take
an individual without a company; the engine built for the web at all.

## 9. A third look: the first run, and a seam for another assistant (2026-12-08)

Asked: make the set-up "the easiest" for people who "might have Gemini … Claude … ChatGPT". Read in the code
(`#welcome` in chat/index.html, `setup`, `signedIn`, `signInLine` in the server and chat/claude.mjs); nothing
was run, installed or signed in to, and neither Codex nor Gemini's command line is on this Mac.

**What a friend does today.** Three lines pasted into a terminal (Dan's, Anthropic's for Claude Code, the
sign-in), one sign-in in the browser, and they need a paid Claude plan before any of it is worth doing. The
window "Set up Dan" opens by itself, ticks each step off when it is done and names `claude` by its full path
(a terminal opened before the install does not have it yet). A sign-in that has run out is said in words.

**Where it still trips, from reading.**
- "All set" is said when Claude Code is installed and signed in. Whether the plan can run the tutor's model is
  only found at the first question, as an error in the answer.
- Two of the three pastes happen after Dan is already open, in an app the friend has to find (Terminal,
  PowerShell).
- Nothing tells a friend with no Claude plan, before they install, that Dan cannot answer them.

**What I would build, in this order.**
1. *Two buttons where there are two pastes.* "Install Claude Code" runs Anthropic's own line as the server's
   child and shows what it says; "Sign in" starts `claude auth login`, which opens the browser. The lines stay
   underneath as the way that always works. Dan then runs somebody else's installer, so only on that click, and
   the button says whose it is. **Not known**: whether the sign-in completes with no terminal attached (it may
   ask for a pasted code). To be tried in a new macOS user account and a new Windows profile, which is an
   install and a sign-in: the user's to say yes to.
2. *One small real question as the last step of set-up*, on the tutor's own model: "All set" then means an
   answer came back, and a plan that cannot run the model is told there, in the same words the answer's error
   uses now. It costs the friend a few hundred tokens once.
3. *A Developer ID* ends the terminal on the Mac altogether (a download button). Already the user's call.

**A seam for another assistant, before any second assistant.** What Dan asks of Claude Code is seven things:
start a conversation with the tutor's prompt in place of the assistant's own, hand the text over as it is
written, resume a conversation by its id, fork one (Explain again, the part made ahead), say what a call took,
and for the set-up say whether it is installed and whether it is signed in. Today those are a dozen names in
chat/claude.mjs (`claudeArgs`, `claude`, `claudeAt`, `signedIn`, `signInLine`, `CLAUDE_INSTALL`,
`savedSession`, `lostSession`, `failure`, `modelHelp`, `startError`, `ask`), the event loop in `startClaude`
(server.mjs), and `usageOf`, `meterOf` and `PRICES` (usage.mjs). The event shapes of Claude Code's stream are
read in all three files.

The seam is one module an assistant (`chat/assistants/claude.mjs`) that turns its own stream into four events
(`text`, `session`, `usage`, `done` with an error in words) and answers the two set-up questions; the server
and the usage log speak to that and to nothing of Claude Code's. It changes no behaviour, and the suites that
run over the stand-in (`tests/claude-session.mjs`, `tests/lesson.mjs`, `tests/usage.mjs`) hold it. Two days. It
is worth doing only once a second assistant has passed the test below: until then it is a layer with one
thing behind it.

**Which assistant is used is never a setting.** Dan uses the one that is installed and signed in; when two
are, Claude, which every habit in the prompt was measured on. The set-up asks at most one question, and only
when nothing is installed: which of them the friend already pays for.

**The test that comes before any plumbing** (section 6 of this note, unchanged): the built prompt given by
hand to the other assistant's strongest model for six of the eval's questions, each scene through `--check`
and played, with the bar written first. Not run tonight: it needs their command line installed and a plan
signed in.

**What changed since the first look.** The engine now works out what a scene states (draws, counts, steps,
bits): a model no longer has to do that arithmetic or write python for it. That takes away one of the ways a
weaker model gets a lesson wrong. Plausible, not measured.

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

For section 8:

- Smart App Control's states: https://support.microsoft.com/en-us/windows/security/windows-security/app-browser-control-in-the-windows-security-app ,
  https://www.windowslatest.com/2025/12/16/microsoft-confirms-you-can-soon-disable-smart-app-control-without-reinstalling-windows-11/ ,
  https://endpointweekly.com/blog/smart-app-control-vs-wdac-signing.html
- Script enforcement and hosts it does not see: https://learn.microsoft.com/en-us/windows/security/threat-protection/windows-defender-application-control/design/script-enforcement
- Certificates for an individual: https://cheapsslsecurity.com/fastssl/code-signing-certificate.html ,
  https://codesigningstore.com/cheap-code-signing-certificates
- The Store signs MSIX, not an exe or MSI: https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/code-signing-options ,
  https://learn.microsoft.com/en-us/windows/apps/distribute-through-store/how-to-distribute-your-win32-app-through-microsoft-store
- AppContainer: https://learn.microsoft.com/en-us/windows/win32/secauthz/implementing-an-appcontainer ,
  https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-updateprocthreadattribute ,
  https://docs.rs/crate/rappct/0.12.4/source/EXAMPLES.md
- What the Claude plans run: https://threatfrontier.com/articles/claude-pro-vs-max-claude-code-limits-opus-5-5 ,
  https://claudelog.com/claude-code-limits/ , https://www.mindstudio.ai/blog/claude-pricing-plans-explained
- Merchants of record: https://polar.sh/docs/merchant-of-record/supported-countries ,
  https://docs.lemonsqueezy.com/help/getting-started/supported-countries , https://payhip.com/blog/paddle-alternatives/
- Measuring demand: https://userpilot.com/blog/fake-door-testing/ ,
  https://www.revenuecat.com/blog/growth/customer-validation-subscription-app ,
  https://www.typeform.com/blog/market-validation-how-to-test-demand-before-you-build ,
  https://cut-the-saas.com/guides/how-to-validate-a-startup-idea
