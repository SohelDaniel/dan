# Learner interface audit, 2026-12-05

The first people outside the project used the tutor and said seven things. This is the audit of each: what the
app does today (read in the code and seen in frames), what was measured, what the research says, and what I
would do. **Nothing was built.** Every proposal waits for a yes.

What they said:

1. They could not find how to pause, resume, skip ahead or go back. They expect a video player: a timeline,
   chapters at the side.
2. The pointer distracted them: "the dot kept moving in weird frequencies and rates", they could not focus.
3. Between parts they lost the thread: a part had no clear title, and at the hand-over they forgot where they were.
4. It was hard to interact with.
5. One asked for a "teaching style" setting with presets.
6. One started on Sonnet with medium thinking, and the lessons were poor.
7. "Why can't I talk to it, not just type?" (added the same day, after the first write-up)

And the author's own ideas: an "Explain again" button, the equivalent of telling a teacher "I didn't get that";
and, added later the same day, a library tab where every lesson is there with its title, "think YouTube's For
You page, or something like that".

The two later additions are sections 2.5, 2.6, 3.4, 3.5, 4.9, 4.10, 5.7 and 5.8; their research notes are
`research_notes/learner-interface/talking-and-library.md`, all of it read as search summaries.

The raw research notes, with every source marked "opened" or "search snippet only", are in
`research_notes/learner-interface/` (four files). Claims below say which kind they rest on. Reddit could not be
read: it refuses the search tool, and that was not worked around. The forum evidence is Hacker News and one
academic study of Reddit posts.

## 1. The short version

| what they said | what is true in the app | what I would do |
|---|---|---|
| no pause, skip, back | The engine can pause, go back a sentence, finish a sentence and jump between parts. In the app none of it is visible, and the keys work only after clicking the stage. | A player bar under the stage, shaped like the one they know. |
| the dot distracts | Over five real lessons it is on the stage for 47% of the time and moving for 99.6% of that; it circles at 1.7 turns a second when it lands; it goes to a new thing 11 times a minute. | Keep the finger. It flies, marks the thing once, then rests still. Fewer hops. |
| parts have no title | A part's "title" is the tutor's planning note, cut off after one line. The short name the tutor writes for each part is never shown. The hand-over is a silent wait (median 46 s), then a new picture. | A short title per part, shown; the wait used to say where we are; the next part written ahead. |
| hard to interact | A word typed while it speaks throws the part away and starts it over after the same wait. Five icons have no labels. | Follows from the player bar and "Explain again". |
| teaching styles | Settings already holds an editable note on how to teach the learner. | No picker. The evidence is on the side of a closed system. |
| Sonnet was poor | A new install starts on Sonnet with the shortest thinking: nobody chose it. | Opus with long thinking as the built-in default; the two pickers leave Settings. |
| "Explain again" | It half exists: typing `?` on the stage asks about the paused moment. Nobody can find it. A quarter of the author's own messages are this request, typed out. | Build it as a button that carries the moment with it, answered fast. |
| "why can't I talk to it?" | The app has no microphone code. The question box is an ordinary text field, so macOS's own dictation should already write into it, but the app's Edit menu lacks the "Start Dictation" item every other Mac app has, and nothing in the window says it is possible. | A microphone button that starts the Mac's dictation and pauses the lesson while it listens. No open microphone, no talking over the tutor: its first word comes after 46 s, which is not a conversation. |
| a library of lessons | The sidebar is the library: a list of chats named by the first 60 characters the learner typed (half are cut off mid-sentence). The tutor's own title and a picture of the finished stage already exist for most chats and are shown nowhere. The author went back to 3 of 70 chats. | A "Lessons" page of pictures with real titles, built on the player bar and the part titles. Its first row is what to come back to, decided for the learner, not a feed. |

## 2. What the app does today

### 2.1 Playing, pausing, going back

Looked at in the running app (the interface and the stage captured through the app's own "look" files) and in a
fresh copy at its opening size, 1490 by 922.

| the learner wants to | how it is done today | can they find it? |
|---|---|---|
| pause, resume | Space, but only once the stage has been clicked: the page holds the keyboard (`makeFirstResponder:gWeb`, app/shell.mm). With the page in front, Space types a space into the question box. | No. It is written nowhere in the app: the stage's line of key hints is switched off there ("the app's interface names the keys", main.cpp; the interface names none). |
| go back a sentence | ← , same condition | No |
| finish this sentence | → , same condition | No |
| the part before, the part after | shift ← and shift → , same condition | No |
| play the last answer again | an icon, top right | An icon with no label; its meaning is in a tooltip. |
| play the whole chat again | an icon, top right | same |
| the next part | the Continue button | Yes: the one playback control with a word on it. It is hidden while the tutor speaks. |
| ask about this moment | type `?` and a question, on the stage | No |
| see how far along it is | five dots above the stage | The dots cannot be clicked. There is no timeline. |

Read in the code, not tried by hand (clicks in the real window are the user's to try): once the stage has been
clicked, typing a letter opens the stage's own typing bar, a second place to type besides the page's box.

### 2.2 Parts, titles and the hand-over

- The line beside the dots is the part's line from the lesson's map, which the tutor writes as its own plan. In
  the lesson that was on screen it read "step 1 of 5 · The easy version: 2 equations (…), clear the…", cut off.
  In full, that line also holds how the part ends, the guess the learner is about to be asked included.
- Every part starts with a `scene "…"` line carrying a short name ("The shadow", "The formula", "Flip a stretch"
  in one real lesson). The engine uses it to clear the stage (0.7 s) and never draws it.
- The one line that stays on the stage is the lesson's question, small and grey, top left: by design ("the title
  is the question"). So nothing on the stage says which part this is.
- At the end of a part the tutor places the piece and says what is missing; the learner clicks Continue; the stage
  shows a breathing dot. **From the click to the first spoken word: median 46 s** (50 answers in the 15 chats since
  lessons are played in parts; quartiles 40 and 56 s, range 23 to 101). Then the old picture is wiped and a new one
  is built, sometimes of another kind (a plane, then axes, then a space, in one lesson).
- The first sentence of a later part does say the question again in a clause, as the prompt asks.

### 2.3 The model

`chat/server.mjs` starts a new install on `sonnet` and `low`. Settings lists "Sonnet · fast" first, then Opus,
Haiku and Fable, and five thinking levels from "quick". The author uses Opus with "long": the prompt's habits
were all measured on that. A friend gets a different tutor unless they change two menus they have no reason to
understand.

### 2.4 Interacting

- A word typed while the tutor speaks is an interruption: the rest of the part is skipped, the tutor is told what
  was heard, and the answer comes after the same wait.
- "Pause and ask" (`chat/explain.mjs`) is close to "Explain again": the lesson pauses, a fork of the tutor's
  session is given what was heard and the stage as it stands, and answers with a short scene. It is reached only
  by typing `?` on the stage, and the answer plays in a second window.

### 2.5 Talking to it

- There is no microphone or speech-to-text code anywhere in the repo. `app/Info.plist` has no microphone or
  speech-recognition usage line, which macOS requires before an app may ask for either.
- The question box is an ordinary text area in the web view (`#in`, "Ask anything"). macOS Dictation writes into
  whatever text field has the insertion point, so its shortcut should already work there. Not tried: it needs a
  voice and eyes on the window.
- The Edit menu is built by hand (`addEditMenu`, app/shell.mm): Undo, Redo, Cut, Copy, Paste, Select All. The
  "Start Dictation…" item that macOS adds to an ordinary app's Edit menu is not there (3.5), so the one place a
  Mac user would look for it shows nothing.
- The app is signed ad hoc, anew at every build. A microphone permission is tied to the signature, so an app
  that recorded for itself would likely ask again after each update (forum reports, not tested).
- The stage already pauses the voice while the learner types on it. The page's box does not: the tutor keeps
  talking while a question is typed, and would keep talking into an open microphone.

### 2.6 A library

- `chat/library/` is something else: scenes saved with the header's save icon for the tutor to reuse. It holds
  one file and nobody browses it.
- The library a learner has is the sidebar: chats grouped by day, each named by the first 60 characters of the
  first thing they typed (`S.title`, chat/server.mjs). A course lists up to twelve of its chats the same way.
- A better title exists and is not used: every lesson's stage carries a `title` the tutor wrote (the lesson's
  question), and a lesson in parts has its one question and its parts in `map.md`.
- A picture exists too: after each answer the server renders the finished stage to `frame_end.png` so the tutor
  can see its own picture next turn. It is overwritten at every answer: one per chat, none per part.
- The "videos" exist as scenes, not files: any past answer plays again on the stage ("again" in the transcript,
  `/api/replay-turn`), with the voice from the disk cache. Save video writes an mp4 of a whole chat to
  `~/Movies/Tutor`; it has been used once.
- `docs/plan-app-courses.md`, phase 6, already lists "a picture of each answer to browse by" as open.

## 3. Measured

### 3.1 The pointer, over five real lessons

A measuring build of the engine (the patch and the script are in `research_notes/learner-interface/measure/`)
wrote the pointer's place every frame while five real chats were played again with the voice, 30 turns,
47 minutes.

| | |
|---|---|
| the lessons | 47 minutes, 43 of them speech, 308 spoken blocks |
| the dot is on the stage | 47% of the lesson (38% to 57% by lesson) |
| while on the stage it is moving | 99.6% of the time |
| it goes to a thing | 493 times: 11 a minute of speech (9 to 16 by lesson) |
| its first 0.9 s on a thing | 560 px a second (middle value; 222 to 759 for the middle 80%), 1.7 turns a second (0.6 to 2.4) |
| after that | 106 px a second (46 to 306), 0.4 turns a second |
| it stays on one thing | 2.6 s (0.7 to 5.7; longest 10.2) |
| jumps straight from one thing to the next | 287; a quarter of them after under 1 s on the first, 44% after under 1.5 s |
| pointings in one spoken block | none 23%, one 30%, two 24%, three or more 23%; most 7 |

On a 14-inch laptop at arm's length the stage is about 25 degrees wide, so 50 px is about one degree (my
estimate: it depends on the window and the chair). The first lap is then about 11 degrees a second and the slow
one about 2.

What that is, in words: the dot never rests. It lands and spins round the thing at 1.7 turns a second (2.4 for the smallest things) for
most of a second, then crawls round it for as long as the sentence lasts. The speed of the spin depends on the
size of the thing (the code clamps one quick lap between 0.42 and 1.3 s, and gives small things two), so every
target has its own rate: "weird frequencies and rates" is a literal description. In the busiest sentence it
went to seven things in thirteen seconds, twice back to one it had just left.

One more thing in the same frames: the subtitle lights each word as it is spoken and underlines the words that
point. With the dot, that is two things moving at once besides the picture.

### 3.2 What the learner types

All 51 messages in the 15 chats since 2026-11-27, sorted by a word pattern and then read (the counts are mine;
the messages are not in the repo):

| kind | messages | share |
|---|---|---|
| the opening question | 15 | 29% |
| "Continue" (the button) | 15 | 29% |
| did not get it: say it again, what does this mean, what was that | 11 to 13 | about a quarter |
| a new question or a remark | 6 to 8 | about an eighth |
| an answer to the tutor's guess | 2 | 4% |

Every one of the "did not get it" messages names the thing that was not understood. A button alone would say
less than the learner already types: it has to carry the moment with it.

### 3.3 The same questions on five settings

Two single-answer questions and one topic-sized one (a second topic, Bayes, is the prompt's own worked example
and was left out), first answer only, one run each. Time is for the whole answer to be written.

| setting | time | checks | spoken words | reads algebra aloud | sentences with a pointer |
|---|---|---|---|---|---|
| Sonnet, quick (a new install) | 22, 22, 23 s | all clean | 139, 172, 169 | 40%, 0%, 0% | 60%, 13%, 31% |
| Sonnet, medium | 27, 26, 26 s | all clean | 239, 207, 146 | 35%, 0%, 0% | 35%, 22%, 15% |
| Opus, quick (the two single answers only) | 14, 12 s | all clean | 168, 136 | 25%, 0% | 25%, 33% |
| Opus, long (the author's) | 78, 50, 70 s | all clean | 298, 206, 206 | 18%, 0%, 0% | 41%, 64%, 41% |

On the topic, all three planned a lesson in parts (Sonnet four, Opus five), opened with the question and ended
on a guess. Opus's plan had two parts the others lacked (why anyone cares; when it fails), and its pictures
showed more of the idea (the components of an arrow swapping, in colour). The end frames are alike in kind.

So: **on first answers I could not reproduce "Sonnet is bad".** It is thinner and reads more algebra aloud, and
it is three times as fast. What was not tested is where I would expect the gap: the fifth answer of a chat, the
repair after "I don't get it", harder mathematics. One run each: differences of a few points mean nothing.
The useful surprise is the third row: Opus with quick thinking wrote whole, clean answers in 12 to 14 s.

### 3.4 The chats, as a library would list them

Counted over the author's own chats (76 folders, 67 with at least one answer, 139 answers).

| | |
|---|---|
| titles in the list that are cut off at 60 characters | 35 of 67 (52%) |
| titles that begin like a typed message ("explain…", "what…", "so…") | 48 of 67 |
| titles that share their first 25 characters with another chat | 13 of 67 |
| chats whose stage carries a title the tutor wrote | 67 of 67, median 29 characters |
| chats with a map (one question, parts) | 14 |
| chat folders with a picture of the finished stage | 51 of 76 |
| answers in a chat | median 1; 15 chats have three or more; the most is 13 |
| chats the learner wrote in on a second day | 3 of 70, each one day later |
| time to render one answer's end picture | 0.2 to 0.6 s (2.5 s for one of 224 lines), 134 KB each |

Nine of those pictures were put side by side at 400 x 225 with the tutor's titles under them: each is plainly its
own lesson (a grid, a fitted line, code beside registers, an area diagram, two planes, a number line), and the
title drawn inside the stage is unreadable at that size, so a card needs its title as text. Replays are not
logged, so "went back to" counts only chats written in again: the author may have replayed more than this shows.
The pictures and titles are the author's chats and are not in the repo.

### 3.5 Is the Mac's dictation within reach of the app

A scratch copy of the app was made to write down its menus five seconds after starting, in a hidden window
(`research_notes/learner-interface/measure/menu-dump.patch`).

- The Edit menu holds exactly the seven items the code adds. There is no "Start Dictation…".
- AppKit itself answers the `startDictation:` action (the application object is its target), so a button can
  start dictation without the menu item. It was not sent: it would have opened the microphone on the author's
  screen.
- In the page, `webkitSpeechRecognition` exists and `navigator.mediaDevices` does not: the web view offers a
  speech recogniser of its own but no microphone to a page. Whether that recogniser works was not tried (it
  would ask for permissions the app has no usage lines for).
- On this Mac, Dictation is turned on in System Settings. Whether it is on a friend's Mac is not known; macOS
  offers to turn it on at the first use.

Not measured: how well any recogniser hears a maths question from a real voice at a laptop. A test with
synthetic speech was left out on purpose: it flatters every recogniser.

## 4. What the research says

### 4.1 Player controls

- Learners use them constantly. 8,180 sessions of 5 to 11 minute videos held 40,012 pauses, 15,308 rewinds and
  34,350 skips: about 4.9, 1.9 and 4.2 a session (Gritz et al. 2025, arXiv 2505.01753; opened; the division is
  the research agent's).
- Where they go back to: of the peaks of re-watching in 862 edX videos, 25% were the start of new material, 23%
  a return to earlier content, 39% hearing an explanation again; 61% sat at a visual transition (Kim et al.
  2014, L@S; opened).
- Going back is clumsy by time: users jump back 2.6 times a video and more than half of those jumps correct the
  one before (Zhang et al. 2017, WWW Companion; opened in part). An argument for stepping by sentences.
- A pause button helps even unused: learner-paced groups did better with less load "despite the fact that the
  stop and play buttons were rarely used" (Hasler, Kersten & Sweller 2007; abstract).
- Breaks help: 56 studies, retention d = 0.32, transfer d = 0.36, and learning takes longer (d = −0.92). Breaks the
  system puts in: retention 0.42, transfer 0.35. Breaks where the learner clicks to go on, which is what Continue
  is: retention 0.19 (not significant), transfer 0.45 (Rey et al. 2019, Educational Psychology Review; opened).
- Convention: Space or K pauses, J and L are ten seconds, the arrows five, Option with an arrow is the chapter
  before or after; chapters are marks on the bar with the title above it (YouTube's help pages; opened). Eight
  people watching instructional videos "paused and replayed repeatedly" and found rewinding by clicks tedious;
  the advice is chapter marks on the bar and one short video a step (Nielsen Norman Group; opened).

### 4.2 Titles, chapters and the hand-over

- A table of contents improved recall of the topics; learners still navigated mostly by the timeline, and
  memorising and comprehension did not change (Cojean & Jamet 2022, 57 students; abstract).
- A summary in the pause between segments improved retention; a summary the learner writes or imagines improved
  transfer too (Wang, Wang, Mayer et al. 2023; abstract).
- Memory is updated at the boundary between events and more is lost across one than within one (Zacks; Radvansky;
  snippets). A silent 46 s and a wiped stage is a hard boundary.
- Not found: what 3Blue1Brown, Khan Academy or Coursera do at a section break; any figure for how many viewers
  use chapters.

### 4.3 The pointer

- Cues help a little: r = .17 over 27 studies (Richter, Scheiter & Eitel 2016), d = .38 over 29 (Alpizar, Adesope
  & Wong 2020); both snippets.
- The closest study to this pointer: 124 novices, a video lecture with the teacher's gaze shown as a cursor, the
  mouse cursor, both or neither. Neither cursor changed learning or effort. The gaze cursor made the teacher
  "easier to follow" by the students' own report (Emhardt et al. 2022, Journal of Cognitive Psychology; abstract,
  checked by a second search).
- A pointer works for the eye that stays with it: the mean distance between a learner's gaze and a laser pointer
  predicted quiz scores (Sauter, Wagner & Huckauf 2022, ETRA; abstract fragments).
- Dot against spotlight, 75 students: first look at the right place after 1236 ms with a spotlight (the rest
  dimmed), 1530 ms with a dot, 1632 ms with nothing; the dot did better on interpreting (74% against 69% and 67%).
  The review that reports it warns that a gaze display on rich material can overwhelm novices (Jarodzka et al.
  2013, read in Jarodzka, Holmqvist & Gruber 2017; opened).
- A cursor that moves as the picture is drawn taught as well as a drawing hand, and both beat the finished
  picture (Zhang, Guo, Son et al. 2025, Memory & Cognition; summary). There the pointer is where ink is arriving.
- What pulls the eye is the start of motion, or a jump: "the onset of motion does indeed attract attention", motion
  as such does not reliably (Abrams & Christ 2003; abstract). Later work disputes how much is the onset and how
  much the jerkiness; the question is open. Either way each hop is a pull, and there are eleven a minute.
- Sharp sight survives an image sliding over the retina at up to about 2.5 degrees a second (Westheimer & McKee
  1975; abstract). An eye that follows a dot circling a number at 11 degrees a second is not reading the number.
  The second half of that sentence is my inference, not a finding.
- 3Blue1Brown has no pointer. His library's marks are single events: Indicate, Circumscribe and Flash last one
  second, FocusOn two (manim's source; opened). Presenters' guides say: point, hold still, switch off, and never
  circle (university guides and a blog; not research).
- Not found: any comparison of a dot with a ring that is drawn and held; any number for how many moves a minute
  are too many; how long teachers hold a pointing gesture.

### 4.4 "Explain again"

- Learners rarely ask. After an error about a quarter ask for help, never more than 30% (Roll, Aleven, Koedinger,
  through Education Week; secondary). In a two-year randomised trial of Khanmigo in 18 schools, "seeking help with
  one's own confusion remained a choice, and most students declined it most of the time"; Khan Academy then moved
  the tutor into the exercise, where it appears after a wrong answer (Oreopoulos et al., working paper, through
  Chalkbeat and KQED; the articles were opened, not the paper).
- "Do you understand?" does not work: students' answers to it were "very misleading" (Person, Graesser et al.
  1994; snippet). Khan Academy's learning officer: students "aren't great at asking questions well" (snippet).
- An explanation helps when it fits what the learner already knows, and often does not otherwise (Wittwer & Renkl
  2008; snippet). No study was found that compares saying it again with showing it another way.
- Where products put it: Duolingo's "Explain my answer" sits on the feedback card after each answer; Google's
  Learn About has "Simplify" and "Go deeper"; NotebookLM has "Join" while the hosts talk, and reviewers note the
  pause before they answer (product pages and reviews; mostly snippets).

### 4.5 A teaching-style picker

- Matching teaching to a stated style has "virtually no evidence" (Pashler et al. 2008; snippet), though 89% of
  15,405 educators believe in it (Newton & Salvi 2020; snippet).
- Learners judge badly what teaches them: more than 80% rated the worse study method as good or better (Kornell &
  Bjork 2008; snippet); students in active classes learned more and felt they learned less (Deslauriers et al.
  2019; snippet).
- Giving learners control of instruction has an effect near zero: g about 0.05 over 18 studies (Karich, Burns &
  Maki 2014; secondary).
- What should change with the learner is how much they already know (Kalyuga 2007; snippet).
- Few people touch settings: under 5% of several hundred Word users had changed any (Spool 2011; a consultancy's
  blog, opened).
- Products for learners (Khanmigo, Duolingo, ChatGPT's study mode, Gemini's guided learning) have a mode switched
  on or off, not styles. Two large open-source tutors do offer personas (DeepTutor, OpenMAIC).

### 4.6 Choosing the model

No product made for learners was found that lets the learner pick the model. On a benchmark of tutoring, none of
16 current models passed 56% (TutorBench, arXiv 2510.02663; abstract).

### 4.7 Others

Of the open-source projects that turn a question into an animated lesson, the ones found render a video file
and have no player of their own; pausing and chapters are left to an ordinary video player. OpenMAIC (about 46
thousand stars) has a spotlight and a laser pointer, with no description of how they move. The forms of
interrupting the voice itself: NotebookLM's "Join", and a one-person project that flashes "Interrupted" for 0.9 s
so the learner knows it heard.

### 4.8 What people say

Hacker News on the Khanmigo trial: "Tutors are proactive, not reactive"; a good tutor "builds an understanding
of the learner's current mental model"; and those who most need help do not know what to ask. A study of 600
Reddit posts on best and worst teachers found the same traits praised and blamed, by what the learner valued
(through Education Week).

### 4.9 Talking instead of typing

All from search summaries (the notes say which).

- **Speech does not by itself teach better with a computer tutor.** With human tutors, moving from typed to
  spoken dialogue changed learning and time a great deal; with a computer tutor it made less difference (Litman
  et al. 2006). On AutoTutor, spoken and typed answers gave learning on par; recognition errors were unrelated
  to learning but lowered how the tutor was rated; highly motivated learners learned more typing (D'Mello,
  Dowell and Graesser 2011, and a related study of 24). So this is about ease and about feeling in front of a
  teacher, not about test scores.
- **Where it could matter: people say more than they type.** Spontaneous self-explanation is far more frequent
  spoken than typed (Hausmann and Chi 2002, through papers that cite it; a 2009 study found typing could match
  it). The tutor asks for a guess after part one, and a quarter of the author's messages are "I didn't get
  that": both are cheaper said than typed. Whether more of them would be said was not measured.
- **Speed.** Speech was 2.9 times as fast as a phone's on-screen keyboard (Ruan et al. 2016: 153 against 52
  words a minute). On a laptop keyboard the gap is smaller; the figure was not obtained.
- **A conversation needs an answer within a second.** People leave about 200 ms between turns (Stivers et al.
  2009, through secondary sources); voice assistants wait 700 to 1,000 ms of silence before answering (Stanford
  HAI, 2022). The tutor's first word comes a median 46 s after the question (2.2). A microphone that listens all
  the time promises a conversation the tutor cannot hold.
- **People do not talk to machines in front of others.** In a 2016 survey 98% of iPhone owners had tried Siri
  and about 3% used it in public (reports disagree on the exact figures). Nothing was found on students and
  tutors, but a library or a lecture hall is where much studying happens: typing has to stay the equal way in.
- **What others do.** Khanmigo has a microphone icon: it listens, shows the text of what it heard, and carries on
  from that message. OpenMAIC added microphone input. Both are speech-to-text into the same box, not a
  conversation. No figure was found for how many people use a voice mode where there is one.
- **The engines.** macOS Dictation: no code in the app, no permission for the app, nothing to install. Apple's
  Speech framework on-device: no limits on length, two usage lines and two permissions; its newest recogniser
  (macOS 26 only) scored 14.0 word errors in a hundred on earnings calls against 12.8 for Whisper small, and 2.1
  on clean read speech against 3.7. Inworld, whose key the friends already give for the voice, sells
  speech-to-text at $0.10 to $0.15 an hour of audio. A local Whisper needs a model of 150 MB to 1.5 GB on each
  friend's Mac.

### 4.10 A library

- **YouTube's home is other people's videos.** More than 70% of time watched there comes from its
  recommendations (YouTube's product chief, 2018). One learner's tutor has no catalogue to recommend from: the
  equivalent of "For You" over one's own lessons is "what to come back to".
- **Coming back works; watching again does not.** Of ten study techniques, practice testing and distributed
  practice are rated high utility and rereading low (Dunlosky et al. 2013). Spacing has 317 experiments behind
  it, and the best gap grows with how long the thing must be remembered (Cepeda et al. 2006). A library that
  only offers "watch again" invites the weak technique; one that brings a lesson back after some days and opens
  it with its own question uses the two strong ones.
- **People return to moments, not to whole videos** (Kim et al. 2014, section 4.1): a library should open onto
  parts, which is what the chapters of 5.2 and 5.3 give.
- **A picture is found faster than a title** (recognition memory for pictures; from memory, not checked against
  a source). The tutor's lessons are each built round one picture, so the cover is the lesson.
- **An empty box is hard.** Those who most need help do not know what to ask (4.8). A new install opens on "Ask
  anything" and nothing else.

## 5. What I would do

Order: 5.1 is an hour and changes what every new person meets. 5.2 and 5.3 are one piece of work and answer the
loudest complaint. 5.4 needs their eyes, so it should be in their hands early. 5.5 lives in the bar that 5.2
builds. Of the two later additions: the first step of 5.7 is small and can go with 5.1; 5.8 comes last, because
a library is only worth opening once a lesson has a title, parts and a player.

### 5.1 The model: one tutor, the author's

Opus with long thinking becomes what a new install starts on, and the model and thinking menus leave Settings
(the `--model` and `--effort` flags stay for the developer). Nobody else's product asks the learner this, and
the menus are how a friend ended up with a tutor the author has never tuned.

Said plainly: my test does not show Sonnet to be bad on a first answer, and it is three times as fast. The reason
to fix the model is that the lesson's habits are tuned and judged on one model, not that the other failed here.
Not known: what a friend's Claude plan allows of Opus. If a plan cannot run it, the app should say so in words
instead of quietly teaching worse.

Axioms: none.

### 5.2 A player bar

Under the stage, in the place and shape they know:

- back a sentence, play or pause, forward a sentence, and "Explain again" (5.5);
- a timeline with one tick a sentence and a taller mark where each part starts; a click goes to that sentence.
  Stepping is by sentence, not by seconds: the voice, the picture and the pointer are all cut that way, and jumps
  by time are what people overshoot;
- the parts as chapters, each with its title (5.3): done ones can be clicked and play again, the one playing is
  lit, the ones not yet made are shown as to come;
- the keys of a video player (Space or K, the arrows, J and L), working whenever the question box is empty;
- words on the five icons, or fewer icons.

The engine has every one of these moves already; it needs them as control lines from the server, and to tell
the page where it is. A live lesson has no known length, so the timeline shows what has been made, and the
chapters show what is planned.

Axioms: none (the interface, and control lines).

### 5.3 Parts with titles, and a hand-over

- Each part gets a title of a few words, written in the map beside its plan line. The tutor already writes one as
  the scene's name. Prompt change: the map's format, not a rule about teaching.
- The title is shown: in the chapter list, and on the stage as the part starts ("3 of 5 · The shadow") for two
  seconds, small, where the lecture player already writes its part number.
- The wait is used. While the next part is on its way the stage shows where we are: the question, the parts done,
  the title of the one coming.
- The wait is shortened: the next part is written while this one is spoken, checked, and played at once on
  Continue ("writing ahead" in the handoff). The price is a part thrown away when the learner asks something
  instead, which is the weekly limit's cost.

Axioms: none for the titles (chrome, like the question). Writing ahead changes nothing on the stage.

### 5.4 The pointer: fly, mark once, rest

The finger stays. What goes is everything a teacher's finger does not do:

- **It rests.** It flies to the thing (one fixed, short flight for every distance), draws round it or under it
  once, at one speed for every size, and then stays where it finished, still. The ring it drew stays, faint,
  while the voice is on the thing. No second lap, no slow orbit.
- **It moves less.** A pointing word that comes within about a second and a half of the last move gets the quiet
  underline the engine already has, and the dot stays. 44% of today's jumps come that soon. A run of neighbours
  read aloud ("ten to fifteen") is one sweep along them.
- **No tail across the picture.** The tail now draws an arc over whatever lies between two things.
- The subtitle's word-by-word light is tried against a plain phrase in the same recordings: it is the second
  thing that moves.

How to judge it: one lesson recorded three ways (as now; fly, mark once, rest; a ring that draws and holds with
no travelling dot), given to the friends who complained. This time theirs is the eye that counts: the author
built the dot and knows where it will go next.

Axioms: Continuity is kept (every move eased). Bounded focus is served better: one thing, for its sentence. The
pointer stays out of the picture's ink.

### 5.5 "Explain again"

Yes, with three conditions.

- **It carries the moment.** One click means "I did not get what you just said". The tutor is given the sentences
  just heard and the stage as it stands, which "pause and ask" already does, so the learner does not have to
  phrase a question. That is the step learners are known to be bad at.
- **It has one fixed place** in the player bar, and beside Continue at the end of a part. It does not pop up: a
  button that appears is one more thing that moves, and nothing can know the right moment for it. It may glow at
  the rests the tutor already writes after a hard step.
- **It answers fast.** A teacher answers in two seconds; today an answer starts after 46. A re-explanation is
  small and its plan exists, so it can be asked with quick thinking (whole answers in 12 to 14 s in 3.3; the first
  word would come sooner). Whether a quick answer is a good repair is the first thing to test.

What it says: the same step from another angle inside the same picture, in smaller steps, three or four
sentences, then the lesson goes on from the sentence where it stopped. The prompt already asks for that when a
learner is lost. A second click on the same step goes back to what the step leans on. It plays on the same
stage, as asides do in the lecture player.

A question typed in the middle of a part should become the same kind of aside, and stop throwing the part away.

Axioms: none.

### 5.6 A teaching-style picker: no

The evidence is on the author's side. The note on how to teach the learner is already in Settings and can be
edited by anyone who wants to. What a learner means by a style, when they can say it, is "slower", "another
example", "I know this": those are moves in the moment, and they are "Explain again", back a sentence and
forward a sentence.

### 5.7 Talking: say the question, do not hold a conversation

What the friend asked for is real, and the honest form of it here is "say it instead of typing it". Three steps,
and I would stop after the first until it has been used.

1. **Make the Mac's dictation reachable.** A microphone button in the question box that starts macOS Dictation
   (the `startDictation:` action AppKit already answers), and the "Start Dictation…" item in the Edit menu where
   Mac users look for it. While it listens the lesson pauses, so the microphone does not hear the tutor and the
   learner misses nothing. The words appear in the box; Enter sends them, as now. Nothing to install, no
   permission asked by the app, no setting. It needs one thing first: the author pressing the dictation key in
   the "Ask anything" box, to see that the words land there at all.
2. **Only if step 1 hears maths badly, or the friends' Macs do not have Dictation on:** the app records while a
   key or the button is held and sends the sound to Inworld's speech-to-text with the key they have already
   given. That costs a microphone permission, a usage line in the app's plist, and a signature that does not
   change at every build, or the Mac asks again after each update. The text is still shown before it is sent,
   as Khanmigo does: a wrong word in a formula can be seen and fixed, and the tutor copes with a garbled
   sentence anyway.
3. **Not now: an open microphone, interrupting the tutor by voice, talking back and forth.** The first word of
   an answer is 46 s away; the tutor's own voice would be in the microphone; and with computer tutors speech
   has not been shown to teach better than typing.

What is said goes where typing goes. Said in the middle of a part, it is "Explain again" with words (5.5).
Typing stays the equal way in: nobody dictates in a library.

Axioms: none.

### 5.8 A library: "Lessons", by picture, with what to come back to on top

The friend's instinct is right that a list of cut-off first messages is not a library. The pieces for a real one
are already on disk.

- **A "Lessons" page** in the sidebar, beside courses and chats: cards in rows. Each card is the lesson's picture
  (the finished stage), its title as text, how many parts and how long, and when. The title is the lesson's
  question from its map, or the title the tutor wrote on the stage; never the first words the learner typed. The
  sidebar's chat list takes the same titles.
- **Opening a card** opens the lesson in the player (5.2) with its parts as chapters (5.3), each with its own
  picture: the server keeps one end picture per answer instead of overwriting one per chat. Old chats get theirs
  in the background, about a minute for everything on the author's Mac.
- **The top row is decided for the learner**, which is the closed-system form of "For You". First "Continue":
  lessons whose map still has parts left. Then "Come back to": finished lessons some days old, a few at a time,
  and opening one asks the lesson's own question before anything plays. One fixed rule to start with (say two
  days, then a week), no settings and no ranking to tune.
- **For a new install, "Start here":** three to five finished lessons shipped with the app, so the first thing a
  friend sees is the tutor at its best, playing at once, before any 46 s wait. A scene is a few kilobytes. The
  voice would be made on first play with the friend's key; shipping the sound instead is 0.6 MB a clip on disk
  as it is cached now, and Inworld's terms for passing its audio on were not read.
- **Not:** video files rendered in the background (the stage plays any lesson at once and can be paused and
  jumped in; an mp4 is for sharing, and Save video stays for that); suggestions of new topics (inside a course
  that is the map's job); other people's lessons (the chats are private and the repo is public).

It finishes phase 6 of the app plan. It should come after 5.2 and 5.3: without a player and part titles a card
would open onto the same chat as now.

Axioms: none. The lessons stay where they are; the page reads them.

## 6. What is not known

- Nothing was shown to the friends. Every proposal is a guess until they use it.
- The pointer's numbers are from the author's lessons, not theirs. The engine is the same; the lessons differ.
- "Sonnet is poor" was not reproduced, and not disproved: only first answers were run, once each.
- Much of the research was read as abstracts and search snippets; the notes mark which. No paper compares the
  pointer designs proposed here: 5.4 is an argument from near evidence, and the recordings are the test.
- Degrees of visual angle are estimated for one screen and one distance.
- Whether keys reach the stage after a click, and the second typing bar, are read in the code and were not tried.
- Talking: nobody has spoken into the app. Whether macOS Dictation lands in the question box, how it hears a
  maths question, and whether the friends have it turned on are all untried; the research on speech and
  learning is from tutors that asked the questions, not ones that drew and spoke the answer.
- The library: nobody is known to go back to a lesson (the author went back to 3 of 70 chats, by a count that
  cannot see replays). The friends asking for it is the only sign that they would. "Come back to" rests on
  research about spaced practice and testing, not on anyone having used such a row in a tutor like this.
