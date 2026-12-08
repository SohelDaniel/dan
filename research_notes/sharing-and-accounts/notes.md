# Who uses Dan, and lessons shared between learners: research and a view

2026-12-07. Asked while Dan for Windows was being released: a way to keep track of who downloads Dan, and an
idea: each lesson in the library can be made public or private, and public ones appear in other learners'
libraries "like the For You in YouTube", with accounts by email; or keep everything open and local. "Just
brainstorming: do some research and tell me what you think." Nothing was built.

Outside claims are search summaries unless marked *opened*. Prices and limits are as read on 2026-12-07.

## 1. What is known about downloads today

GitHub counts every fetch of a release's files, and `tutor release status` prints it. From release 1.1.0 the two
systems have files of their own (the Mac's archive and `install.sh`, Windows' zip and `install.ps1`), so the count
is also per system. It counts fetches, not people: an update is a fetch, so is a test, so is a crawler. It says
nothing about who, and nothing about whether Dan was opened afterwards.

Nothing in Dan reports anything, and the website says so ("Nothing is sent to me, and there is no tracking of
any kind"). That sentence is a promise friends have read.

## 2. Ways to know more, lightest first

| way | what it tells | what it costs |
|---|---|---|
| GitHub's counts (have it) | fetches per version and system | nothing |
| asking (the poll's form has an optional email) | who, if they say so | nothing; only the willing answer |
| an anonymous count sent by the app (version and system, once per install or update) | installs that were opened | a small endpoint, a line on the page, a setting to switch it off, and the promise above rewritten |
| accounts | who, and what they do | everything in section 4 |

What others do. Homebrew (*opened*): counts are aggregate, carry no user id, and can be switched off with one
command; they are on unless switched off. VS Code has a telemetry setting, and a build with it off (VSCodium)
exists because some people will not run the other. Sparkle, the Mac updater most apps use, can send a system
profile and has it off unless the developer asks. Two cautionary cases: Audacity (2021) and Go (2023) each
proposed telemetry that was on unless switched off, met a public backlash, and Go changed its design to opt-in.
The lesson in those: counting is accepted when it is anonymous, said out loud, and the person chose it.

**View.** With tens of users, the people are known by name: ask them. GitHub's counts answer "how many". An
anonymous count becomes worth its line on the page when strangers install Dan, and it should then be opt-in at
the first start ("Tell Daniel this install exists?"), which keeps the promise true. Accounts are not a way to
count downloads: they are a feature's price, and only a feature should pay it.

## 3. Shared lessons: what makes it unusually cheap here

A lesson is its script, a few thousand characters of text. Any Dan plays any script, draws its cover itself,
and speaks it with the viewer's own voice key (or silently). So a shared library is a small table of text files,
not video hosting: the free tier of any backend holds tens of thousands of lessons.

Backends (*opened*): Supabase's free tier is a 500 MB database, 1 GB of files and 50,000 monthly users, and a
free project is paused after a week without activity; paid is 25 dollars a month. Cloudflare Workers are free up
to 100,000 requests a day, with a 5 GB database (D1) and 10 GB of files (R2) and no charge for downloads.
Firebase's free plan no longer has file storage. Sending sign-in emails: Resend is free up to 3,000 a month,
Postmark 100, Amazon SES 10 cents a thousand.

## 4. What it costs anyway

- **A lesson is personal.** It holds the learner's question, the tutor's sentences spoken to them, and often
  what came from their files (a lecturer's slides, an exam). Sharing has to be a deliberate act for one lesson,
  with exactly what will be public shown first. Never a default, never a whole library.
- **A shared script is somebody else's input.** Before Dan plays one it must drop python blocks (the sandbox is
  a deny-list, and Windows has none) and anything that is not a scene line. That is a parser's job and has to be
  tested as an attack would write it.
- **Hosting other people's content is a duty.** In the EU a small host is exempt from the large platforms'
  duties but still needs a way to report a lesson and act on the report. Personal data needs a privacy notice, a
  lawful basis, and deletion within a month of a request (the UK regulator's guidance). An email address is
  personal data. Children: consent rules start between 13 and 16 by country, and Dan's users are students.
- **Somebody has to look.** AnkiWeb publishes shared decks with no review and removes on request; Scratch has a
  report button and moderators; Excalidraw's libraries are reviewed before they appear. One person can review a
  trickle, not a feed.
- **Most people do not share.** The usual split is about 90 who only look, 9 who sometimes add, 1 who makes most
  of it (Nielsen Norman Group). With ten learners that is one sharer. A "For You" row with nothing in it is
  worse than no row.
- **An account in the way costs installs.** A forced account loses about a fifth of people at a shop's checkout
  (Baymard; a shop is not a learning tool, so read it as a direction). Dan's first start already has two steps.

Nothing solid was found on whether a feed of other people's lessons helps anyone learn. YouTube's feed is built
for watch time, which is not Dan's aim.

## 5. Open or hosted is not a choice between two

Three precedents for the same shape, a program that is whole without an account and a hosted layer for what
needs a server: Anki (the app is open source; AnkiWeb, with accounts, syncs and shares decks), Obsidian (free,
no account, no telemetry; Sync at 4 dollars a month and Publish at 8 are optional and are the business),
Scratch (the editor is open; the community site is where sharing and remixing live).

Dan's code is public under a noncommercial licence. That stays true whatever is hosted, and a hosted layer is
also the natural place for anything paid later.

## 6. The view, as steps

1. **Now: nothing with accounts.** Count with GitHub, ask the people you know.
2. **A lesson as a file.** "Share lesson" writes one file (the script, cleaned as in section 4, with its
   title); "Open lesson" plays it. No server, no account, no promise changed. It tests the one thing nobody
   knows: whether anybody shares a lesson at all. Small.
3. **A shelf you curate.** A folder of lessons you chose (your own, and ones friends sent) published as plain
   files; Dan's Lessons page shows them as a shelf, fetched when the learner opens it. No accounts and no
   moderation queue, because you are the editor. A new install is then never empty.
4. **Accounts and upload from the app**, when people send more than you can review, or when sync between a Mac
   and a PC is asked for. Email with a sign-in link, a report button, a privacy page, deletion. This is a
   server you run for as long as Dan has users.

Each step is useful if the next never happens.

## 7. Counting downloads, a second look (2026-12-08)

Asked again, by itself: "do I have a way of tracking how many people downloaded it, either on Windows or Mac?"
Research, an audit of the count there is, and a plan. Nothing was built. Figures are GitHub's as read that
night; what GitHub's counter does was measured here where it says so, and is otherwise a search summary.

### What there is

One instrument: GitHub's `download_count`, a number on each file of each release, which `tutor release status`
prints. Nothing else counts anything. The website is served by GitHub Pages, which gives its owner no log, and
its pages carry no analytics (looked for in the site's source). The app reports nothing. GitHub also shows the
repository page's visits for the last 14 days (views, unique visitors, where they came from, clones).

Each release file answers a different question:

| file | a fetch of it means |
|---|---|
| the archive (`Dan-V-macos-arm64.tar.gz`, `Dan-V-windows-x64.zip`) | Dan was downloaded: a first install or an update |
| the installer (`install.sh`, `install.ps1`) | the line was run, whatever came of it: install, update, "already the newest", a check |
| the list (`latest.txt`, `latest-windows.txt`) | the same, and also each press of "Check for updates" in the app |

Read that night, over all releases: the Mac's archive 23 times over six releases, Windows' 6 times over two.

### What the audit found

1. **It counts fetches, not people, and has no memory.** One number per file, ever growing: no unique
   downloaders, no dates. A trend exists only if somebody writes the number down over time (search summary;
   several third-party tools exist only to do that).
2. **The developer's own checks are a large part of it.** Each release is tried with the real line from the
   real website, two to six fetches each. Of the Mac's 23 archive fetches about 10 were those checks and 3 the
   author's own Dan being updated: about 10 fetches by anybody else, spread over six versions. Of Windows' 6,
   4 were checks. A person who updates is counted once a version, so those 10 are somewhere between five people
   and ten; the count cannot say.
3. **The counter runs some minutes behind** (measured). Fetches made for this audit showed nothing after three
   minutes and were there after ten. A number read right after a release is too low.
4. **It counts a request, once, and not a file that arrived** (measured, one probe each, on old releases'
   small files). Three whole fetches of one file within seconds, from one address: the number rose by one. A
   request for the headers only (HEAD): by one. A request that stopped at GitHub's redirect and never asked
   for the file: by one. So the count is taken where GitHub hands out the redirect; the same address asking
   again soon after is not counted again (how long "soon" is: under two minutes, below); and a link checker or a
   crawler that only touches the address is a "download". This explains the two places the numbers did not
   add up: for one release four fetches known to have happened read as three (three of them were checks
   minutes apart), and the installer's count is lower than the runs of the line known to have been made.
   **How long "soon" is** (a second probe the same night, 03:31 to 04:57, again on old releases' small
   files): two fetches of one file 2 minutes apart raised its number by two (6 to 8), two fetches 20 minutes
   apart by two (6 to 8), two fetches 70 minutes apart by two (3 to 5). So the window in which a repeated
   request is not counted is longer than a few seconds and shorter than two minutes. For the explanation
   just given to hold, two of those three checks must have been less than two minutes apart, which nobody
   timed; the other reading is that one of the four fetches had not yet shown when the number was read. It
   also means the checks weigh less in the count than their number: of the ten made on the Mac between six
   and ten were counted, so the fetches by anybody else are between 10 and 14 there, and 2 to 4 on Windows.
   One thing is still unexplained: on one release's first day the archive had been asked for three times by
   others and the installer once, so something asked for the archive without running the line (the
   release's page, or a program that collects new releases).
5. **What `status` remembers of earlier looks is in a cache folder** (`.tutor_cache/release-downloads.tsv`), on
   one Mac, written only when somebody runs it. Clearing the cache loses the only history there is.
6. **The repository's own traffic is not a count of users.** 14 views by 9 visitors in 14 days, and 359 clones
   by 86 "unique cloners", which for a repository this small are programs: public repositories are cloned
   wholesale by crawlers (GitHub's community forum: six or seven unique cloners on nearly every public
   repository is common). GitHub keeps this for 14 days only.

So the answer to "how many people" is: the count there is gives an upper bound on downloads by others, per
system and version, some minutes late, and nothing about people, first installs against updates, or whether Dan was
opened.

### What would answer more, lightest first

| step | answers | costs | touches |
|---|---|---|---|
| 1. Make the count there is honest: a snapshot a day into a file that is kept (with the 14-day traffic), totals per system, the developer's checks left out or subtracted | how many fetches by others, and when | a small change to the release tool and a daily job on one Mac | nothing a friend sees |
| 2. First installs told from updates, counted by GitHub: two small marker files on each release for each system, and the installer fetches the one that applies | how many new installs, how many updates, per system | two files a release, a few lines in each installer, a sentence on the page | the installer asks GitHub for one more small file; nobody new sees anything, and no server is run |
| 3. Installs that are alive: the app says once a version that it was opened, to a counter that keeps only numbers | how many Dans are in use | an endpoint that must stay up, a switch, the page's promise rewritten | "Nothing is sent to me": only as a choice made at the first start |
| 4. Who | names | asking (the poll has an optional email); accounts only as the price of a feature (section 4) | everything |

Step 2 is the find of this look. An installer that counts usually reports to a server of the developer's
(search summary: one project's installer posts system, architecture and version to its own address, with a
variable that switches it off). Dan's installer already fetches three files of the release from GitHub, and
GitHub already counts each file: a fourth, tiny one named for what happened (`first-install` or `update`, per
system) turns that counter into the answer, with no endpoint, no address of the author's in the path, and no
new party seeing anything. A run that is a test (it names its own folder for the app) fetches no marker, so
the developer's checks stay out of it. Its limits are the counter's own: minutes late, one address counted
once for a while, and a program that touches every file of a release bumps both markers (seen as both rising
together).

**View.** For now the question has an answer, `tutor release status`, and it is small enough to read by hand:
a handful of people on the Mac, a few on Windows. Build step 1 when the number is wanted as a history,
step 2 when it starts to matter how many are new; step 3 only when strangers install Dan, and then as a
choice. With users known by name, asking is still more exact than any counter.

Sources (search summaries, not opened): GitHub's REST reference for release assets
(docs.github.com/en/rest/releases/assets); "Beyond GitHub stars: tracking real adoption"
(dev.to/davidb31); the `counted` package's description (npmjs.com/package/counted); GitHub community thread
"7 unique cloners for my repo?" (github.community/t/7-unique-cloners-for-my-repo/123766); the Agent Vault
installer's beacon (a pull request, Infisical/agent-vault #95); curl's maintainer on what a project cannot
measure (daniel.haxx.se/blog/2025/06/05).
