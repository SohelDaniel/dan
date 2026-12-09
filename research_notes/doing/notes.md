# Does it teach? Doing, the wait, and what Dan carries

2026-12-09. Four questions put after the relations work: whether that work is an improvement and for whom;
whether an opening shown while the tutor thinks would teach anything or only feel fast; whether dropping raylib
would mean fewer outside packages; and why Dan is weak at step-by-step skills such as code. No code was
written for this note. Outside claims are search summaries.

## 1. The worry, measured by others

A tool can be liked for weeks and teach nothing. Three results say when.

- Bastani et al. (PNAS 2025), about a thousand pupils in maths: with a plain chat assistant, practice scores
  rose 48% and the later exam, taken without it, fell 17% against pupils who had no assistant. With an
  assistant told to hint and not to answer, practice rose 127% and the exam was the same as the control's.
  Feeling helped and being taught came apart completely.
- Kestin et al. (Scientific Reports 2025), 194 physics students, a crossover: a tutor built to give one step
  at a time and never the whole solution about doubled the learning gain of an active class, in less time.
- VanLehn (2011), a review of tutoring systems against no tutoring: systems that check the final answer,
  0.31; systems that follow each step, 0.76; human tutors, 0.79. Against ordinary teaching the step-based
  figure is smaller (about 0.6, Kulik and Fletcher 2016).

And for pictures in particular: Hundhausen, Douglas and Stasko (2002), 24 experiments on algorithm
visualisation: how the learner uses the visualisation matters more than what it shows. Watching a good
animation did not reliably beat no animation; answering, predicting, changing and building did.

## 2. Dan today, audited against that

Counted on this machine: 181 real answers and 184 messages typed by the learner.

- The learner's messages: a median of 8 words; 31 are "continue" or a single word; **13 hold any code or an
  equals sign**. The learner almost never hands in work.
- Answers to tap, at a part's end: 19 answers of 181. A learner's slider: 32. A last sentence that is a
  question: 99, and nothing checks what comes back but the tutor's next answer.
- Code on the stage: 23 answers. It is a picture of code: lines can be lit, nothing runs, nothing can be typed
  into it.
- A check of the learner's work is the model's, a whole answer later (a median 39 s to its first word), and
  of the end result. The engine, which could check at once, checks nothing of the learner's.

So for understanding an idea, Dan does what a good video does and a little more (a slider, a tap, a question
asked back). For a skill done in steps (writing a loop, tracing one, solving for x, carrying a proof) it is
answer-based at best, on the wrong side of the 0.31 to 0.76 gap, and for code it has no way to see a step at
all. That is the whole of why it is weak there: not the pictures, the missing hands.

## 3. An opening while the tutor thinks: for show or for use

As a faster first picture, for show. It shortens what the wait feels like and teaches nothing by itself.

There is one form of it that the evidence supports: the opening is a question the learner answers first. A
guess made before being told improves what is kept, also when the guess is wrong (Richland, Kornell and Kao
2009; Kornell, Hays and Bjork 2009), most clearly for the very thing guessed at. The thirty seconds of
thinking are then the learner's as well as the tutor's. Built any other way it is decoration, and the audit
above says decoration is not what is missing.

## 4. What Dan carries, and what dropping raylib would change

The installed app, measured: 171 MB. Node 117 MB (the server and the formula typesetter). Python 39 MB.
Everything else about 15 MB. **The engine, with raylib inside it, is 3.5 MB**, and links against nothing but
the system's own libraries.

raylib is compiled into the engine: nobody installs it, nothing of it is fetched, it is not a second runtime.
What it does in the engine: the window (29 calls), sound out (6), the font atlas (6), drawing (118). Dropping
it means writing the window, input and sound for the Mac and for Windows ourselves, which is the code that
has bitten hardest so far, to remove 1 to 2 MB that no user sees. What would be gained is control over
upstream faults (one cost a release), and a way off OpenGL if Apple ever removes it.

Python is the comparison that holds, and it is not finished: the engine works most numbers out by itself since
the value kernel, but Python is still in the Mac app for what carries state from step to step (a walk, a
sort), and Windows has none. One more form in the engine for a step with state would let it go: 39 MB less,
no sandbox, the two systems the same. Node is the largest piece by far; replacing it is a rewrite of the
server and is not proposed.

## 5. A view: what to build so that it teaches

In order, each checked by the engine and none holding the lesson up (Continue stays where it is):

1. **A goal on the learner's own slider**, ticked by the stage when reached (designed already).
2. **The next step is the learner's.** The tutor stops before a step and the learner gives it: a number, the
   next value of a variable, the next line of a derivation as an expression. The engine already works out
   what the scene states, so it can say right or wrong at once, with no model in between; the tutor is called
   only for a hint when it is wrong. This is the step-based loop.
3. **For code: predict, then order, then write.** The stage runs a trace it has computed and stops to ask
   what a variable holds next (the engine knows). Then lines to put in order. Writing and running the
   learner's own code is last: it needs a safe place to run it.
4. **Coming back.** A finished lesson returns after some days with its one question, answered before anything
   is shown.

What to hold it to: not how a lesson feels, but a question answered a day later without help, the way the
studies above measured.

## 6. One engine that draws, speaks and holds the interface

The idea put: drop raylib for an engine of our own that has the interface, the renderer and the voice inside
it, so that the model only writes and the engine does everything else. Held to its own premise: only if it is
more reliable, keeps the axioms, and the learner learns more.

**What is already so.** The model only writes. The engine lays out, draws and times everything, and plays the
voice. The voice itself is a recording asked of a cloud service for each sentence. The interface is a page in
a web view, served by a Node program (1,200 lines of server, 5,800 with its modules, a page of 1,500).

**The three parts, one by one.**

- *A voice made on the computer.* Worth a trial. Small open voices now run faster than real time on a laptop
  (Kokoro, 82 million parameters, Apache 2.0; its makers' and users' figures on Apple chips run from 11 to 79
  times real time; about 1.5 times on a plain processor in one outside benchmark). What it would give: no
  voice key to fetch and paste (a set-up step gone, and no silent Dan for whoever skipped it), no network in
  the middle of a lesson, no price a sentence, and words said at once, which matters when a learner's step is
  to be answered at once. What is not known: how it sounds beside the present voice (an ear decides); whether
  it gives the time of each word, which the engine needs to bring a thing in on its word; its size in the
  app; its speed on an ordinary Windows laptop.
- *The interface drawn by the engine.* Not proposed. It would remove Node (117 of the app's 171 MB) and leave
  one program. It means writing the server and the page again, and typing: paste, dictation, another
  alphabet are what a web view gives for nothing and what an engine-drawn box does not. Nothing in it helps
  a learner learn.
- *Drawing without raylib.* Later, for sharpness (the relations note, section 8). No gain in learning.

**What the idea leaves out, and what would change the most.** An engine that draws and speaks is still a thing
to watch. The third job is the one only the engine can do at once and without error: check what the learner
does (section 5). The model writes; the engine draws, speaks and checks.

**Order.** The learner's step, checked by the engine. A trial of a voice made on the computer, ears first.
Python out of the app. A drawing layer of our own. The window, the interface and Node last, or never.

## 7. An explainer, not a drill: where an explanation loses the learner

**The purpose, restated.** Dan is opened the way a video is: for an idea that has not landed. Practice is done
elsewhere, on a course's own problems. A question put in front of the learner in the middle of that is skipped:
of 184 learner messages 31 are "continue" or one word, and Continue is what is pressed when a part ends on a
question. So section 5's first proposal, a step that is the learner's, is withdrawn as the next thing to build;
at most it is something a learner asks for. The studies of section 1 compare a skill practised with a tool and
without one. For somebody who practises elsewhere, what Dan must not fail at is the explanation itself.

**Where it fails: the step from the picture to the formula.** Counted over the 181 kept answers
(`measure/formula-steps.py`; "a formula" is a `tex` mark: 112 answers have one):

| | answers of 112 |
|---|---|
| a part of a formula shares its name, so its colour, with a thing or kind in the picture | 38 |
| a sentence points inside a formula | 16 |
| a note (a brace, a label) hangs on a part of a formula | 23 |
| four or more formula steps in one answer | 37 |

Of 357 formula steps 216 replace what stood and none adds a line under it. Once formulas begin there are a
median three sentences to a step.

**One real lesson read line by line** (a limit theorem in probability, two parts). Part one is pictures only
and clear. Part two brings three new quantities in four sentences. Each formula line replaces the one before,
so the worked numbers are gone when the general letters arrive. The quantities are named in everyday words
only (the plain-talk habit doing its job) and are never joined to the letters a course writes them with. The
curve's own formula and its parameters are never on the stage. The one idea the picture rests on, that a bar's
area and not its height is the chance, is said once in passing.

**What others found** (search summaries). Mayer: people learn more when the names and characteristics of the
main concepts come first (pre-training: 5 of 5 tests, median d 0.85 in one listing), when a lesson comes in
pieces at the learner's pace (segmenting: 0.76 to 0.79), and when what matters is marked (signaling: 26 of 28
tests, 0.70 in one overview). Ainsworth: finding a thing in one representation is easy, linking it across two
is the hard part and a skill of its own, and learners often do not do it unaided; linking done wholly for the
learner can leave them passive. No study found tests colour for an equation beside its graph.

**A view, nothing built.** All four keep the lesson a video: nothing asks the learner anything.

1. *A symbol wears its thing's colour.* The engine has it (a formula's part named after a kind in the picture
   takes that kind's colour; a hover on one lights the other). The tutor does it in a third of formula
   lessons. A habit and a toolbox move, measured on the formula lessons regenerated.
2. *What the lesson leans on stays in sight.* A definition the formula uses stands small on the stage before
   the formula does, in the course's letters with what each letter is; a plain word and its letter are joined
   once ("the middle, which a course writes μ").
3. *A formula grows.* The worked line stays above the general one. (A line added under a formula is a patch
   that waits: the axiom audit's D10.)
4. *Pace is the learner's own.* A line in the learner's note ("stop after each new equation until I press
   play") kept by the stage's own pause; never a question. What differs between learners belongs in that note;
   1 to 3 are for everyone.

**The voice.** Section 6's trial is no longer proposed as a way to the voice. How fast a voice made on the
computer is on an older laptop is not known, and the sound of the voice is part of the teaching. At most it is
what a learner hears who gave no key, where today there is silence.

**Order, in place of section 6's.** The moment a formula arrives. Python out of the app. A drawing layer of
our own last. No learner's step unless asked for.

## Sources

- Bastani et al. Generative AI without guardrails can harm learning. PNAS 2025.
  https://papers.ssrn.com/abstract=4895486 (summary)
- Kestin et al. AI tutoring outperforms in-class active learning. Scientific Reports 2025.
  https://pmc.ncbi.nlm.nih.gov/articles/PMC12179260/ (summary)
- VanLehn. The relative effectiveness of human tutoring, intelligent tutoring systems, and other tutoring
  systems. Educational Psychologist 2011. https://eric.ed.gov/?id=EJ946764 (summary)
- Hundhausen, Douglas, Stasko. A meta-study of algorithm visualization effectiveness. JVLC 2002. (summary)
- Richland, Kornell, Kao. The pretesting effect. 2009.
  https://learninglab.uchicago.edu/Pre-Testing_files/RichlandKornellKao.pdf (summary)
- Margulieux, Morrison, Decker. Reducing withdrawal and failure rates in introductory programming with
  subgoal labeled worked examples. 2020. https://stemeducationjournal.springeropen.com/articles/10.1186/s40594-020-00222-7
  (summary: labelled worked examples, and examples together with practice, beat either alone)
- Kokoro-82M: weights under Apache 2.0; speed figures from its Core ML and MLX ports and one outside
  benchmark. https://huggingface.co/mattmireles/kokoro-coreml ; https://github.com/gabrimatic/kokoro-mlx
  (summaries; self-reported; nothing found on word times)
- Mayer. Multimedia Learning; Mayer and Pilegard, Principles for managing essential processing (segmenting,
  pre-training, modality), Cambridge Handbook of Multimedia Learning.
  https://www.cambridge.org/core/books/cambridge-handbook-of-multimedia-learning/principles-for-managing-essential-processing-in-multimedia-learning-segmenting-pretraining-and-modality-principles/4110A2275F6DCD02DAB1F8B37BA7E5CE
  (summaries; the figures differ between editions)
- Mayer. Research-based principles for designing multimedia instruction.
  https://www.unh.edu/teaching-learning-resource-hub/sites/default/files/media/2023-06/itow-research-based-principles-for-designing-multimedia-instruction-mayer.pdf
  (summary)
- Ainsworth. The functions of multiple representations (1999); DeFT (2006).
  https://nottingham-repository.worktribe.com/OutputFile/1472944 (summary)
