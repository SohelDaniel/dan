# A download button and updates: research, an audit, a plan

2026-12-06. Research only: nothing was built and no file outside this note, the handoff and the history changed.

**Asked** (the user, while testing the build): an easy way for people to download it and to get each update, "more
of an app type situation where they don't have to really clone it again from GitHub"; a section for it on their
own website with a "download" or "try now" button that leads to a page of its own; on that page "if it isn't
downloaded, you can press download; if it's downloaded but needs an update, you can press the update"; open to
"some sort of Claude technology … something free" for watching for updates; and the naming: "it shouldn't be
tutor. The whole technology basically is a .dan file, and the tutor … is a wrapper around it". "Don't write any
code. Confirm the plan with me."

How each source was read is marked: **[full]** opened and read whole (through one fetch agent, quotes kept),
**[search]** a search engine's summary only, **[local]** read or measured on this Mac.

## 1. What is there today

**The app is a window onto the repository, not a thing by itself** [local].
- `Tutor.app` is the engine binary in a bundle whose `Info.plist` holds the repository's path and the installing
  terminal's `PATH`. Take the repository away and the app has nothing to run.
- The engine links Homebrew's raylib as a dynamic library (`/opt/homebrew/opt/raylib/lib/libraylib.600.dylib`) and
  is built for this Mac's own system: `minos 26.0`, arm64. On a Mac with an older macOS, or without Homebrew's
  raylib, the binary does not start. (A friend on macOS 14 runs it only because they built it there.)
- It starts `node` (the chat server, the formula typesetter with 40 MB of MathJax), `claude`, `python3` (python
  blocks: the standard library only), and optionally `ffmpeg` (Save video), `pdftotext`/`pdfinfo` (long PDFs),
  `git` (the build's id in the usage log). A Mac out of the box has none of these; `python3` is there only once
  Apple's command line tools are.
- **Everything the learner makes is written inside the repository**: `chat/sessions`, `chat/memory`,
  `chat/courses`, `chat/usage`, `chat/library`, `chat/settings.json`, `.inworld_key`, `.tutor_cache`. An app that
  is replaced whole at each update cannot keep its data inside itself.
- It is signed ad hoc. This Mac has an "Apple Development" identity (the free kind) and no "Developer ID
  Application" certificate; Xcode and `notarytool` are installed.
- The version is a fixed "1.0", build "1". The bundle's id is `com.tutor.app`.

**The website** [local]. The portfolio (its repository is `SohelDaniel.github.io`, public; Astro and Tailwind, a
static site on GitHub Pages under the user's own domain; every push to `main` deploys and it rebuilds daily).
One page (`src/pages/index.astro`) with a Projects section; each project is a markdown file. **Dan already has a
card, first in the list**, with a clip, five pictures and a "Source code" link to GitHub. Two things on it are no
longer true: the "35 min, first lecture, from a paper" figure and the "Lecture mode" bullet (archived
2026-12-05). The card's schema has a `demo` link ("Live demo") and nothing for a page of the project's own.
There is no page per project.

**The README and GitHub** [local]. The README's title is "Dan" and its first line "A visual AI tutor that
explains by drawing and speaking"; it says "tutor" 57 times and "Dan" 7. The repository's description on GitHub
also leads with "A visual AI tutor" and still says "Lectures from PDFs". No release has ever been published
there.

## 2. What was read

**Opening a downloaded app on today's macOS** [full: Howard Oakley, The Eclectic Light Company, 2026-08-11,
tested on macOS 26.6]. An app that came through a browser carries a quarantine mark. Signed only ad hoc and so
marked, it "was directed to the Trash when I tried to launch it"; the way round is a `sudo` command and an
"Anywhere" setting. The same ad hoc app without the mark (fetched by `curl`, say) "launched normally, without any
warning dialog". Unsigned code does not run at all on Apple Silicon. The Control-click way round was removed in
macOS 15 [search: MacRumors, AppleInsider, 2024-08].
**So a download button without a Developer ID gives a friend an app that macOS offers to throw away.**

**What Apple asks** [full: developer.apple.com/developer-id]. A Developer ID certificate, which only a member of
the Apple Developer Program can make, then the app sent to Apple to be notarised. The membership is 99 US
dollars a year [search]. Since macOS 10.15 a Developer ID app must also be notarised to open without the block
(from Apple's notarisation page, known and not opened again here). `notarytool` does it from a shell.
Notarising wants the hardened runtime; a program that makes machine code as it runs (Node) needs the
`allow-jit` entitlement, and under the hardened runtime the microphone needs `device.audio-input` [search: Apple
developer forums, Apple's hardened runtime page].

**Updates: Sparkle** [full: sparkle-project.org/documentation, /programmatic-setup, /publishing; local: its
GitHub page]. The updater most Mac apps outside the App Store use (10,000 stars; 2.10.1 of 2026-10-25; needs
macOS 12). Its own words: it "only needs static files on a web server".
- The app holds `Sparkle.framework` in `Contents/Frameworks` and two lines in `Info.plist`: where the feed is
  (`SUFeedURL`) and a public key (`SUPublicEDKey`). The documentation covers an app not built with Xcode; in
  Objective-C++ it is one object (`SPUStandardUpdaterController`) and a menu item whose action is
  `checkForUpdates:`. Our `app/shell.mm` is Objective-C++ and builds its menu by hand already.
- "By default, Sparkle checks for updates in the background once every 24 hours", after asking once. The learner
  sees a window: a new version, what changed, "Install and Relaunch". It can also install silently.
- Publishing: put the new app in a `.zip` or `.dmg`, run `generate_appcast` on the folder: it signs each archive
  with the private key (kept in the Keychain), writes the feed (`appcast.xml`) and makes the small "delta" files
  that carry only what changed. The feed must be served over HTTPS.
- Signing: Apple's Developer ID is "recommended (if possible)", not required; each update is checked against the
  key in the app whatever Apple's signature is. With an ad hoc signature and library validation on, "the system
  may not let your application load Sparkle".
- Its licence was not read in full (GitHub reports no single licence id; the project describes itself as MIT
  with a few bundled parts under their own).

**Where the files can live** [search: GitHub's own documentation pages]. GitHub Pages: a site of at most 1 GB,
100 GB of traffic a month (a soft limit), and git refuses a file over 100 MiB. GitHub Releases: each file under
2 GiB, "no limit on the total size of a release, nor bandwidth usage", free. Node's official build for Apple
Silicon is 27.6 MB packed [local: nodejs.org's listing].

**Homebrew** [full: docs.brew.sh/Acceptable-Casks; search for the date]. A cask "must pass Homebrew's Gatekeeper
checks"; casks that are not signed and notarised were to be removed from the official list by September 2026.
So Homebrew is no way round Apple's signature either, and it is a developer's tool besides.

**Claude Code** [full: code.claude.com/docs/en/setup]. One line installs it (`curl -fsSL
https://claude.ai/install.sh | bash`), it needs no Node, and it "automatically update[s] in the background". A
friend signs in to it with their own Claude plan, which is what Anthropic's terms allow and what the tutor
already relies on (`research_notes/interaction/microphone-and-keys.md`, 2026-12-06). It cannot be put inside
our app.

## 3. The view

1. **Updates need no Claude and no service.** An update check is the app reading one small file on the website
   once a day. It costs nothing and nobody's tokens.
2. **The update button belongs in the app, not on the website.** A web page cannot see what is installed on the
   Mac that opens it (a browser does not tell, on purpose), so the page cannot know whether to say "Download" or
   "Update". Every Mac app solves this the same way: the website has one button, Download, which is always the
   newest; the app itself says "a new version is here" and installs it on one click. Nobody has to be told there
   is an update, and nobody has to come back to the website.
   (A page could ask the running tutor on 127.0.0.1 for its version. Not recommended: browsers now ask the
   person's leave for that or refuse it, it works only while the app is open, and it opens the tutor's local
   server to an outside page.)
3. **A real download button costs 99 dollars a year**, Apple's fee. Without it there is no double-click install
   on a friend's Mac, only a line pasted into Terminal. With it comes a second gain: macOS stops asking for the
   microphone again after every update (an ad hoc signature changes with each build). The engineer's
   recommendation is to pay it; it is the user's money and so their call.
4. **Most of the work is not the button.** It is making the app stand by itself: its data out of the
   repository, everything it runs inside the bundle, built for macOS 13 and later instead of for this Mac only.
5. **The file behind the button: GitHub Releases, unseen.** The button is on the user's site and the file simply
   downloads; nobody meets GitHub. Keeping 70 to 90 MB per version inside the website's own repository would
   fill it within a dozen versions. (If no file may live on GitHub at all, the same works from any file host
   under the user's domain; that would be a second thing to set up and keep.)
6. **The name.** The technology is Dan: a `.dan` file and the engine that plays it. What a friend downloads is an
   app that teaches with it. The engineer's pick: the app is called **Dan** wherever a friend sees it (the page,
   the Dock, the download), and "the tutor" is what it does, said in a sentence. `tutor` stays the developer's
   command in the repository.

## 4. The plan (nothing is built until the user says yes)

**To decide first, the user's three calls**: the 99 dollars a year; the app's name; whether the download may sit
on GitHub Releases behind the button.

**A. The app stands by itself.**
- The learner's data moves to `~/Library/Application Support/Dan/` (chats, courses, the note, settings, the
  usage log, the voice key, the caches). A copy run from the repository keeps working as now. The user's own
  chats are moved only on their word, by a step they can see.
- The bundle carries what the app runs: the engine linked against a raylib built for macOS 13 and later, Node's
  official binary, the server and the page, the prompt's files, the themes, the typesetter with only the part
  of MathJax it uses, and a small Python for python blocks (a lesson that silently loses its simulation is a
  fault a friend cannot diagnose). ffmpeg and poppler stay optional, as Settings already says.
- The app finds `claude` by itself (the places its installer uses, then the person's login shell) instead of
  being told a `PATH` at install time.
- The first window shows the two things only the person can do, each with its one step: install and sign in to
  Claude Code; paste a voice key (optional).
- A real version number, shown in Settings, in the usage log in place of the git id.
- Apple Silicon only at first; an Intel build is a second download, later, if a friend needs it.

**B. Signed by Apple's rules** (needs the membership). Developer ID, the hardened runtime with the two
entitlements, notarised, stapled, as a `.dmg` to drag into Applications.

**C. Updates.** Sparkle in the app: "Check for Updates…" in the menu, a check once a day, the window with what
changed, "Install and Relaunch" (never by itself in the middle of a lesson: the learner presses it). The feed
is one file on the website. The signing key lives in this Mac's Keychain; **a copy of it must be kept somewhere
safe**, because an app in a friend's hands accepts only updates signed with it.

**D. One command to publish.** `tutor release 1.1 "what changed"`: runs the regressions, builds, signs, has
Apple notarise it, makes the download, writes the feed, uploads the file, and pushes the feed to the website,
which rebuilds itself. Pushing an update is that one line.

**E. The website.**
- The Dan card on the home page: a "Download for Mac" button that leads to the new page, and the two stale
  lecture-mode claims taken out.
- A page of its own (`/dan`): the clip, what it is in three sentences, the Download button with the version and
  its date (read from the feed when the site builds), what a friend needs (an Apple Silicon Mac, macOS 13 or
  later, a Claude plan, optionally a voice key), the three steps of a first run, how updates arrive, what
  changed in each version, and the source.
- **F. The README and GitHub's description** led by Dan, the language and its engine, with the tutor as the app
  built on it; "Lectures from PDFs" taken out. The part of the README between "## The language" and "## The
  dictionary" is the tutor's prompt and is not touched.

**The order.** A first, because everything else rests on it and it needs no money. E's page and F can be written
beside it. Then B once the membership is there, C, D. Each step ends as the project's steps do: tests that fail
before it, the regressions, a commit.

**If the answer to the 99 dollars is no.** A, C, D, E and F still hold. The page then shows one line to paste
into Terminal in place of the button (the way Claude Code itself is installed; a file fetched that way carries
no quarantine mark and an ad hoc app runs). Updates still arrive in the app. What is lost: the double-click, and
the microphone asks again after each update.

## 5. Not known, not tried

- Notarising a bundle that holds Node and a Python: common practice (every Electron app holds a Node), not tried
  here.
- Sparkle inside this app's unusual window (raylib's own window with a web view added, a menu built by hand):
  documented for apps built without Xcode, not tried.
- The size of the download: an estimate of 70 to 90 MB from the parts' sizes, not measured.
- Whether the app can take a friend through Claude Code's sign-in itself, or must send them to Terminal for it.
- A first run on a Mac that has never had a developer's tools: only a friend's Mac can show it.
- Windows and Linux: the app is a Mac app (its window is Cocoa and WebKit). Not planned.

## Sources

- Howard Oakley, "How can you run code that hasn't been notarised?", eclecticlight.co, 2026-08-11 [full]
- Apple, "Signing your apps for Gatekeeper", developer.apple.com/developer-id [full]
- Sparkle: sparkle-project.org/documentation, /documentation/programmatic-setup, /documentation/publishing
  [full]; github.com/sparkle-project/Sparkle (release 2.10.1, requirements) [local, through `gh`]
- Homebrew, "Acceptable Casks", docs.brew.sh/Acceptable-Casks [full]; the September 2026 date [search]
- Claude Code, "Set up", code.claude.com/docs/en/setup [full]
- GitHub Docs: "GitHub Pages limits", "About releases", "About large files on GitHub" [search]
- MacRumors and AppleInsider on macOS 15 removing the Control-click override, 2024-08 [search]
- Apple developer forums and "Hardened Runtime" on entitlements for an embedded Node [search]
- The Apple Developer Program's price [search]
