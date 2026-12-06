# An outside service for the microphone, and whose key pays (2026-12-06, late)

The user, on the microphone plan in `notes.md` (the Mac's own dictation first): "why are you trying to use the
Mac's dictation? Why can't we just use an external one?"; and, thinking further: if this goes to friends and
other people, should everyone bring their own API key, or would that put off people who do not know what one is;
keep it to Anthropic; or make it a paid service where they pay a subscription and the user's key is behind it.
"I'm pretty sure now is not the right time to be even thinking about this." **Again no code: research, audit,
plan.** Nothing below is built.

Which sources were opened is said at each. Prices are as read on 2026-12-06.

## 1. The microphone: an outside service is the better first choice after all

**What changed the recommendation.** The voice the tutor speaks with is Inworld's, on a key each friend already
pastes into Settings. Inworld also sells speech-to-text **on the same key** (its documentation, opened):

- `POST https://api.inworld.ai/stt/v1/transcribe`, `Authorization: Basic <the same key>`, model
  `inworld/inworld-stt-1`, 30 languages. One request with the whole recording (up to 16 MiB: some 8 minutes of
  16 kHz WAV), or a WebSocket for live audio.
- It takes WAV, and also WebM, which is what a browser's recorder produces.
- It takes **`prompts`**: a list of key terms (names, jargon, acronyms) that bias it toward hearing them; the
  more terms, the weaker each. The lesson's own words (part names, tools, labels) are such a list.
- $0.15 an hour of audio (its pricing page, opened). A twenty-second question is under a tenth of a cent.

So "an external one" costs a friend nothing new: no second sign-up, no second key, and it hears the same on
every Mac.

| | the Mac's own dictation | Inworld speech-to-text |
|---|---|---|
| a friend sets up | Dictation switched on in System Settings, in the right language | nothing beyond the voice key |
| our app asks permission | no (believed; not tried) | yes: the microphone |
| the same on every Mac | no: the Mac's version, language and settings | yes |
| can be given the lesson's terms | no | yes (`prompts`) |
| words appear | as spoken | a moment after the button is let go (how long: not measured) |
| known trouble | a WebKit bug report on dictation's panel in a web view's empty field | none found |
| works with no voice key | yes | no |

**The one real cost is the permission, and it is an annoyance, not a wall.** The app is signed ad hoc (`codesign
--sign -`, app/install.sh). An Apple engineer's answer on exactly this (Developer Forums thread 795739, opened in
full): macOS tracks an app by its designated requirement; ad hoc signed code has no stable one, so macOS cannot
tell that the next build is the same app, and asks again. So a friend is asked "Tutor would like to use the
microphone" once, and once more after each update that rebuilds the app. The cure is a stable signing identity
(section 4): it is the same thing that would let a friend download the app instead of building it.

**How it would be built** (a plan, not done):
1. The button is in the question box. Held, or clicked to start and again to stop; the lesson pauses at the end
   of its phrase while it listens (decided 2026-12-05).
2. The recording is made by the app's own shell (`app/shell.mm`, AVFoundation), not by the page: whether a web
   view lets a page at `http://127.0.0.1` record is not settled by anything read (reports of the request
   hanging; the delegate method for it exists from macOS 12), and the shell needs no answer to that. The plist
   gets the sentence macOS shows when it asks. In a plain browser the page records itself (the browser holds the
   permission).
3. The server sends the recording to Inworld with the open lesson's terms as `prompts`, and the words go into
   the question box to be read and corrected before sending. Nothing is sent to the tutor unread.
4. With no voice key, the button says so and the Mac's own dictation key still works in the box, as it should
   today.

**Why hearing maths badly matters less than it seems**: the learner reads the words before sending, and Claude
reads them with the whole lesson in front of it.

**Before any of it is built, a test with no code**: Inworld's portal has a speech-to-text playground that takes
the microphone. The user says the same five maths sentences there, into the Mac's dictation, and into Claude's
own app, and compares.

Others looked at, not chosen: Apple's new on-device recogniser (macOS 26 only; reports say about as accurate as
Whisper and faster; search summaries; a friend on macOS 14 does not have it, and it needs the same permission);
Whisper on the Mac (a model of over a gigabyte to download); a third supplier (a second key).

Not tried by anyone: Inworld's speech-to-text itself, on maths or at all; the permission prompt; a recording
from the shell.

## 2. What a lesson costs, by a key

From the usage log's token counts at Opus's list price as the `claude-api` reference gives it ($4 a million in,
$20 out, $0.20 cache read; a cache write comes to $8 a million in Claude Code's own arithmetic), for the one
real lesson logged since the log began, three answers and one "Explain again":

- the first answer of a chat, when it has to write the tutor's prompt to the cache: about $0.44; when another
  chat wrote it a little earlier and it is read back, about $0.30 less;
- each later answer: $0.16 to $0.19;
- an "Explain again": $0.10.

So **about a dollar for a lesson of five parts**, more when parts made ahead are thrown away. One lesson, one
day: the size is right, the cents are not.

The voice: Inworld's TTS-2 is $25 a million characters (pricing page, opened; the plan with no monthly fee
includes "up to 70 min"). A part speaks a median 1,364 characters (60 real parts, counted), so about 3 cents a
part and **15 to 20 cents a lesson**.

**Found on the way: `tutor usage` overstates dollars.** Claude Code's `total_cost_usd` adds up over a
conversation, and the log stores it per call: the three answers above read $0.44, $0.63 and $0.79, and the
"Explain again" after them $0.89, where their own costs are $0.44, $0.19, $0.16 and $0.10. The token columns
are per call and right. Not fixed here (no code this turn); it is in the handoff's open list. Dollar figures
quoted from the log in earlier entries may be too high for anything but a chat's first call.

## 3. Who pays Claude: the three ways

**What Anthropic's own rules say** (Claude Code's "Legal and compliance" page, opened in full):
- A person "signing in to the unmodified Claude Code binary with their own Claude subscription" is expressly not
  prevented. That is what a friend does today: the tutor starts the `claude` they installed and signed in to.
- A product that runs Claude Code "may not pay for, resell, or intermediate Claude usage on their end users'
  behalf. Each end user must authenticate with their own Anthropic API key, Claude subscription plan
  credentials" or a cloud provider's.
- Developers building products "should use API key authentication", and may not "route requests through Free,
  Pro, Max, or Ultra plan credentials on behalf of their users".
- Plan limits "assume ordinary, individual usage".

And how `claude -p` is counted today: a plan to move it to a separate credit was announced in May 2026 and
paused on June 15; plan sign-in still draws on the subscription's limits (one secondary source, opened, citing
Anthropic's support article; and the tutor's own meter says the same: its calls count against the weekly
limit). Max, Ultra and Team plans also carry monthly API credits.

| | a. as now: each signs in to Claude Code | b. each brings an Anthropic API key | c. a paid service on the user's key |
|---|---|---|---|
| a friend needs | a Claude plan they probably have, Claude Code signed in | a Console account, a card, a key, and still Claude Code | an account with the user, and to pay |
| a lesson costs them | nothing beyond their plan (it uses their weekly limit) | about a dollar | whatever is charged |
| costs the user | nothing | nothing | about a dollar a lesson, plus the voice, plus a server |
| allowed | yes, as far as the page reads | yes | **not on the present design**: the user may not pay for or resell usage through Claude Code. It needs the tutor's Claude side rebuilt on the API, under Anthropic's commercial terms |
| needs building | nothing | nothing: `ANTHROPIC_API_KEY` in the environment already makes Claude Code bill a key (the server warns) | accounts, payments, limits, a server that holds the key (a key inside an app can be read out), a signed app to download, support |

On (b): the only evidence found on asking people for a key is practitioners' accounts, not studies (search
summaries): the step loses the people who do not know what a key is, and suits those who do. For this tutor
the key is not the hurdle anyway. A friend today installs the compiler, Homebrew, raylib, Node and Claude Code
and builds from source: whoever gets through that can paste a key, and whoever cannot is not helped by one.

On (c), the arithmetic: one lesson a day is some $35 to $40 a month in Claude and voice at list prices, before
any server. The user's own rule is that nobody gets a model below Opus. So the price would sit well above an
ordinary subscription, or lessons would be rationed.

## 4. The engineer's view

- **Microphone: Inworld's speech-to-text on the key they already have**, after the user's five sentences in its
  playground. The Mac's dictation stays as what works with no key. This replaces "the Mac's dictation first" in
  `notes.md`, section 6: the user's question was right, and the same-key fact was not known then.
- **Who pays: keep (a).** It is free for the friends who are trying it, it is allowed, and it needs nothing.
  No key field for Anthropic now.
- **A paid service: not now**, as the user says. Not because of the money alone: it cannot be the present
  design, and nobody yet knows whether a friend comes back for a second lesson unasked. What would make it
  time: friends asking for it without being asked; the lessons' quality settled; then the order is (1) a
  developer identity and a notarised app to download, which also ends the repeated microphone prompt and the
  build from source, (2) the Claude side on the API, (3) accounts and payment last. Before (2), ask Anthropic
  which terms apply: this note is a reading of a public page, not legal advice.

## Sources

Opened in full:
- Inworld, STT overview: https://docs.inworld.ai/stt/overview.md
- Inworld, transcribe API reference: https://docs.inworld.ai/api-reference/sttAPI/speechtotext/transcribe.md
- Inworld, audio formats: https://docs.inworld.ai/stt/audio-formats.md
- Inworld, pricing: https://inworld.ai/pricing
- Claude Code, legal and compliance: https://code.claude.com/docs/en/legal-and-compliance.md
- Apple Developer Forums, ad hoc signing and permissions: https://developer.apple.com/forums/thread/795739
- Apple, the web view's media capture permission: https://developer.apple.com/documentation/webkit/wkuidelegate/webview(_:requestmediacapturepermissionfor:initiatedbyframe:type:decisionhandler:).md
- AI Catchup, on the paused credit for `claude -p` (secondary): https://aicatchup.com/news/claude-agent-sdk-monthly-credit-paid-plans

Search summaries only:
- `getUserMedia` hanging in a web view on macOS: https://developer.apple.com/forums/thread/734363
- Asking users for their own key: https://dev.to/dimagious/the-first-30-seconds-why-my-ai-extension-lost-users-before-the-ai-even-ran-2inb ,
  https://fazm.ai/blog/byok-vs-built-in-ai-agent
- Apple's on-device recogniser against Whisper: https://www.macstories.net/stories/hands-on-how-apples-new-speech-apis-outpace-whisper-for-lightning-fast-transcription/ ,
  https://developer.apple.com/videos/play/wwdc2025/277/
- The earlier ban on subscription sign-in in other tools: https://gigazine.net/gsc_news/en/20260220-anthropic-third-party-block/
