# Counting use, with no account and no server

2026-12-09. Built on the branch it was written on, not released: `chat/count.mjs`, the release tool's `USED`
files, `use()` in `tools/release/downloads.mjs`, the page's "Days of use" and "To quote". What others do and what
the law looks at: `sources.md` beside this file (an agent's reading notes).

## What was already known

GitHub keeps one number for each file of each release: how often it was asked for. From it come downloads, and
since release 1.2.1 first installs and updates apart (the installer asks for one of two small files). Nothing said
whether anybody opens Dan after installing it.

## What others do (sources.md)

- Tools that count without consent prompts (Homebrew, the .NET and Next.js command lines) send no identifier,
  say so before anything is sent, give a switch, and publish what they collect. They count operations, not
  people.
- Hosted counters with a free tier exist (Aptabase, TelemetryDeck, a Cloudflare Worker); each is an account
  with somebody or a server to run, and a second party who sees every request.
- A request from a learner's computer is a request whatever it carries: in the EU the rule on reading from or
  storing on a device covers it, and an address can be personal data. A counter with no identifier is the mild
  end of this, and that reading is ours, not a lawyer's.
- For a CV: stars are weak and can be bought, downloads are nearer to use, active use and outside contributors
  are stronger. A few numbers with their definitions and their dates beat one large number.

## What was built

On a day the tutor answers, an installed Dan asks GitHub once for one small file of its own release
(`used-macos.txt`, `used-windows.txt`). GitHub's count of that file is the days Dan was used, all installs of
that release together. With a reading a day, what the count grew by is how many installs were in use that day.

- The request carries nothing: no identifier, no body, no header of ours, no query. It goes to the place the
  install line already fetched Dan from, so no new party sees anything.
- Nothing is asked for before the page has said once that it counts, with the way to the switch; Settings has
  the switch and the sentence. A learner who says no is never counted.
- Not counted: a Dan run from its repository, a build that is no release, a test, a second answer on the same
  day. A request that fails is asked again with the day's next answer and never holds one up.

`tutor release status` says the days of use in all, in the last 7 and 30 days, and the newest days.
`tutor release page` shows them, and a block "To quote": downloads by others at the careful end of the range,
install-days in the last 30 days, the source and the day it was read.

## What the numbers are, and are not

- Requests, as every count here. One address asking twice within about two minutes is one; two learners behind
  one router, minutes apart, are two.
- Whoever opens the file from the release's page is in its count. A first install or an update can be told
  from such a lone fetch (the app is fetched with it); a day of use cannot.
- "Install-days", not people and not weekly users: an install used on five days of a week is five.
- Nothing says how many lessons, how long, or what about.
- The developer's own Dan is among them.

## Before it can be released

It changes what the app sends. The page for Dan says today that the app itself counts nothing: that sentence
has to change in the same hour as the release, to something like: "On a day you learn with Dan, the app fetches
one small file from GitHub, with nothing that says who you are, and GitHub tells me only how many times it was
fetched. Settings has the switch." The decision is the developer's.

## Looked at and left

A second file for each lesson (lessons taught is a strong number, and it is one request a lesson: left until
days of use have shown anything); an anonymous random id (it would give weekly users, and it is an identifier);
a hosted counter; a public badge (Shields has one for a release's downloads, none for all releases together).
