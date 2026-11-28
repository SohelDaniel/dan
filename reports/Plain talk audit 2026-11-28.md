# The lesson is a puzzle now, but it does not talk like a person (2026-11-28)

The user tried the app for a day. "It was better", and two things: the line to type on was laggy, and the lesson,
though built as a puzzle, never said in simple words what the one question was; it was "extremely formal" and
"didn't talk like a normal person". It should "always simplify things" and then "make layers of abstraction on
that simple thing". They asked for research, an audit, and a view. The lag was a defect and is fixed (last
section). When this was written nothing about the teaching had been changed: it is what was found and what to
try. The user said yes the same day; what was built and how the numbers moved is in section 6.

Claims are marked **checked** (the abstract or text was read today), **secondary** (a summary of it), **memory**.

## 1. What the lesson did (a real chat: a lesson on least squares)

A five-part plan, four parts played: 43 `Say` lines, 59 sentences, 1,160 words. Compared with the narration of
3Blue1Brown's Bayes lesson (117 sentences, 2,650 words; the timed transcript from the author's captions repository),
counted the same way (`tools/eval/talk.mjs`, added for this; a spoken value such as a number read off the stage is
not counted as algebra):

| | the tutor, least squares | the video, Bayes |
|---|---|---|
| sentences that read symbols or an equation aloud | 21 of 59 (**36%**) | 1 of 117 (**1%**) |
| the first one | sentence **2**, after 17 words | sentence **77**, after 1,797 words |
| "you", "we", "I" per 100 words | 1.6 | 4.1 |
| contractions per 100 words | 1.3 | 2.4 |
| sentences that are questions | 2 (3%) | 9 (8%) |
| technical words brought in | 16 in 1,160 words | 8 in 2,650 words |
| pictures | 4 in 4 parts (a plot, a bowl in 3D, vectors and a plane in 3D, cells of digits) | 2, the second announced as the first made continuous |
| words a sentence | 19.7 | 22.6 |

The sentences are not long. What makes it formal is what they are made of: the second sentence of the lesson
states a line as an equation in three letters, the third lists three equations, and from there nearly every
other sentence reads algebra. The sixteen technical words, in order: unknowns, matrix, pivot, quadratic form, coordinate,
vector, column, weighted sum, dot product, transpose, system, elimination, back substitution, condition number,
rounding, QR.

What the learner asked the user now asks of the tutor, checked against the 59 sentences:

- **The one question, said plainly as the question of the whole lesson: never.** The map holds it, in formal
  words (measurements, unknowns, "how do I compute it"), and the tutor never says it. The opening line is a good
  puzzle in plain words, but nothing says "everything from here is to answer this".
- **The plan: never.** No sentence says there are parts, how many, or what they are. The app shows them as a row
  above the stage; in the 720-point tile the window manager gave the app, each part showed as two letters.
- **The name the learner asked about: sentence 58 of 59.** They asked for least squares by name; the name is
  first said at the end of part four. ("Names after use" was taken further than the video takes
  it: the video names its theorem in its first sentence, then holds back the *parts'* names.)
- **The simplest version first: no.** The lesson starts at a line through three points, with two unknowns. The
  simplest whole case of the same idea is one number measured three times, whose best guess is the average, with
  no symbol needed. By part three the lesson is in three dimensions, projecting a vector onto a plane.

What it did do, as the method asks: a puzzle first, a guess after part one, every part ended by placing its
piece and naming what is missing, and the map was kept.

## 2. Why it talks like that (causes in what we built)

1. **We reward reading algebra aloud.** Since 2026-11-17 a formula read aloud is written by the voice, term by
   term, and the prompt asks for it ("read in the order it stands by the symbols and numbers in it"). That was
   built to stop the voice talking about a formula nobody could find. Its side effect: the surest way to keep
   words and stage together is to read every formula, and the tutor does.
2. **The sample map in the prompt is formal**, and it was copied in spirit: "I know how likely the evidence is
   if the claim holds" there, measurements and unknowns here.
3. **The learner profile is written in symbols** (pivots, LDLᵀ, xᵀAx as a height), and the prompt says to build
   on what they own. The tutor made the profile's words the vocabulary of the lesson: one sentence of part two
   runs through a quadratic form, its matrix, its pivots and what positive pivots imply, in a single breath.
4. **`level: some` has no register.** The prompt says `new`: "concrete before symbols, plain words", and
   `expert`: straight to the key step. Every one of these lessons was planned at `some`, which says nothing.
5. **"Names after use" has no exception** for the name the learner brought.
6. **Nothing asks the tutor to say the frame out loud**: the question as the lesson's question, the number of
   steps, "remember what we are after".
7. **"One picture" allows a stated bridge**, and the tutor bridged three times in four parts.

## 3. What the research says

| the user's point | evidence | reading |
|---|---|---|
| Talk like a person | A conversational style ("you", "I", direct address) against a formal one: retention d = 0.30 (30 studies), transfer d = 0.54 (25 studies), 3,312 learners; weaker in sessions over 35 minutes (Ginns, Martin & Marsh 2013, **checked** from the abstract). | The effect is real and larger for transfer, which is understanding. It is a property of the words, cheap to change. |
| Words before symbols | High-school students solved simple algebra problems better as stories or in words than as the matching equations, and experienced teachers predicted the opposite: the "expert blind spot" (Koedinger & Nathan 2004, **checked** from summaries of the paper). For harder problems with the unknown in two places, symbols won (Koedinger, Alibali & Nathan 2008, **secondary**). | Symbols are the harder form for a newcomer and the easier one once the idea is owned: so they come second, not never. |
| Formal first is the default, and a mistake | The "formalisms first" view (symbols must be mastered before use) is widespread in curricula and causes serious problems; the alternative is progressive formalization (Nathan 2012, **checked** from the abstract; its supporting studies were not read). | This names what the tutor did. |
| Long spoken strings are lost | Speech is transient: long or complex statements are gone before they are processed, and the advantage of saying things aloud beside a picture reverses for long text (Leahy & Sweller 2011 and a 2016 follow-up, **checked** from abstracts). | An equation read aloud is the worst case: long, dense, and gone. Written on the stage it stays. So the stage should carry the algebra and the voice should say what it means. |
| Technical words cost, even explained | Jargon made text harder to process and lowered readers' sense that they could understand it, and adding definitions did not help (Shulman et al. 2020, N = 650, **checked** from the abstract and press coverage; about science news for adults, not lessons). | Sixteen technical words in six minutes has a cost a gloss does not repay. Fewer, later, and as labels for things already understood. |
| Simplify, then layers | Start with the simplest version of the whole task that still represents it, then add one condition at a time: Reigeluth's simplifying conditions method (**secondary**: summaries of the 1999 chapter). Concreteness fading: a concrete case made gradually abstract (Fyfe et al. 2014, checked 2026-11-27). | This is the user's "layers of abstraction", with a name and a method. The simplest whole case of least squares is the average. |
| Say the question and the plan | Cues to a lesson's organisation: retention g = 0.53, transfer 0.33 (Schneider et al. 2018, secondary, from the earlier report). | Telling the learner the frame is itself one of the better-supported things to do. |

One thing not found: Grant Sanderson's lecture "Math's pedagogical curse" (JMM 2023) is about this exact problem,
but only its title and one-line descriptions were retrieved, so nothing is claimed from it.

## 4. What to try (none of it done; habits and an example, never strict rules)

1. **Say the frame out loud, in the first breath.** "Least squares answers one plain question: when your
   numbers can't all be right, what is the best single answer? Everything from here is to answer that, in four
   steps." Each later part opens by saying the question again in a clause. The question on the stage and in the
   map is written the way a person would ask it.
2. **Words first; the stage carries the algebra.** In a lesson's first part nothing is read as symbols: a real
   situation, real numbers, plain words. A symbol arrives as a short name for something already said and seen
   ("call that number d"). The voice says what an equation means or does and points at it; it reads aloud at
   most the one line that matters. The engine's writing-on-the-word stays for that one line.
3. **A ladder, not a list.** Plan the parts as the same problem getting one step harder each time, starting
   from the simplest whole case, and say the step ("that was the easy version; now one thing changes"). The map
   records, for each part, the one thing that is new.
4. **A register for every level**, not only `new`: you and we, contractions, short everyday words; a technical
   word comes after its idea, as a label, a couple a part; what the learner owns is a bridge said in a clause,
   not the vocabulary of the explanation.
5. **The name they asked about is said at once**, with what it is for. The names of its parts still wait.
6. **One picture for the whole lesson**, chosen so the last part can still be drawn in it; one bridge at most,
   and planned from the start.
7. **Show the frame in the app**: the question in full above the stage, and the parts as numbered steps with
   the current one written out, at every window width.

And a way to tell whether it worked, since "formal" turned out to be countable: the numbers of the table in
section 1, computed for every answer (a `talk:` report beside the layout score), on a handful of topic
questions before and after. A first bar to argue about: equations read aloud in under 15% of sentences and
none in part one, at least three "you" or "we" per 100 words, at most three new technical words a part, the
question said in the first two sentences. The user's ear decides; the numbers only say which way it moved.

## 5. The lag (fixed)

The app's main thread slept between frames of the stage, and a web view needs that thread for every key and every
repaint. Measured with a self-test added for it: a round trip from the page to the window's code and back took
62 ms (worst 96). The pause between frames is now spent serving the window; the same round trip takes 1 ms
(worst 8 on the installed app). Typing in the real window is still the user's to confirm.

## 6. Built the same day, and what moved

Items 1 to 5 and 7 of section 4 went into the prompt as habits with reasons ("The map", "Talk like a person"),
with one worked example (`chat/examples/lesson.dan`) and the frame shown in the app; item 6 (one picture) was
already asked for and is unchanged. The same question, regenerated with the same learner profile, four parts,
counted by the same tool:

| | before | after | the video |
|---|---|---|---|
| sentences that read symbols or an equation aloud | 36% | **10%** (part one 0%, part four 22%) | 1% |
| the first one | sentence 2 | sentence 29 | sentence 77 |
| "you", "we", "I" per 100 words | 1.6 | 2.9 | 4.1 |
| contractions per 100 words | 1.3 | 2.7 | 2.4 |

One lesson and one run, so the direction is clear and the size is not. Against the bar proposed in section 4:
under 15% overall and none in part one are met; three "you" or "we" per 100 words is just missed; the last
part is still heavy, with several names arriving in one step. Not built on purpose: any rule that counts an
answer and sends the count back to the tutor.

## Sources

- Ginns, Martin & Marsh (2013), Educational Psychology Review 25:
  https://researchers.westernsydney.edu.au/en/publications/designing-instructional-text-in-a-conversational-style-a-meta-ana/
- Koedinger & Nathan (2004), Journal of the Learning Sciences 13:
  https://website.education.wisc.edu/~mnathan/Publications_files/2004_Koedinger%26Nathan_JLS_Story.pdf ;
  the 2008 follow-up: https://website.education.wisc.edu/~mnathan/Publications_files/2008_Koedinger_CogSci_SymAdv.pdf
- Nathan (2012), Educational Psychologist 47: https://informahealthcare.com/doi/full/10.1080/00461520.2012.667063
- Leahy & Sweller (2011), Applied Cognitive Psychology 25, and the 2016 follow-up: https://doi.org/10.1007/s11251-015-9362-9
- Shulman, Dixon, Bullock & Colón Amill (2020), Journal of Language and Social Psychology:
  https://news.osu.edu/the-use-of-jargon-kills-peoples-interest-in-science-politics/
- Reigeluth's simplifying conditions method: https://idtheory.sitehost.iu.edu/chapter_18_summary.html ,
  https://edutechwiki.unige.ch/en/Elaboration_theory
- Sanderson, "Math's pedagogical curse" (not read): https://www.3blue1brown.com/lessons/pedagogical-curse
- The video's timed transcript: the `3b1b/captions` repository, `2019/bayes-theorem/english/sentence_timings.json`
- Earlier: `reports/Teaching method audit 2026-11-27.md`
