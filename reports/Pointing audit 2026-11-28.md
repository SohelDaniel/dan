# Pointing audit, 2026-11-28: the teacher's finger

The user's frame: a lesson has three things. The board (built), the teacher (built, still being worked on) and
the teacher's finger, which is missing. What the stage does today, a ring round a thing, is the teacher drawing
a circle on the board. A finger is something else: it is always there, it costs nothing, and it moves.

Nothing was built for this report. It is an audit of how the tutor points now, research on pointing, and a
proposal that waits for the user's yes.

## 1. How the tutor points today

Every way of pointing ends in the same drawing (`Engine::drawPulses`, markup/render.cpp): a yellow rounded box
round the thing's bounds, up within a tenth of a second, at full strength for half a second, gone after 1.1 s
(`Active::PULSE`, markup/engine.cpp).

| what the tutor writes | what the stage does |
|---|---|
| `[id]` glued to a word | the box, when the word starts |
| `{expr}` in a sentence | says the value, and the box |
| `indicate id` (also cell by cell with `stagger=`) | the box |
| nothing: a number or a letter said aloud that one thing on the stage shows ("pointing ahead", markup/binding.cpp) | the box, round that thing or round the glyphs in a formula, with quieter boxes where the same symbol stands elsewhere |
| `send a -> b` | a copy travels, then the box round `b` (0.8 s) |
| `focus id` | everything else dims to 20% for one sentence |
| `brace`, `enclose`, `underline`, `cross`, `check` | ink that stays: these are drawings, part of the picture |
| `camera zoom= on=` | the camera goes there |

The word times are real (Inworld's timestamps per word, `alignWords`), and a sentence's audio is fetched before it
is spoken, so the engine knows when each coming word will start.

## 2. What real lessons show

The newest 26 answers of the user's own chats (14 chats, 361 sentences, 7,830 words), counted with two throwaway
scripts over the turn files and `--check` with `TUTOR_DUMP_POINT=1`.

- **The tutor points a lot.** 263 of 361 sentences (73%) carry at least one pointer. In 45 more (12%) the
  picture changes on a word of the sentence, which draws the eye by itself. 53 (15%) have neither.
- **About 750 boxes, two thirds of them guesses.** 511 from pointing ahead (numbers and letters said), 118 `[id]`
  (in 79 sentences: one sentence in five), 67 `{expr}`, 46 `indicate`, 15 `send`. Annotations: 4. `focus`: 0.
- **Several a sentence.** Where a sentence points, 1.3 to 5.1 boxes by lesson, 12 in the densest sentence.
- **A box is short.** At 188 words a minute these lessons are about 42 minutes of speech. 750 boxes at half a
  second of full strength is about 15% of that time, and under a third even counting the fade (an estimate: the
  rate is assumed and overlaps are ignored). The rest of the time nothing says where the voice is looking.
- **Plain talk points less.** In the 20 answers before 2026-11-28 the engine guessed 1.6 pointers a sentence; in
  the 6 answers since, 0.4. The guesser knows numbers and letters. A voice that says what things mean ("the
  gap", "your average so far") gives it nothing to find. The topics differ too, so the two causes are not
  separated here.
- **Pointing words without a pointer.** 62 sentences say "this", "these", "those" or "here"; in 40 of them the
  tutor wrote no pointer (crude: "here's the game" is not pointing, and a guess may still have fired).

Looked at in frames (one sentence that reads a formula aloud, twelve snapshots a second apart):

- Each box appears and goes where it stands. Nothing joins one to the next, so a sentence with nine of them is
  nine separate events.
- Two of the nine went to the wrong place: the voice read the b of the formula and the box came up round the
  arrow named b in the picture below, half a stage away, then back. A box in the wrong place costs a glance; a
  moving pointer in the wrong place would drag the eye there.
- The box takes the thing's bounds. Round a diagonal arrow it is a large rectangle over empty space and over two
  other arrows.
- Between the boxes the voice said "the gap dotted with each column" and the stage pointed at nothing: the
  words that carry the meaning are the ones no pointer can be guessed for.

And 3Blue1Brown, from the mining already in `research_notes/Mining 3Blue1Brown`: a highlight there is
`Indicate`, `FlashAround`, a rectangle drawn round, or dimming the rest. No pointer. Those films are timed by
hand and edited, so each emphasis can be drawn. A tutor that improvises live is nearer to a lecturer at a board,
or to Khan Academy's pen cursor, which follows the voice the whole time (from memory, not checked against a
source).

## 3. What a finger is that a ring is not

1. **One thing that moves.** A ring is made new each time. A finger is the same object going from place to
   place, so the eye follows it instead of searching, and "from here to there" is visible.
2. **It has phases.** Gesture research names them (Kendon, Kita, McNeill): preparation, stroke, a hold after the
   stroke, retraction. The stroke lands on the word; the hold lasts as long as the talk about the thing does.
   The ring has one length whatever the sentence does.
3. **Its motion has a shape.** A tap is "this". Running along is "this curve", "it goes like this". A sweep is
   "all of these", "this side". Going back and forth is "these two go together".
4. **It is free.** So it goes with any word, also the plain ones ("this gap", "here"), not only with names.
5. **It leads.** A speaker's hand sets off before the word and arrives on it.

Herbert Clark's terms fit: people indicate by *directing-to* (pointing) and by *placing-for* (putting a thing
where the other will look). The stage is good at placing: since 2026-11-17 a thing arrives on its word.
Directing-to is the part that exists only as the ring.

## 4. Research

What was read, and how far (abstract, summary or the paper itself) is said with each.

**Pointing moves the eyes and makes a lesson easier to follow; the gain in learning depends on how it is done.**
- An on-screen agent that pointed at the exact part the narration named gave better learning and more looks at
  the right place than an agent pointing in the general direction, gesturing without pointing, or not gesturing
  (Li, Wang, Mayer & Liu 2019; abstract). A follow-up found pointing alone improved retention and gaze
  direction alone did not (Li, Wang & Mayer 2023; abstract).
- Pi et al. 2019, "Instructors' pointing gestures improve learning regardless of their use of directed gaze in
  video lectures": the title only was seen.
- A teacher's mouse cursor and gaze cursor shown in a video lecture, 124 novices: no significant effect on
  learning or mental effort; with the gaze cursor students said the teacher was easier to follow (Emhardt et
  al. 2022; abstract).
- Proxies for a lecturer's pointing and gaze, 100 students: no significant effect on learning; the pointing
  proxy rated best to use (Wagner et al. 2023; abstract).
- 23 students, four short videos with PowerPoint's laser pointer, eyes tracked: how far the gaze stayed from
  the pointer, and how much that varied, explained about a quarter of the variance in quiz scores (adjusted
  R² = .24, F(2,66) = 11.69, p < .001); neither measure correlated with scores alone (Sauter, Wagner & Huckauf
  2022; the paper was read; small and exploratory).
- Meta-analyses of signaling: small to medium (r = .17, larger for learners with little prior knowledge, Richter
  et al. 2016; d = .38, Alpizar et al. 2020; summaries).

**Pointing can cost.** 82 seventh-graders, the same spoken lesson four ways: students learned *less* when the
teacher gestured to the equations than when she did not, and gesturing to the graphs neither helped nor hurt.
The authors' account: the gestures drew attention to what students already took in well, at the expense of the
harder graphs (Yeo et al. 2017; read through a summary of the full text). Pointing at what the eye would find
anyway is not free.

**What cues are for.** Selection (look here), organization (this is the structure) and integration (this goes
with that); and cues for animations should be designed for animations, not borrowed from static pictures (de
Koning et al. 2009; abstract). Teachers use pointing most of all when they link two representations, an
equation and its graph (Alibali et al. 2014; abstract).

**A hand may matter by being a hand.** Students who watched diagrams being drawn with the instructor's hand
visible did better than those who saw the whole instructor (d = 0.36); diagrams that appeared stroke by stroke
without a hand, and animated diagrams, did not beat the control. The authors caution that hand and no hand were
never compared inside one experiment (Fiorella & Mayer 2016; dissertation abstract and the authors' own blog).

**Timing.** Most speakers start a pointing gesture before the word it goes with, and the peak of the gesture
falls in the stressed syllable (Esteve-Gibert & Prieto 2013, 702 gestures; Rusiewicz et al. 2013; Levelt et al.
1985; abstracts). No lead in milliseconds was verified.

**A pointer others must read needs a tail.** A remote pointer that leaves a fading trace was read more
accurately and with more confidence than a bare one (Gutwin & Penner 2002; abstract). The laser tools of
whiteboard apps have converged on the same form: a dot with a tail of constant length that shrinks away when
the dot stops (tldraw's write-up; Drawboard's "trail and point").

**A model's gaze shown as a moving dot** guides attention and on average helps learning (Xie et al. 2021, 25
studies, as summarised in Emhardt et al. 2023; summaries).

Not found: a study of a pointer inside a narrated animation with no instructor on screen, which is this case.
The nearest are the laser-pointer and cursor studies above.

## 5. The view

**The user is right, and it is not a matter of pointing more.** The tutor already points twice a sentence. What
it has is 750 small drawings, each without travel, hold or shape, two thirds of them guessed from numbers and
letters. And the plainer the tutor talks, the less of it there is.

**The equivalent of the finger is one pointer that belongs to the voice**: a small bright dot with a short tail
that fades, one on the stage, in the voice's own colour (the colour the spoken word already has in the
subtitle). It is not part of the picture, as `indicate` is not. It does five things a ring cannot:

1. **It arrives on the word.** It leaves early (the engine knows when the word will start) and lands as the
   word is said.
2. **It stays.** It rests on the thing while the sentence goes on about it, until the next pointing or the
   sentence's end, then fades. No parked dot when the voice points at nothing.
3. **It moves in the shape of the thing**, chosen by the engine from what the thing is: a tap on a dot, a box or
   a cell; under a term of a formula, as a finger runs under a word; along a curve, a link or an arrow from tail
   to tip; one sweep across a row, a span or a group.
4. **It goes from one thing to another**, and the tail shows the way: "this one goes with that one". This is the
   linking gesture, the one teachers use most and the research is kindest to.
5. **There is one of it.** A sentence that names nine things is one dot moving in the order of the words, not
   nine boxes. Read aloud, a formula gets a dot running under its terms.

`.tutor_cache/app/pointing-sketch.png` is a still of the idea on two real frames (a drawn sketch, not the
engine).

**What the research adds to the design.**
- Expect "easier to follow", which is what the complaint is about. Do not expect test scores from the pointer
  alone.
- Specific beats general: the dot goes to the exact part (the tip of the arrow, the term), never to a region
  because something in it was named.
- Fewer and surer. A wrong guess with a moving pointer is worse than a wrong ring. The guesser should prefer the
  place nearest where the finger already is (reading a formula, "b" is the b of that formula), and stay silent
  when unsure.
- Not at what is obvious. When the picture changes on the word, the change is the cue and the finger stays out.
- A dot, not a drawn hand or an arrow cursor: a hand covers what it points at and an arrow reads as a screen
  recording. What a hand gives (the Fiorella & Mayer result) is tried here through motion: it eases like an arm,
  settles, taps. Whether that is enough is for the user's eye.

## 6. A plan in three steps, each judged before the next

**Step 1: the existing pointers, drawn as the finger. No change to the language, no axiom bent.**
`[id]`, `{expr}`, pointing ahead and a `send`'s landing all become the one pointer: travel, land on the word,
hold, the gesture by kind. `indicate` stays the ring, for the one thing a sentence wants to stress: the circle
on the board is still a good tool. The guesser gets the "nearest to the finger" rule. Tests on a timed engine:
the pointer is on its target when the word starts; there is never more than one; it holds until the next
pointing or the sentence's end; along a link it follows the link's own line; a wrong-place case from a real
lesson now stays in the formula. Judged by the user on two or three of their own lessons replayed with the
voice on both engines, side by side.

Axioms: Identity, Structure and Zero are untouched (the pointer is not ink of the model, and it takes no
colour from any thing). Continuity gains: attention itself now moves by eased motion. Bounded focus keeps its
spirit: one place, for its sentence. Decodability: pointing is not in the readback today and needs nothing new.
"Claude never gives pixels" holds: the tutor names things; the engine owns the path, the speed and the gesture.

**Step 2: what a finger can say that `[id]` cannot. A small addition to the language; the markup is shown to
the user before it is built.** "From this to that" in one go (something like `[a->b]` on a word), a stretch of
a curve or an interval of an axis ("between here and here"), and a place on a scale where no thing stands
("somewhere around here"), given as values, never as pixels.

**Step 3: the tutor learns it has a finger. A habit and a worked example, not a rule.** Pointing costs nothing,
so point as you talk; and "this", "these two", "here" become good plain words *when the finger is on the
thing*. Today the prompt has to ask for names, because "first times first" points at nothing. Counted like
plain talk was: the share of sentences that point, and pointing words said with and without a pointer.

**Not proposed.** A hand or cursor picture. A dot that sits on the stage when the voice points at nothing. A
lint that scolds "this" without a pointer (it would be a rule; a habit and an example come first).

**What is not known.** Whether a moving dot at 188 words a minute is calm or busy: only the real voice and the
user's eye can say, and a still cannot. Whether leading the word works for a sentence's first words, whose
audio may not have arrived in time. Whether the hold fights the "arrives on its word" entrances of new things.

## Sources

- Li, Wang, Mayer & Liu (2019), Getting the point: which kinds of gestures by pedagogical agents improve
  multimedia learning? J. Educational Psychology 111(8). https://scinapse.io/papers/2953438396
- Li, Wang & Mayer (2023), How to guide learners' processing of multimedia lessons with pedagogical agents.
  https://eld.bl.uk/catalog/100175079339_0x000001
- Emhardt et al. (2022), What is my teacher talking about? J. Cognitive Psychology 34(7).
  https://research-portal.uu.nl/en/publications/what-is-my-teacher-talking-about-effects-of-displaying-the-teache/
- Wagner, Hirzle, Huckauf & Rukzio (2023), Exploring gesture and gaze proxies to communicate instructor's
  nonverbal cues in lecture videos, CHI EA. https://wgnrto.github.io/publication/wagner-2023-exploring-gesture-gaze
- Sauter, Wagner & Huckauf (2022), Distance between gaze and laser pointer predicts performance in video-based
  e-learning independent of the presence of an on-screen instructor, ETRA.
  https://www.uni-ulm.de/fileadmin/website_uni_ulm/iui.inst.100/1-hci/hci-paper/2022/sauter_DistanceBetweenGazeAndLaser_2022.pdf
- Yeo, Ledesma, Nathan, Alibali & Church (2017), Teachers' gestures and students' learning: sometimes "hands
  off" is better. https://pmc.ncbi.nlm.nih.gov/articles/PMC5655596
- Alibali et al. (2014), How teachers link ideas in mathematics instruction using speech and gesture.
  https://alibali.psych.wisc.edu/wp-content/uploads/sites/371/2018/02/AlibaliNathanWolfgramChurchJacobsMartinezKnuth2014.pdf
- Fiorella & Mayer (2016), Effects of observing the instructor draw diagrams on learning from multimedia
  messages. https://escholarship.org/uc/item/55v7s9t1 ; the authors' note:
  https://learningscientists.org/blog/2017/1/24-1
- de Koning, Tabbers, Rikers & Paas (2009), Towards a framework for attention cueing in instructional
  animations. https://link.springer.com/article/10.1007/s10648-009-9098-7
- Richter, Scheiter & Eitel (2016), Signaling text-picture relations in multimedia learning.
  https://psycharchives.org/handle/20.500.12034/2018 ; Alpizar, Adesope & Wong (2020), A meta-analysis of
  signaling principle in multimedia learning environments.
  https://rex.libraries.wsu.edu/esploro/outputs/journalArticle/A-meta-analysis-of-signaling-principle-in/99900601052901842
- Emhardt et al. (2023), a review of gaze displays, with Xie et al. (2021) summarised.
  https://link.springer.com/doi/10.1007/s10648-023-09731-7
- Clark (2003), Pointing and placing.
  https://www.taylorfrancis.com/chapters/edit/10.4324/9781410607744-14/pointing-placing-herbert-clark
- Esteve-Gibert & Prieto (2013). https://pubs.asha.org/doi/10.1044/1092-4388(2012/12-0049) ; Rusiewicz et al.
  (2013). https://sites.pitt.edu/~icl/publications/Rusiewicz%202013.pdf ; Levelt, Richardson & La Heij (1985).
  https://pure.mpg.de/pubman/item/item_64602_3/component/file_64788/Levelt_1985_pointing.pdf
- Gesture phases and the hold: https://escholarship.org/content/qt65t9872m/qt65t9872m.pdf
- Gutwin & Penner (2002), Improving interpretation of remote gestures with telepointer traces, CSCW.
  https://collablab.northwestern.edu/CollabolabDistro/nucmc/p49-gutwin.pdf
- tldraw, Redesigning lasers. https://tldraw.dev/blog/redesigning-lasers ; Drawboard's laser pointer.
  https://support.drawboard.com/hc/en-us/articles/10712217867791-Laser-Pointer
