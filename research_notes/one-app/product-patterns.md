# Product patterns for the one app (2026-12-05)

Goal: copy proven products where we can, say plainly where we could not find a number.
Marks: (opened) = I read the page itself; (summary) = only a search engine's summary of it; (memory) = my own
recollection, unchecked. Several help pages were read through a fetch tool that summarises the page, so
"opened" means the page's content came back, not that I saw the layout. Nothing here was seen on a screen.

Big gaps, stated first: YouTube publishes no number for how long a card teaser shows, no description of the
chapters panel, and no hover-preview spec. Netflix publishes no countdown length. Apple's HIG gives no limits
beyond "small" and "about three groups". For those, the answer is "not published"; where I add a figure from
memory it is marked.

---

## 1. Info cards, and "come back to where you were"

YouTube cards (https://support.google.com/youtube/answer/6140493, opened):
- Up to 5 cards on one video. Types: video, playlist, channel, link (link only for Partner Program members).
- The creator sets a start time for each card. At that time the viewer sees a teaser "for the time that you
  designate". The page gives no teaser duration (opened). From memory: the teaser is a small rounded box at the
  top right of the player with the teaser text, shown for a few seconds (about 5; unchecked) (memory).
- When the teaser is not showing, on a computer the viewer hovers over the player and clicks the card icon (the
  "i" in a circle, top right) (opened for hover + icon; the "i" shape is memory). On mobile the icon is there
  whenever the player controls are showing (opened).
- A click on the teaser or the icon lets the viewer "browse cards on the video": the cards open as a list, and
  they also sit under the description (opened). From memory, the video keeps playing while the card list is
  open (the page says the viewer can scroll the cards "while the video plays": opened).
- Optional message and teaser text; required for channel cards (opened).
- Not shown on videos made for kids; a video with cards gets no call-to-action overlay (opened). The end screen
  suppresses card teasers (see 2).
- Design takeaway: a card is an invitation, not an interruption. It never pauses the video. It is a separate
  object from the video and goes to a different page (a new tab for links in my memory).

Product that does "come back" well:
- Wikipedia Page Previews (https://www.mediawiki.org/wiki/Page_Previews, opened). Hovering a link (or keyboard
  focus on it) opens a small popover: the first paragraph part of the target, an image if there is one, and a
  settings cog. The dwell time before it opens is set per wiki; 250 ms is given as an example, not a default.
  Works with keyboard focus; uses WAI-ARIA tooltip semantics so screen readers ignore it. The page does not say
  how it closes. Turn-off from the cog. The Android app version raised links clicked per page by 20%. You never
  leave the page, so "coming back" costs nothing. This is the model for a prerequisite peek: the original
  place is still on screen.
- YouTube Miniplayer: key `i` opens it (opened, shortcuts page). I did not open a page describing the
  miniplayer's size, position or the "expand" control (memory: bottom right, with play/pause, close, and an
  expand button that returns to the full video at the same time).
- YouTube mobile "Release to cancel" while seeking (https://support.google.com/youtube/answer/12825599, opened):
  drag the scrubber back toward where you were, wait for a vibration or the "Release to cancel" message, lift
  the finger, and you return to the previous spot. Mobile only. This is the one documented "return to where I
  was" gesture on a seek bar. Also: a Cancel button exists in precise seeking (opened).
- Not found: a documented "return to video" button for a card. Nobody I found documents it; for cards the
  video simply keeps playing, so nothing is left to return to.

Design consequence for us: our video pauses between sentences, so a side lesson is a real detour. Wikipedia
shows the detour can be a popover over the page; YouTube shows it can run while the main thing plays. Neither
product has a "side lesson that replaces the stage and returns". We will be inventing that part; the nearest
pattern is the miniplayer (the main thing shrinks, the side thing takes the stage, one button swaps back).

---

## 2. End screens and "next up"

YouTube end screens (https://support.google.com/youtube/answer/6388789, opened):
- Run in the last 5 to 20 seconds of the video. Video must be at least 25 seconds long.
- Up to four elements on a standard 16:9 video. Types: templates, video, playlist, subscribe, channel, link
  (link only for Partner Program members).
- All elements show at the same time by default; each can get its own timing.
- Card teasers and the video watermark are hidden during the end screen. Viewers can hide end screens.
- Not available on made-for-kids videos, YouTube Music and Kids apps, 360 videos, and mobile web (except iPad).
- Design takeaway: four choices, shown for the tail of the video, never earlier.

YouTube autoplay (https://support.google.com/youtube/answer/6327615, summary of the page via search):
- At the end of a video the player shows what plays next; if you scroll past the player or type (a comment,
  a search), the next video will not auto-play. Desktop: an autoplay switch at the bottom of the player.
  Mobile: a Cancel button at the end. Autoplay stops after 30 minutes inactive on mobile data, 4 hours on
  Wi-Fi (summary). Settings are per device. I could not find the countdown length in any official source;
  my memory says about 8 seconds with a circular timer (memory).

Netflix:
- "Are you still watching?" (https://help.netflix.com/en/node/114059, opened): on TVs and TV streaming devices it
  appears after 3 episodes and 90 minutes of uninterrupted watching; on other devices after 3 episodes in a row
  without using any player control. The page does not say what happens if you do not answer and does not say how
  to turn it off, except that you can turn off autoplay of the next episode (separate page).
- Autoplay next episode (https://help.netflix.com/en/node/121518, summary): a per-account setting, "Autoplay
  next episode in a series on all devices". Netflix does not autoplay on a mobile network (summary,
  https://help.netflix.com/en/node/100365).
- Credits (https://help.netflix.com/en/node/114058, summary): "Watch Credits" lets you keep the credits; for
  a last episode or a movie the credits shrink into a smaller window and Netflix suggests what to watch next.
  The 2012 post-play launch also minimised the credits and previewed the next episode
  (https://techcrunch.com/2012/08/15/netflix-post-play/, summary).
- No official Netflix countdown length found. HBO Max's help says Next Episode sits at the lower right with a
  10 second countdown (https://help.hbomax.com/ba-en/Answer/Detail/000001251, summary). From memory Netflix's is
  about 5 seconds (unchecked) and "Skip Intro" appears as a button at lower right during the intro (memory).
- Design takeaway: the next thing starts by itself unless you act, there is a visible way to stop it, the
  "still watching" check exists to stop waste when nobody is there (after 3 episodes / 90 min). For a tutor, the
  waste is Claude usage, which makes that check relevant: do not auto-play a third part without a touch.

Fit to our need (a few taps instead of typing): YouTube's four elements is the best precedent for how many
choices; Netflix's shrink-the-picture-and-offer is the best precedent for how it looks.

---

## 3. The timeline, chapters, and the player's keys

Chapters (https://support.google.com/youtube/answer/9884579, opened; https://support.google.com/youtube/answer/12825599, opened):
- Creator rules: first timestamp must be 00:00, at least three timestamps in ascending order, each chapter at
  least 10 seconds long. Manual timestamps override automatic chapters. Automatic chapters exist and are on by
  default for new uploads.
- On the bar: "Chapters are marked by a vertical line in the progress bar" and "the chapter title appears as you
  move between sections" (opened). A 2020 report says the bar is split into segments separated by small gaps and
  hovering shows the chapter title (summary, https://www.ghacks.net/?p=160299). From memory the hover shows a
  thumbnail, the time, and the chapter title under it (memory); the help page gives no thumbnail detail
  for the hover. A chapter title also sits next to the time under the bar, and clicking it opens the chapter
  list (memory, partly supported by "selecting the chapter title in the video player above the progress
  bar" (opened)).
- Seeking (opened): drag the red dot up for "precise seeking": a row of thumbnails appears below; Cancel stops it.
  A "most replayed" graph can show above the bar while seeking (needs enough views).
- Keys (https://support.google.com/youtube/answer/7631406, opened). Exact list:
  - `k` pause/play; Space play/pause when the seek bar is selected, or activates a focused button.
  - `j` back 10 s; `l` forward 10 s; Left/Right arrow back/forward 5 s (when the seek bar is selected).
  - `0` to start; `1` to `9` jump to 10% to 90%; Home/End start/last seconds (seek bar selected).
  - `,` and `.` previous/next frame while paused; `<` and `>` slower/faster playback.
  - Ctrl + Left/Right (Windows), Option + Left/Right (Mac): previous/next chapter.
  - Up/Down arrow: volume plus/minus 5% (seek bar selected); `m` mute.
  - `f` full screen (Esc exits); `c` captions; `i` miniplayer; Shift+N next video, Shift+P previous (playlist only).
  - `/` focuses the search box (not the player).
- Notice: Space does not always mean play/pause: it only does so when the seek bar is selected. Arrow keys likewise.
  That is why `k` and `j`/`l` exist: they work wherever focus is in the player (memory on the reason; the page
  just says "in player").
- Design takeaway for us: copy `k`, `j`, `l`, `,`, `.`, `0`-`9`, `f`, `c`, and Option+Arrow for parts; one tick per
  sentence is finer than YouTube's frames and chapters, so `j`/`l` could mean back/forward one sentence.
  The key set is the one thing every learner of video already knows.

---

## 4. Chapters, playlist and transcript panel

- Transcript (https://support.google.com/youtube/answer/15930243, summary): in the description, click "Show
  transcript"; it scrolls to the current caption as the video plays; clicking a line jumps there; some videos
  have a search box at the top; the chapters can be found through it. Missing when the video has no captions.
  A panel menu toggles timestamps (third-party guides, not Google).
- Chapters panel: I found no official page describing the chapters panel's rows. From memory (unchecked): on
  desktop it is a panel in the right column (or in the description as "In this video"), each row a small
  thumbnail, the chapter title, and the start time; the current chapter is highlighted (and in the panel it
  gets a darker background or a marker); clicking a row seeks to its start; on a narrow window the panel moves
  below the player and becomes a collapsed section (memory). Treat all as to-be-checked by looking at the
  product.
- Playlist panel: no official description found. Memory: a panel in the right column, header with the playlist
  title, the position "3 / 12", loop and shuffle buttons, rows of thumbnail, title, channel, the current row
  highlighted with a play marker; in a narrow window it goes under the player (memory).
- Design takeaway: nothing official to copy; the safest published fact is the transcript's behaviour: one row
  per unit, the current one scrolled into view, click to jump. Our "parts as chapters, sentences as ticks" is
  that plus the bar.

---

## 5. The menu on a chat in a sidebar

Claude (https://support.claude.com/en/articles/8230524-how-can-i-delete-or-rename-a-conversation, opened):
- Web: hover over the chat, click the "⋮" button, choose Rename or Delete; for delete you "confirm with Delete
  again" (a dialog). Bulk delete: claude.ai/recents, hover a chat, "⋮", Select (or the filter icon first), tick
  boxes or Select all, Delete and confirm.
- iOS: touch and hold the chat for Rename or Delete. Android: the "⋮" menu top right for the open chat.
- Deleted chats leave history at once and are removed from Anthropic's systems within 30 days. The page
  does not mention undo, starring or search (opened).
- Starred chats and "Add to project": the official Projects page says a standalone chat can be moved into a
  project from the dropdown by the chat's name, "Add to project", and that starring a project shows it in the
  left panel (https://support.claude.com/en/articles/9519177-projects, summary). A Starred section with an
  "Unstar" option comes only from third-party tutorials (https://www.guideflow.com/tutorial/how-to-unstar-a-chat-from-the-sidebar-in-claudeai, summary: not official). Grouping by date: Recents list (memory).

ChatGPT (https://help.openai.com/en/articles/8809935-how-to-delete-and-archive-chats-in-chatgpt, opened):
- Each chat has a "•••" menu with Archive and Delete. Archive hides it from the sidebar and keeps it searchable.
  Delete is confirmed with a "Delete chat" button, cannot be undone ("You cannot restore a deleted chat"), and
  is permanent within 30 days.
- Pin: the same menu, a Pinned section at the top of the sidebar; TechRadar reported a cap of three pins
  (summary, https://www.techradar.com/ai-platforms-assistants/chatgpt/pinned-chats-in-chatgpt-are-here-and-so-is-a-mildly-annoying-restriction; not confirmed by OpenAI). Rename and move-to-project are in the same menu
  (summary, third-party). Mobile: press and hold.

Apple HIG, context menus (https://developer.apple.com/design/human-interface-guidelines/context-menus, opened as markdown):
- Reveal by Control-click or secondary click on a Mac. The menu is hidden by default, so "always make context menu
  items available in the main interface, too".
- Few items: "aim for a small number of menu items"; "in general you don't want more than about three groups".
  Only relevant, frequently used commands; not rare ones.
- Submenus one level at most. Hide unavailable items, do not dim them (except Cut/Copy/Paste on macOS).
- Frequent items where people look first; no keyboard shortcuts shown in context menus (show them in the main
  menus).
- Destructive items: the guidance (iOS, iPadOS, visionOS) is to put them at the end and mark them destructive,
  red text. On macOS the page gives no separate rule. Alerts page: include Cancel with a destructive action
  (summary).
- Be consistent: if some lists have context menus and others do not, people think it is a fault.

Design takeaway: both products use a hover "…" that is also the right-click menu, a rename inline or in a
dialog, delete last and confirmed, deletion without undo, with a 30-day back-end purge. A chat menu of
Rename, Star/Pin, Move to course, Delete (in that order, delete last and red, one confirmation) matches all
three. Neither product documents undo; a toast with Undo would be our own addition.

---

## 6. Library or home page

- YouTube: I found no official page naming the "Continue watching" shelf. What is documented: recommendations
  on Home can be removed with "Not interested", and watch history can be turned off, which removes the personal
  Home (https://support.google.com/youtube/answer/6342839 and https://support.google.com/youtube/answer/95725, summary).
  From memory: a video card shows a 16:9 thumbnail, a duration badge in the corner, a red progress bar on the
  thumbnail for partly-watched videos, title (two lines), channel and views (memory).
- Netflix: rows are ranked as a whole: the order of rows is itself a ranking problem, and within a row videos are
  ordered by a row-specific algorithm (https://netflixtechblog.com/learning-a-personalized-homepage-aa8ec670359a via a copy, summary:
  https://gwern.net/doc/www/netflixtechblog.com/2f5717e8bbdc98d2caf5c7a972359fbb7e7c0b28.html). Artwork is
  chosen per member by a contextual bandit (summary, QCon 2018 talk). I could not confirm "Continue Watching"
  position or row naming from a source. From memory: Continue Watching is near the top, each card carries a
  red progress bar under the artwork, rows are named for a reason ("Because you watched X") (memory).
- Khan Academy (https://support.khanacademy.org/hc/en-us/articles/115002552631 area; summary): five skill levels:
  Not started, Attempted, Familiar, Proficient, Mastered. The course page's "Course progress" at the top counts
  only Proficient and Mastered skills ("X of Y skills to Proficient") and expands per unit; a unit page lists each
  skill with its level; levels can go down as well as up (summary).
- Brilliant (https://brilliant.org/help/using-brilliant/what-is-a-streak, summary): a streak count on the home
  page; a missed day resets it unless a streak charge is used; lessons are reset one at a time on the course page
  (Redo icon or Review); updated courses may show a completed course as incomplete when lessons are added
  (summary). I did not find official text on its course page layout. Duolingo's path and Coursera's
  progress pages were not found in an official source (Coursera blog on progress:
  https://blog.coursera.org/new-progress-tracking-features-on-coursera, not opened).
- Design takeaway: what is documented and shared by all: a progress mark on the card itself (bar or "X of Y"),
  not-started shown as plain (no mark), levels rather than a bare percent for skills, and the order of shelves
  is decided by the service, not the user. Khan's note that levels fall as well as rise, and Brilliant's that a
  completed course can reopen, matter for us because our parts are generated and may change.

---

## 7. Covers for courses or projects, peek on hover

- Wikipedia previews above are the best documented hover peek: the dwell time is configurable (250 ms as an
  example), keyboard focus works, it shows a paragraph and an image, and it has a way to turn it off
  (opened).
- Claude Projects: help pages describe a project as having a name, a description and a knowledge area
  (https://support.claude.com/en/articles/9519177-projects, summary); I found no official mention of a cover
  image, and no hover peek on projects. ChatGPT projects likewise (not found). Netflix's hover preview (a
  card grows, plays a short clip, shows buttons) is from memory only; no source found.
- Apple HIG on context menu previews (iOS): "prefer a graphical preview that clarifies the target"; the preview
  is shown beside the menu on a long press (opened). That is a peek on press, not hover.
- Design takeaway: for a cover we have our own material: the finished stage picture and the title the tutor
  wrote. No product I could verify documents what a "peek" shows beyond Wikipedia's first paragraph + image,
  which is a fair model: title, one-line question, the stage picture.

---

## 8. Voice input in a chat box

Claude Code (https://code.claude.com/docs/en/voice-dictation, opened): the most detailed spec I found.
- Two modes. Hold: hold Space; "keep holding..." during a brief warm-up, then "listening..."; the cursor becomes
  a bar that rises and falls with the microphone level (not if reduced motion is on). Text appears as you speak,
  dimmed until final. Release stops and finalizes. The transcript is put at the cursor and waits for Enter,
  unless `autoSubmit` is set (then sent if at least 3 words). Tap: tap once to start, footer shows
  "● REC · tap to send", tap again to send; 3 words or more are submitted at once; fewer are inserted but not sent
  "so an accidental tap does not send a stray word". Tap needs the box to be empty to start.
- Stops by itself after 60 seconds with no recognised words or 10 minutes total; the words stay in the box and
  the footer says why ("dictation stopped after 1m with no new words", "...lost the connection", "...lost the
  microphone", "...the prompt lost focus", "...the prompt changed"). Cancel: Esc or Ctrl+C discards the
  transcript and restores the box to what it held before.
- Errors are named plainly: "Microphone access is denied", "No audio detected from microphone", "Voice
  connection failed", "No speech detected" (with a fix for each); three failures in 10 seconds pause the
  feature for 10 seconds. Transcription does not count toward usage limits. Words are fixed by editing in the
  box (it is a normal text box). Audio goes to Anthropic's server, none is processed locally.
- Vocabulary hints: the project name and branch are given to the recogniser (a model for us: give it the
  lesson's terms).

Claude mobile (https://support.claude.com/en/articles/10065434-use-dictation-on-claude-mobile, opened): tap the
microphone icon on the right of the input field; first use asks for a language; speech "will automatically appear
as text in the chat window"; tap the arrow to send; the "X" cancels without sending. Listening indicator and
errors are not described. Languages: English plus a list in beta. Audio is deleted after conversion
(summary of a search result).

Claude voice mode vs dictation (https://academy.claude.com/tutorials/how-to-choose-between-voice-mode-and-dictation, summary only; the fetch was
redirected): dictation puts the words in the message box to edit before sending; voice mode is a separate
live conversation with its own button; sources disagree on whether the phone's mic is hold or tap, and the
help centre says tap.

ChatGPT (https://help.openai.com/en/articles/12168547-voice-dictation-faq, summary): a microphone "Dictate" button next to the Voice button; the recording is
transcribed and returned as text you can edit before sending; Voice is the separate live mode; the audio is kept
as long as the chat exists, and removed within 30 days after deleting the chat. I did not open the page and so
do not know its cancel/confirm controls (I recall a check mark and an X while recording: memory).

macOS Dictation, Gemini, WhatsApp: not looked up. From memory (unchecked): macOS Dictation is a system key
(press the dictation key or the Edit menu's Start Dictation) that types into any focused text field with a small
microphone indicator; WhatsApp is hold-to-record with slide-left to cancel and slide-up to lock, and the message is
sent on release (memory).

Design takeaway: all the verified products put the text in the box for review (Claude, ChatGPT, Claude Code
default). Claude Code's own rule, "three words or fewer is never sent", is a cheap guard. Hold-to-talk needs no
second action but is awkward on a Mac without a hold key; tap-to-toggle needs a visible "recording" state and a
cancel (X). Auto-stop at 60 s of silence and a reason shown is a good pattern.

---

## 9. Showing usage or limits

Claude app (https://support.claude.com/en/articles/11647753-understanding-usage-and-length-limits, opened):
- A 5-hour session: "The period starts when you send your first message, and your limit resets in full five
  hours later." Weekly limits across all models, resetting at a fixed time per account; some plans also have a
  separate weekly limit for one model. Where: Settings > Usage, "Current session" with time remaining.
- Usage credits let work continue past the limit.
- Warnings (https://support.claude.com/en/articles/12466728-understanding-claude-error-messages, opened): the banners
  read "Approaching session limit", "Approaching weekly limit", and "You've used X% of your weekly limit." The
  percentage appears only when available. No threshold is published. A third party guesses 80 to 90% (not
  official).
- Hitting the limit tells you when you can use it again (weekly: a day and time).

Claude Code (https://code.claude.com/docs/en/costs and https://code.claude.com/docs/en/statusline, opened):
- `/usage` shows, for subscribers, plan usage bars, activity, and a breakdown by skills, subagents, plugins and
  MCP servers as percentages, with recommendations ("25% Trim ... 49k tokens per request"); `d` and `w` switch
  between last 24 hours and 7 days. If the usage request fails it shows the last known bars (within 60 minutes)
  with "Showing last-known usage" and `r` to retry. A dollar figure is estimated at list price and is "not relevant
  for billing" on subscriptions.
- The status line gets `rate_limits.five_hour.used_percentage`, `rate_limits.seven_day.used_percentage` (0 to
  100) and `resets_at` (Unix seconds); present only for Pro, Max and Ultra and only after the first response.
  Context window used percentage is also given.
- At the limit: "You've hit your session limit" or "weekly limit" with the reset time; Claude Code can wait and
  continue the interrupted task automatically after the reset (version 2.1.234 or later).
- Claude Code does not send a suggestion request while the account is close to or at its limit (opened).
- Cursor and ChatGPT: not looked up.

Design takeaway: a number is shown as percent with a reset time, in two windows (5 hours and 7 days); the
warning has two stages ("approaching" then "hit") and names the reset; it should not use dollars on a
subscription. Because our tutor runs through the learner's Claude Code sign-in, `rate_limits` from the status-line
data is the only documented source for the percentages inside Claude Code, and it needs a response first.

---

## What surprised me, and what to check by eye

- YouTube documents very little of what we wanted: no teaser length, no chapters-panel rows, no countdown
  length. Those need looking at the product, or choosing our own values.
- YouTube's cards never pause the video and open as a side list. There is no documented "return"; the design
  "side lesson, then back to the sentence" has no verified precedent. The closest are the miniplayer (key `i`)
  and mobile "Release to cancel".
- Netflix's "still watching" is a waste-guard (3 episodes, 90 minutes). It maps to our usage limits better than
  to a UI nicety.
- Neither Claude nor ChatGPT documents undo for a deleted chat. Both purge within 30 days.
- Claude Code's tap mode refuses to send under three words; that is a documented guard.
- The Claude help page on chat management says nothing about starring; only third parties do.
- Not checked at all: Gemini, WhatsApp, macOS Dictation, Cursor, Duolingo, Coursera, Netflix hover preview.
