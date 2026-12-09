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
