# Acting on the picture, zoom, the microphone, the pointer at rest, emphasis (2026-12-06)

The user, after the motion study and the pointing research: hover over a thing and a faint tag by it says its
name and asks "do you have a question about this?", with the question typed there; what other interaction is
possible (zoom?); a microphone button; what "idea 1" of the motion study is; what to do about the pointer (the
user loves it, three friends of three find it distracting, the user thinks it is the constant movement); the
tutor showing emphasis ("a really cool zoom … slow motion"). And the rule for all of it: **audit, research and
test, build nothing, and everything must keep the axioms.** Nothing below is in the product. What was run was
read-only, or a scratch build outside the repository.

Each source says whether it was opened. Most here are search summaries.

## 1. Hover and click: what the code already has

- **The engine reads the mouse every frame** (`eng.pointer(rm::inFrame(GetMousePosition()), …)` in main.cpp) and
  uses it for one thing, the learner's sliders (`Engine::pointer`, markup/controls.cpp).
- **It knows where every thing is, and its shape.** `refBox(ref, box)` gives the box of a thing, a cell, a span
  or a part of a formula as drawn now; `fingerPath` gives its shape (along a link or a curve, round an outline).
  Both were built for the pointer. So "which thing is the mouse on" needs no new markup and no new layout.
- **The engine knows when each thing arrived** (`bornAt_`), so "where did this come from" has its answer too
  (not traced further than that the map exists).
- **The page cannot draw over the stage.** In the app the stage's view lies over the page (section 6 of the
  handoff), so a text field of the page's cannot stand at a vector. It could in the other arrangement (`tutor
  trial`, the stage under the page), which nobody has seen in a real window yet.
- **The engine has a typing bar of its own** (main.cpp, raylib's characters), from before the app: it takes no
  paste, no dictation and no input method, and in the app the page holds the keyboard.
- **What a thing is called, counted** over the 35 real lessons on this Mac (84 scenes; `measure/names.py`,
  counts only): 3,092 things are the dots of a crowd with no name (a python block's samples). Of the other
  463: 67% carry a label the tutor wrote, 16% are writing themselves (a formula, a text, code), 15% have only
  their id, mostly links, lines and crosses with a one- or two-letter id. **So a name is already on the stage
  for most things.** A tag that only repeats it adds little; what the tag adds is "this can be asked about",
  and which thing exactly a question would be about.

## 2. Hover and click against the axioms

| rule | what the tag must do to keep it |
|---|---|
| Claude never gives pixels | The engine places the tag, as it places a label: beside the thing, off other ink |
| 3 Zero | The tag is not part of the picture: the stage's own colour (`col::ui`), never a script colour; not in `picture()`, the checker, the readback, a cover, a video or the picture sent to Claude. It says only what the script says: the label, else the id, the kind, a value it has. Nothing invented |
| 5 Bounded focus | The learner's light is not the tutor's. A hover outlines the thing and dims nothing (`focus` is the tutor's, for one sentence); it is gone when the mouse leaves; it does not move the pointer |
| 4 Continuity | It fades in after a short dwell and fades out; nothing in the picture moves |
| 1 Identity, 2 Structure | Untouched: nothing is added to the scene, removed or rescaled |
| 6 Decodability | The scene reads back the same with or without it. The question carries the thing in the readback's own words (`u`, `a[3]`, `f[win]`), so the tutor is told which thing in Dan |
| live only | None on an instant engine, like the pointer |

It complements axiom 3 in one more way: **a hover can light everything the script relates to the thing** (`of=`,
`at=`, a link's ends, a formula part of the same colour). "Shared ink means related" becomes something the
learner can test by pointing. Visualisation calls this brushing and linking.

## 3. The design recommended

1. **Hover**: after a quarter second on a thing, it is outlined and a small tag beside it says its name, what
   it is, and "Click to ask about it". The lesson does not pause. A crowd's dot gets no tag by itself: the
   pile is the thing.
2. **Click**: the voice pauses at the end of its phrase (the user's decision of 2026-12-05), the tag stays
   pinned ("Asking about u"), and the question box under the stage is now about that thing ("About u", with a
   way out). Typing, paste and the microphone all work there, because it is the page's own box. The question
   goes through "Explain again" with the thing (`askText`'s `thing`), which answers in about 10 s where a new
   answer takes about 46.
3. **The field on the vector itself**, as the user pictured it: later, and only if the trial of the stage
   under the page holds. An engine-drawn field would lose paste and dictation, which the user also asks for.
4. **Reaching a thing**: by distance to its shape, generous (some 12 px on the screen), nearest wins. In a
   tiled window the stage is about 690 px wide and an arrow is one pixel thick. The one study found on this
   (below) lost its users exactly there: areas too small, highlights too faint to notice.

A mock, drawn over a real frame: `.tutor_cache/app/hover-mock.png` (not in the repository).

Not known: any of it in a real window; whether tags flashing under a moving mouse are calm; whether a learner
finds a thing can be asked about without being told.

## 4. Other ways to act on the picture, ranked

1. **Hover lights what is related** (above). No new markup. The strongest fit to the axioms.
2. **"Where did this come from?"**: a click's second offer plays the sentence that brought the thing. The
   player bar already goes to a sentence; the engine knows when a thing arrived.
3. **The microphone with a click**: "why is *this* one negative?" with the thing clicked, so "this" has a
   meaning. Needs both pieces; adds nothing new.
4. **Drag a number on the picture itself**: a point the script made a learner's control (a slider today) is
   dragged where it stands, not on a bar under the stage. Only what the script declared: scales are fixed over
   the slider's range, so axiom 2 holds, and nothing the script did not offer can be moved (position comes
   from structure).
5. **Turn a 3D picture by dragging**: a view move, the learner's until the tutor next moves the camera.
6. **Zoom by the learner** (section 5).

Not recommended: anything that waits for the learner ("now you try" that holds the lesson: the user's own
rule), and dragging things the script did not offer. The evidence stays as it was: learner control by itself
teaches about as well as none (g = 0.05, Karich, Burns & Maki 2014, in `research_notes/one-app/
learning-evidence.md`). These are worth building for asking better questions, not as a way to learn by
themselves.

## 5. Zoom by the learner

- **Possible, and within the axioms if it is a magnifier.** The whole frame is already drawn through one
  transform (`rm::fitFrame`); a learner's zoom is a second one over it. No scale of the scene changes (axiom 2
  is about the scene's scales, and they do not move), the layout and the checker do not know of it, nothing is
  in the readback. It eases in and out (axiom 4), is held between 1 and about 3 times, and gives way: a
  double-click, or the tutor pointing at something outside the view, brings the whole picture back.
- **Not there today**: no wheel is read (`GetMouseWheelMove`), no pinch (`magnifyWithEvent:` on the stage's
  view), and nothing was tried.
- **What it is for**: reading a small stage. In a narrow window the labels are some 8 px tall. For learning,
  nothing was found that says a learner's own zoom helps.
- Rank: last of the six. Cheap, useful in a small window, not a teaching feature.

## 6. The microphone (planned here, not built: the user's "for everything")

**Superseded the same night** by `microphone-and-keys.md` beside this file: Inworld, whose key the friends
already paste for the voice, sells speech-to-text on that same key, so an outside service needs no second
sign-up. The recommendation there is Inworld first and the Mac's dictation as what works with no key. The
table below stands as the comparison made before that was known.

Decided earlier (`docs/plan-one-app.md`): push to talk, the words go into the question box to be read before
sending, the lesson pauses while it listens, no open microphone, no live conversation.

| way | needs | for | against |
|---|---|---|---|
| A. The Mac's own dictation, started by our button | nothing: the system listens, our app asks no permission (believed; not tried) | no model, no key, words appear in the box as spoken, works on a friend's Mac | how it hears maths is unknown; a WebKit bug report says dictation's panel can fail to show in a web view's empty field (bug 277236; search summary); its language is the Mac's |
| B. Our own recording, Apple's recogniser | microphone and speech permission | the lesson's own terms can be given as hints | macOS ties a permission to the app's signature; an app signed ad hoc, as ours is, is a new app at every rebuild and is asked again (Apple Developer Forums; search summary). A stable signature needs a developer identity, which a friend's Mac lacks |
| C. Inworld's speech-to-text | microphone permission, the voice key | one supplier for both directions | the same permission trouble; sound leaves the Mac |
| D. Whisper on the Mac | microphone permission, a model of over a gigabyte | best hearing of the four, probably | the download, and the same permission trouble |

**Recommended: A first.** It is the only one with no permission to lose, and the smallest: the button gives
the question box the keyboard, tells the lesson to pause, and sends the system's `startDictation:` (AppKit
answers it; the hand-built Edit menu gets the item too). Before building anything else, the user says the same
five maths sentences into it and into the microphone of Claude's own app, which is their bar. B only if A
hears maths badly.

Not tried by anyone here: dictation itself (nothing may be started on the user's microphone by a test), and
therefore the WebKit bug, and how maths is heard.

## 7. The pointer at rest: a fifth recording

The friends' word was "distracting"; the user's guess is the constant movement. The pointing research
(`research_notes/motion-taste/pointing.md`) says the same: teachers point about as often as the dot does, but
a hand goes to a thing and is still.

**Tested.** A fifth variant of the study build, `TUTOR_MOTION=rest` (in `study.patch` beside the motion notes:
`land`, and the dot flies to the thing, draws it once, a stroke once along, eases to a stop and is then
still; it is not sent to a whole thing that arrived in the last 1.2 s, since arriving was the pointing). The
same lesson, the same voice. Measured from the recordings at ten samples a second (`measure/dot-motion.py`,
which finds the dot's pale core):

| recording | dot on the stage | of that, moving |
|---|---|---|
| today | 46% of the time (50 s) | 100% (49 s) |
| `land` | 47% | 100% |
| `rest` | 44% (47 s) | 28% (13 s) |

So the pointing is all still there and three quarters of the movement is gone. The recording is as long as
the others (106.05 s; today 106.93 s). It is the user's lesson, so not in the repository:
`.tutor_cache/app/motion-rest.mp4`, and beside the other four in the user's `~/Movies/Tutor/Motion study/` as
"5 lands + pointer rests".

Not known: whether a still dot is calm or dead to the eye (the user's and the friends' to say); one lesson of
one kind; nothing on a plot or a graph. The script's "hops" figure counts fast movement, not hops: do not
quote it.

Left for after a verdict: both ends at once for a link, and no pointing at a second mention (the research's
other two findings).

## 8. Emphasis

**What the stage has**: `focus` (one thing lit, the rest receding, for one sentence), `indicate` (a pulse), the
camera on plots, `wait`, the rest after a formula step. The tutor is already asked for `wait 2s`/`3s` after a
crux step.

**What was found.**
- Marking what matters helps: d = .38 over 29 studies (Alpizar, Adesope & Wong 2020, ETR&D; search summary);
  r = .17 for signals that tie words to a picture, more for those who know little (Richter, Scheiter & Eitel
  2016, Educational Research Review; search summary).
- A zoom-in holds the eye on the centre, for longer, and cuts the looking back and forth between the centre
  and what is around it (Glaser & Schwan 2017, "the influence of digital zoom on attention"; search summary).
  So it is right when only the thing matters and wrong when the point is how the thing sits in the whole.
- Nothing was found on too much signalling as such. Effects for their own sake hurting learning is the
  "seductive details" finding (from memory; not looked up again here).
- From the motion study: the stage is already fitted to its picture, so a lean-in that keeps the picture whole
  was possible once in fourteen sentences; a zoom that cuts the picture cut a formula while the voice read it.

**Within the axioms, emphasis has to be**: bounded (axiom 5: one sentence, then everything returns), eased
(4), no new ink (3), a move of the view and never of a scale (2), and written in the scene so the readback
shows it (6). And one more, from "the engine owns timing and the camera's numbers": **the tutor says what
matters; the engine chooses how.**

**Proposed** (a change to the language, so it needs the user's yes and a measured prompt change):
- one word in the scene for "this is the moment" (`stress x`, say), at most one a part: a second is dropped
  with a lint, as retired placement words are. Rare is what makes it emphasis.
- the engine's means, in order: everything else recedes; **the change itself plays slowly and the voice waits
  for it**; a beat of stillness after; a lean-in only when the whole picture still fits. Then all returns.
- "slow motion" is that second step: the picture's own change given time, in silence. The voice is not
  slowed (the speed button's stretch could do it, and it would sound unwell).
- a "cool zoom" where the picture does not fit is not proposed: the study shows what it cuts.

Not known: whether the tutor would use it once and on the right thing (to be measured before it stays), and
what it looks like: nothing was built or recorded.

## 9. Idea 1 of the motion study, in plain words

Today a new thing fades in over a second, so when its word is said it is half there. In the test (`land`) it
takes a quarter of a second, begun just before the word, so it is there on the word. The lesson is no longer
or shorter. A frame of both at the same instant: `.tutor_cache/app/idea1.png`. Details: section 6 of
`research_notes/motion-taste/notes.md`.

## 10. The engineer's order

1. **`land` and the resting pointer**, together, once the user and the friends have watched recording 5
   beside recording 1. Both are the engine's (constants and the finger); a golden re-baseline on purpose.
2. **Hover names, click asks**, through the question box.
3. **The microphone button**: Inworld's speech-to-text on the voice key (`microphone-and-keys.md`), after the
   user's five sentences.
4. **Emphasis**: the markup shown to the user first; a prompt change, measured.
5. Learner zoom, dragging on the picture, turning 3D: after those, if still wanted.

## Sources

Opened in full: none this time. Search summaries only:
- Alpizar, Adesope & Wong 2020, a meta-analysis of the signaling principle:
  https://rex.libraries.wsu.edu/esploro/outputs/journalArticle/A-meta-analysis-of-signaling-principle-in/99900601052901842
- Richter, Scheiter & Eitel 2016, signaling text-picture relations: https://psycharchives.org/handle/20.500.12034/2019
- Glaser & Schwan 2017, digital zoom and attention: https://www.doi.org/10.1007/S11423-016-9495-9
- Brushing and linking, a small user study: https://arxiv.org/pdf/1209.2244
- Permissions and an app's signature: https://developer.apple.com/forums/thread/795739 ,
  https://developer.apple.com/forums/thread/741303
- WebKit bug 277236, dictation in a web view's empty field: https://bugs.webkit.org/show_bug.cgi?id=277236
- Text input and dictation in AppKit: https://developer.apple.com/documentation/appkit/nstextinputclient.md
