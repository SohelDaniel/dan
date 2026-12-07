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
