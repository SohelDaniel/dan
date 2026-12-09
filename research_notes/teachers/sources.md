# Reading notes: who explains best on video, and what works

Written by a research agent on 2026-12-09 from web searches. Each claim is marked OPENED (the page was read) or SUMMARY (a search result only). Nothing here was checked a second time: `notes.md` beside this file says what was made of it.


Method notes. Reddit pages cannot be fetched (WebFetch refuses reddit.com) and the search tool returned
no Reddit threads. So "who learners name" rests on blog/aggregator lists, one Reddit-aggregator page seen as a
search summary, and Physics Forums / LessWrong / WGU thread snippets. Every claim is tagged
[OPENED] (page fetched and read), [SUMMARY] (search-result summary only), [KNOWLEDGE] (my prior knowledge, not checked now).
Video titles/channels below were verified with YouTube's oEmbed endpoint [OPENED]. Lengths were NOT machine-verified
(YouTube pages gave no duration to the fetcher): lengths are marked "~" and come from memory unless stated.
Captions: could not be checked; left blank.

## 1. WHO (per subject)

| Subject | Names that recur | Evidence quality |
|---|---|---|
| Calculus | Professor Leonard (long, every step), 3Blue1Brown (Essence of Calculus, intuition), Khan Academy, PatrickJMT (single problems), Organic Chemistry Tutor (math too) | [SUMMARY] WGU_CompSci Reddit comment snippet via search; gummysearch aggregator (fetch failed, 500); list blogs |
| Linear algebra | 3Blue1Brown (Essence of Linear Algebra), Gilbert Strang MIT OCW, Dr Bazett | [SUMMARY] LessWrong comment (opened via search snippet only): 3b1b best as a companion, Strang as the main course |
| Statistics / probability / ML | StatQuest (Josh Starmer), 3Blue1Brown (Bayes, CLT, neural nets), Khan Academy, Brandon Foltz | [SUMMARY] blog roundups (Statology, Analytics Vidhya, KDnuggets); a Reddit user quoted in a summary: "one of the main channels I used" |
| Physics | Veritasium, MinutePhysics, Physics Girl, Physics Explained, Flipping Physics (exam-oriented), Michel van Biezen; Walter Lewin / MIT 8.01 [KNOWLEDGE] | [SUMMARY] blog lists + a Physics Forums thread (agreement that several are good, no single best) |
| CS / algorithms / architecture | Abdul Bari (algorithms), Ben Eater (architecture, from gates up), Computerphile, CS50, MIT OCW 6.006, mycodeschool | [SUMMARY] blog lists; Ben Eater called "best low-level computing education on YouTube" in one list |
| Chemistry | The Organic Chemistry Tutor, Professor Dave Explains, Crash Course Chemistry, Khan Academy, Leah4sci (orgo) | [SUMMARY] lists only |
| Biology | Khan Academy, Crash Course Biology, Osmosis, Amoeba Sisters [KNOWLEDGE], Ninja Nerd [KNOWLEDGE], Professor Dave | [SUMMARY] lists only |
| Economics | Khan Academy (micro/macro), Crash Course Economics, Marginal Revolution University [KNOWLEDGE] | [SUMMARY] one university resource PDF; weak |

Honest limit: nothing here is a poll of learners. The strongest "learners say" evidence is thin: a few forum
snippets. Treat the rankings as popularity-plus-curation, not consensus.

## 2. WHY: techniques credited (per teacher)

Caveat: learner-voiced "why" evidence is thin in what could be retrieved. Where it is the teacher's own account or a
secondary description, it says so.

### 3Blue1Brown (Grant Sanderson)
- Starts from a motivating example/question, only then the general abstraction; says textbooks do the reverse. [OPENED: Dropbox profile via fetch]
- Keeps notation minimal; wants the idea grasped visually before symbols; explains only the notation the graphics need. [OPENED: Dropbox profile]
- Picture poses a mystery, the narration answers it; each video has one substantive point at an approachable level. [OPENED: Dropbox profile]
- Fourier video: begins with "a complex wave is simple waves added", then wraps the wave around a circle to expose components. [OPENED: Dropbox profile]
- Designs for the learner finding the answer themselves (works hard problems so viewers can find the solution), calls the key insight a "climax"; gives shapes/pi "characters". [OPENED: Stanford Daily 2020]
- A student describes the videos as dense: viewers "pause and ponder". [OPENED: Stanford Daily] Sanderson himself says they are supplements, not replacements for courses. [OPENED: Dropbox]
- Learner views: Reddit/WGU and LessWrong snippets say use 3b1b as intuition companion to a course (Strang) not the first/only resource. [SUMMARY]
- Gap: no study of learning outcomes found.

### StatQuest (Josh Starmer)
- Strips terminology, uses pictures; each ML technique presented as combination of small simple steps; "Step-by-Step" in titles; one consistent visual style since 2016. [SUMMARY: course descriptions/podcast pages in search results]
- Production is simple slides (Keynote), i.e. content over polish. [SUMMARY: 2026 Posit talk listing]
- Humour/songs/"BAM" as tone. [SUMMARY]
- Gap: could not open interview pages (403); no first-hand transcript read.

### Professor Leonard (calculus)
- Long (often ~1 hour) full-lecture format; commenters: "makes things so simple and intuitive"; a drawback is length. [SUMMARY: Reddit WGU_CompSci comment snippet and aggregator]
- Style details (writes everything at the board, works every example start to finish) are [KNOWLEDGE], not verified now. No source found tying specific technique.

### Khan Academy / Sal Khan (and Khan-style tablet)
- Guo et al.: Khan-style tablet drawing tutorials held students 1.5x-2x as long as slides/code; 40% of sessions followed by a problem attempt vs 31%. Authors credit motion/continuous visual flow, handwriting, extemporaneous speech. [OPENED: paper PDF text]
- Counter-evidence: Muller (Veritasium) says clear expository videos can leave misconceptions intact (see section 4). [SUMMARY]

### Veritasium (Derek Muller)
- Builds the video around the common misconception first (interviews people, shows wrong answers), then resolves it; thesis from his 2008 PhD. [SUMMARY, + Muller's own video verified to exist]

### Ben Eater (computer architecture)
- Described as best low-level computing education on YouTube: builds the thing from gates/breadboard, so every abstraction is shown being made. [SUMMARY: blog list]. Specific habits (unscripted, slow, wires visible) [KNOWLEDGE].

### Abdul Bari (algorithms)
- Named repeatedly for algorithm tutorials. [SUMMARY] Technique (hand-traces a worked array on a whiteboard step by step, then states complexity) [KNOWLEDGE].

### Crash Course / Organic Chemistry Tutor / Professor Dave / Khan (chem, bio, econ)
- Only list-level evidence: Organic Chemistry Tutor = quick step-by-step help, many worked problems; Crash Course = fast, broad, animated, host-driven. [SUMMARY]. Technique specifics [KNOWLEDGE].

## 3. VIDEOS (titles and channels verified by YouTube oEmbed [OPENED]; lengths are approximate)

Length column: "~N" = from memory or a search summary, NOT checked on the page (YouTube pages returned no duration to the fetcher).
Where a search summary gave a figure it is marked (s). Captions: not checked for any; column left blank.

| # | Subject | Concept | Title (verified) | Channel | ~min | URL | Manual captions |
|---|---|---|---|---|---|---|---|
| 1 | Statistics | Central limit theorem | But what is the Central Limit Theorem? | 3Blue1Brown | ~31 (long; over range) | https://www.youtube.com/watch?v=zeJD6dqJ5lo | |
| 2 | Statistics | Central limit theorem | The Central Limit Theorem, Clearly Explained!!! | StatQuest with Josh Starmer | ~8 | https://www.youtube.com/watch?v=YAlJCEDH2uY | |
| 3 | Linear algebra | Eigenvectors | Eigenvectors and eigenvalues (Essence of linear algebra, ch. 14) | 3Blue1Brown | 17 (s; one source says 15) | https://www.youtube.com/watch?v=PFDu9oVAE-g | |
| 4 | Calculus | Derivative | Derivative formulas through geometry (Essence of calculus ch. 3) | 3Blue1Brown | ~18 | https://www.youtube.com/watch?v=S0_qX4VJhMQ | |
| 5 | Probability | Bayes' theorem | Bayes theorem, the geometry of changing beliefs | 3Blue1Brown | ~15 (s) | https://www.youtube.com/watch?v=HZGCoVF3YvM | |
| 6 | Probability | Bayes' theorem | Bayes' Theorem, Clearly Explained!!!! | StatQuest | ~15 | https://www.youtube.com/watch?v=9wCnvr7Xw4E | |
| 7 | ML | Gradient descent | Gradient descent, how neural networks learn (DL ch. 2) | 3Blue1Brown | ~21 | https://www.youtube.com/watch?v=IHZwWFHWa-w | |
| 8 | ML | Gradient descent | Gradient Descent, Step-by-Step | StatQuest | ~23 | https://www.youtube.com/watch?v=sDv4f4s2SB8 | |
| 9 | ML | Backpropagation | Backpropagation, intuitively (DL ch. 3) | 3Blue1Brown | ~13 | https://www.youtube.com/watch?v=Ilg3gGewQ5U | |
| 10 | Signals / math | Fourier transform | But what is the Fourier Transform? A visual introduction. | 3Blue1Brown | ~20 | https://www.youtube.com/watch?v=spUNpyF58BY | |
| 11 | Info theory | Entropy | Entropy (for data science) Clearly Explained!!! | StatQuest | ~16 | https://www.youtube.com/watch?v=YtebGVx-Fxw | |
| 12 | Physics | Entropy | The Most Misunderstood Concept in Physics | Veritasium | ~30 (long) | https://www.youtube.com/watch?v=DxL2HoqLbyA | |
| 13 | Physics | Gravity misconceptions | What Everyone Gets Wrong About Gravity | Veritasium | ? (not known) | https://www.youtube.com/watch?v=XRr1kaXKBsU | |
| 14 | CS | Quicksort | 2.8.1 QuickSort Algorithm | Abdul Bari | ~13 | https://www.youtube.com/watch?v=7h1s2SojIRw | |
| 15 | Architecture | Two's complement | Twos complement: Negative numbers in binary | Ben Eater | ~11 | https://www.youtube.com/watch?v=4qH4unVtJkE | |
| 16 | Architecture | Two's complement | Binary: Plusses & Minuses (Why We Use Two's Complement) | Computerphile | ~9 | https://www.youtube.com/watch?v=lKTsv6iVxV4 | |
| 17 | Chemistry | SN2 | SN2 Reaction Mechanisms | The Organic Chemistry Tutor | 23 (s, Class Central) | https://www.youtube.com/watch?v=k_spZVJtzFE | |
| 18 | Chemistry | Equilibrium | Equilibrium: Crash Course Chemistry #28 | CrashCourse | ~10 | https://www.youtube.com/watch?v=g5wNg_dKsYY | |
| 19 | Biology | DNA replication | DNA Structure and Replication: Crash Course Biology #10 | CrashCourse | ~13 | https://www.youtube.com/watch?v=8kK2zwjRV0M | |
| 20 | Biology | Action potential | Electrotonic and Action Potentials | Khan Academy | 18:53 or 10:18 (s; two listings disagree) | https://www.youtube.com/watch?v=gkQtRec2464 | |
| 21 | Economics | Supply and demand | Supply and Demand: Crash Course Economics #4 | CrashCourse | ~9 | https://www.youtube.com/watch?v=g9aDizJpd_s | |
| 22 | Calculus | Limits (full lecture) | Calculus 1 Lecture 1.1: An Introduction to Limits | Professor Leonard | ~hour (over range; shown as the long-form example) | https://www.youtube.com/watch?v=54_XRjHhZzI | |
| 23 | Pedagogy | Why videos fail | Khan Academy and the Effectiveness of Science Videos | Veritasium | ~8 | https://www.youtube.com/watch?v=eVtCO84MDj8 | |

Verification caveat: titles and channels are confirmed; whether a video is currently playable, its true length, and captions
are not. Pick lengths from the pages before use. Rows 1, 12, 22 are outside the 8-25 minute window.
A guessed ID (Abdul Bari binary search) returned 404 and was dropped. No Khan/PatrickJMT/MRU econ video was verified.

## 4. EVIDENCE: what makes instructional video work

| Source | Finding | Status |
|---|---|---|
| Guo, Kim & Rubin (2014), "How Video Production Affects Student Engagement: An Empirical Study of MOOC Videos", ACM Learning@Scale. https://doi.org/10.1145/2556325.2566239 (PDF: https://www.cs.rochester.edu/hci/pubs/pdfs/edX-MOOC-video-production-and-engagement_LAS-2014.pdf) | 6.9M watch sessions, 4 edX courses. Median engagement is at most 6 min regardless of length, so segment under 6 min. Khan-style tablet tutorials held viewers 1.5-2x as long; 40% of sessions followed by a problem attempt vs 31%. Speakers who talked fast with enthusiasm engaged more. Planned-for-online lectures beat chopped classroom lectures (55% vs 41% attempts). Informal setting not worse than studio. CAVEAT: the measure is engagement (watch time, attempts), not learning. | OPENED (full text) |
| Mayer (2021 meta-analysis, as tabulated in Mayer 2023 chapter "Research-Based Principles for Designing Multimedia Instruction", APA Division 2). https://www.unh.edu/teaching-learning-resource-hub/sites/default/files/media/2023-06/itow-research-based-principles-for-designing-multimedia-instruction-mayer.pdf | Median d (positive tests): coherence 0.86 (18/19); signaling 0.70 (26/28; visual signalling e.g. arrows, spotlighting, pointing 0.71); redundancy (adding on-screen text to narrated graphics) 0.10 favouring no text (8/12), may reverse for slow pace; spatial contiguity 0.82 (9/9); temporal contiguity (words with matching graphics) 1.31 (8/8); segmenting 0.67 (7/7); pre-training (names/characteristics first) 0.78 (10/10), weaker for experts; modality (spoken not printed) 1.00 (18/19); multimedia (words + pictures) 1.35. Example: lightning narration cut into 16 ten-second learner-paced segments improved transfer. | OPENED (PDF text) |
| Fiorella, Stull, Kuhlmann & Mayer (2019/2020), "Fostering generative learning from video lessons: Benefits of instructor-generated drawings and learner-generated explanations", J. Educational Psychology 111/112. https://escholarship.org/uc/item/55v7s9t1 | Dynamic (instructor draws as speaks) beat static drawings, d = .54 in experiment 1; explaining afterwards helped most after dynamic drawing (transfer ds > 1.0 vs < .5). | SUMMARY (search snippet) |
| Noetel et al. (2021), "Video improves learning in higher education: a systematic review", Review of Educational Research 91(2):204-236. https://www.eurekalert.org/news-releases/547382 | 105 RCTs, 7,776 students; video replacing teaching g = 0.28; adding video to teaching g = 0.80; better for skills than knowledge. A 2024 preprint disputes the skills/knowledge split. | SUMMARY |
| Muller, Bewes, Sharma & Reimann (2008), "Saying the wrong thing: improving learning with multimedia by including misconceptions", J. Computer Assisted Learning 24(2) [citation from memory, KNOWLEDGE]; Muller's video above | Physics videos that included the common misconception and refuted it gave more learning than clear exposition alone, though students rated the clear versions as better/clearer. Mechanism offered: more mental effort. Refutation-text meta-analysis (2021): g = 0.41. | SUMMARY (+KNOWLEDGE for citation) |
| Deslauriers et al. (2019), PNAS 116(39):19251, "Measuring actual learning versus feeling of learning in response to being actively engaged in the classroom". https://pubmed.ncbi.nlm.nih.gov/31484770/ | Randomised physics: active instruction scored higher but students felt they learned less than with polished lectures. So "that was clear" is not evidence of learning. | SUMMARY |
| Barbieri et al. (2023), meta-analysis of the worked-examples effect on math, Educational Psychology Review. https://link.springer.com/content/pdf/10.1007/s10648-023-09745-1.pdf | g = 0.48 overall; correct-only examples better than incorrect/mixed; adding self-explanation prompts associated with weaker outcomes there. | SUMMARY |
| Curse of knowledge: Camerer, Loewenstein & Weber 1989 (J. Political Economy) coined it; Newton (1990) tappers: predicted ~50% songs recognised, actual 3 of 120. https://law.temple.edu/aer/2021/03/02/brain-lessons-tappers-and-the-curse-of-knowledge/ | Experts cannot unfeel what they know; gives a reason to state what the learner is assumed to know and test it. Teaching-specific studies (Hinds 1999, Nathan & Koedinger expert blind spot) not verified. | SUMMARY |
| Manim / 3b1b-style animation studies: arXiv 2604.05266 (LLM-assisted Manim, 100 undergrads, within-subject, post-test 83% vs 78%, d=0.67 learning gain; expert review noted needed because generated code sometimes wrong); arXiv 2510.01187 (Purdue, descriptive feedback); small pilots (AAEE 2023) | Thin, mostly small, self-report. No large controlled trial found. | SUMMARY |
| Brame (2016) CBE-LSE "Effective Educational Videos" | Could not open (403). Known to give segmenting/signaling/weeding/modality/active-learning guidance. | NOT OPENED |

## 5. What an AI lesson generator should copy

Habits (each testable by a check on the generated script/scene or by a blind judge):

1. **One idea per part, under ~6 minutes; learner-paced breaks** (Guo 2014; Mayer segmenting d 0.67). Test: no part over 6 min; parts end at a seam, not mid-argument.
2. **Motivating question or concrete case before the abstraction** (Sanderson via Dropbox profile; StatQuest steps; Mayer pre-training 0.78). Test: first formula appears after a worked or visual case; share of sentences before first symbol.
3. **Name the pieces before using them** (pre-training d 0.78): a one-line "here is what each thing is" for every symbol/term first used, spoken as it appears. Test: every new symbol has a gloss within one sentence of first display.
4. **Say it while showing it; same moment** (temporal contiguity 1.31). Test: each spoken noun/number that is drawn arrives on its word (a timing check).
5. **Signal the thing being talked about** (signaling 0.70, pointing/arrows 0.71): highlight/point at the referent each time; one at a time; sparse. Test: ratio of sentences with a referent signalled.
6. **Cut anything that does not carry the point** (coherence 0.86): no decoration, no extra captions beside narration unless pace is slow (redundancy ~0.10). Test: count of stage objects not referenced by any sentence.
7. **Build the picture as you speak; draw rather than show finished** (Guo Khan-style 1.5-2x; Fiorella dynamic d .54). Test: fraction of objects that appear after the narration begins vs pre-placed.
8. **Work the example fully and correctly, every step stated and shown** (worked examples g 0.48; step-by-step in Starmer titles; Leonard-style). Test: each derivation step has a spoken reason; no skipped algebra.
9. **Confront the likely misconception, then refute it** (Muller 2008; refutation g 0.41). Test: for a seeded set of known-misconception topics, the lesson names the wrong belief and says why it fails.
10. **Keep notation minimal; introduce a symbol only when the picture needs it** (Sanderson). Test: symbols introduced per minute; unused symbols = 0.
11. **Recap at the seam and name what is next** (segmenting, standard teacher habit [KNOWLEDGE]). Test: last sentence of each part restates the one idea.
12. **Consistent visual vocabulary**: same colour/shape for the same thing across parts (StatQuest's consistent style, signaling). Test: no object kind changes colour between parts.
13. **Say what the learner is assumed to know and go slower at the likely gap** (curse of knowledge; pre-training weaker for experts). Test: prerequisites stated in first 20 s; judged by novice readers.
14. **Spoken, fairly brisk, warm delivery** (Guo: fast, enthusiastic speakers; modality 1.00). Test: words per minute and listener ratings, not slowed artificially.
15. **Let the viewer pause and ponder**: a deliberate pause after the key reveal (Stanford Daily: "pause and ponder"). Test: silence after crux steps.
Evaluation warning from Deslauriers 2019: judge by a delayed test of the learner, not by how clear the lesson felt.

Things these teachers do that a generated lesson probably cannot copy:
1. **Accumulated sense of which analogy lands**, built from years of watching real audiences and comment feedback; a model has no per-topic learner data.
2. **Lived stakes and personality**: a recognisable voice, humour and songs (StatQuest), curiosity as a person. Warmth can be imitated, trust and brand cannot.
3. **Unscripted real-time reasoning on camera**: Eater's live debugging, Leonard's working a problem fresh: mistakes and recoveries that are genuine.
4. **Physical demonstrations and real footage** (Veritasium, Physics Girl): experiments with real objects and surprising real outcomes.
5. **Multi-year curricular design with re-shot revisions** (Sanderson iterates series over years and writes custom animation code per idea; Essence of Linear Algebra as an arc) plus guaranteed correctness by a human expert.

## 6. Gaps and honesty
- No Reddit thread could be opened; the search tool surfaced none. Teacher "who" lists are from blog roundups and a few forum snippets.
- Technique evidence for Leonard, Eater, Abdul Bari, chemistry/biology/economics channels is mostly prior knowledge, flagged.
- Video lengths are approximate; captions unchecked; Brame (2016) not opened; Fiorella 2019 and Noetel 2021 numbers are from summaries.
