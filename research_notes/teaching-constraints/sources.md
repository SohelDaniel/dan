# Fixed teaching defaults vs learner-stated preferences: literature notes

Started 2026-12-09. Every claim is marked (opened) = I read the page or abstract myself, or (snippet) = from a
search result summary only. Working notes; appended as I go.

The decision: an AI tutor's instructions fix a teaching method (driving question said first and restated each
part; number of steps announced; simplest concrete case first, symbols later; one idea a part, 3 to 6 parts;
a guess asked for at the end of part one; each part says what it added and what is missing; one picture kept).
Alternative: remove these and follow each learner's own written preferences; a learner who writes nothing gets
the model's own default.

## 1. Learner control vs program control

- Karich, Burns & Maki (2014), Review of Educational Research, "Updated meta-analysis of learner control within
  educational technology": 18 peer-reviewed studies 1996 to 2012, 8 with K-12 students. No overall difference
  between more and less learner control; the authors say learner control can likely be ruled out as the reason
  educational technology helps. Moderators: mattered more in K-12 than college; more for behavioural outcomes
  (engagement, time on task) than academic ones; some advantage in language / social studies, home-based use and
  comprehensive programs. (opened: EdWeek's report of the paper, May 2014; the paper itself not opened)
- Same paper, overall effect g = 0.05, near zero for most control characteristics; "no advantage in giving
  learners control over any particular instructional component". (snippet)
- Niemiec, Sikorski & Walberg (1996): average effect slightly negative, near zero. Parsons (1991 thesis): -0.04 SD
  on achievement. (snippet)

- Carolan, Hutchins, Wickens & Cumming (2014), Human Factors 56(5): meta-analyses of learner control and
  exploratory learning in adult skill training. More learner control did not differ overall from limited or no
  control; more exploration was WORSE than limited or none. Both did better for cognitive skill than for recall;
  learner control helped most on very near transfer. (opened: Crossref abstract; no g or k in the abstract)
  Overall g = .02, k = 144. (snippet)
- Kraiger & Jerden (2007, book chapter): first adult meta-analysis; small positive overall effect d = 0.19, 30
  studies, N = 2,655; control defined over pace, sequence, content, guidance. "Control over content" d = -0.03
  over 7 studies (attribution between this and Landers & Reddock unclear). (snippet)
- Landers & Reddock (2017), J. Business & Psychology: kinds of control are almost always confounded in the
  experiments; they propose nine kinds of objective control and say it is a set of design choices, not one
  construct. (snippet; Springer refused the fetch, per-type results NOT read)
- Scheiter & Gerjets (2007), Educ. Psychol. Review: learner control in hypermedia may raise interest and allow
  self-adaptation, but results are mixed and depend on prior knowledge, self-regulation skill, attitudes. (snippet)
- Kalyuga (2007) expertise reversal: guidance that helps novices can be useless or harmful for knowledgeable
  learners. (snippet)

What this supports: across four meta-analyses over thirty years, handing control of instruction to the learner
gives about zero average gain in learning (range roughly -0.04 to +0.19), with some gain in engagement. No
meta-analysis found a reliable gain from letting learners choose a component of instruction. Free exploration
was worse than guided.
Not supported / unknown: none of these studies tested "the learner writes how they want to be taught" as a
free-text preference followed by an AI; control in them is pace, sequence, content, practice amount, advice
on/off. Per-type effects in Landers & Reddock were not read. Kraiger & Jerden's small positive effect conflicts
mildly with the others' zero.

## 2. Do learners' own preferences predict their learning? And the other side: autonomy

- Deslauriers, McCarty, Miller, Callaghan & Kestin (2019), PNAS: randomised crossover in intro physics, 149
  students analysed, same content and handouts. Active learning: test of learning +0.46 SD; feeling of learning
  -0.56 SD (both p < .001). Fluency of the instructor predicted the feeling of learning (0.51 SD). Students with
  less prior physics judged their own learning less accurately. A 20-minute talk early in a course on why effort
  misleads: over 65% later reported improved views of active learning (self-report). (opened: PMC full text)
  Bearing: what feels like the best teaching and what teaches are measurably opposite in at least one
  well-controlled case, and the gap is larger for novices.
- Kirschner & van Merriënboer (2013), Educational Psychologist 48(3): three "legends" (digital natives, learning
  styles, the self-educator) share one premise, that the learner knows best; they argue what learners prefer is
  usually not what is best for learning, and that learner control suits high-knowledge learners only. (snippet;
  publisher page refused the fetch)
- Clark (1982), "Antagonism between achievement and enjoyment in ATI studies": NOT found by search; the usual
  summary (students often enjoy most the method they learn least from: low-ability learners like permissive
  methods and learn more from structured ones, high-ability the reverse) is from memory only. (not verified)
- Pashler et al. (2008) learning styles; Bjork / Kornell metacognitive illusions; desirable difficulties: NOT
  searched in this pass (budget). Known from the field in outline: no adequate evidence for matching instruction
  to stated style; learners prefer massed/fluent study that tests worse. (not verified here)
- Patall, Cooper & Robinson (2008), Psychological Bulletin 134(2), meta-analysis, 41 studies: choice raised
  intrinsic motivation d = 0.30 (fixed; 0.36 random; k = 46; shrinks by about a third after trim-and-fill, to
  0.22), effort d = 0.22, task performance d = 0.32 (k = 13), perceived competence d = 0.59 (k = 8).
  **Subsequent learning d = 0.10, 95% CI -0.02 to 0.21, k = 14: not significant.** By type of choice (intrinsic
  motivation, fixed effects): instructionally IRRELEVANT choices d = 0.59 (k = 8); instructionally relevant
  d = 0.24 (k = 9); choice between activities d = 0.16 (k = 11); between versions d = 0.27. Strongest with 2 to
  4 successive choices; stronger for children than adults. (opened: abstract page and the results tables,
  extracted from the PDF)
  Bearing: choice buys motivation, most of all when the choice is trivial to the instruction, and has not been
  shown to buy learning.

What this supports: a learner's sense of what teaches them is an unreliable guide (Deslauriers: sign reversed),
and more so for novices. Giving choice does raise motivation and perceived competence; the largest motivational
return comes from choices that do NOT touch the instructional method; learning itself did not reliably move.
Not supported / unknown: no study here measured adults writing free-text preferences to a tutor. Deslauriers is
one course, one university, short tests. Motivation matters for a voluntary on-demand tool (people who dislike it
stop using it), and none of these studies measures continued use. Clark 1982, Pashler 2008 and Bjork/Kornell were
not opened.

## 3. Evidence for the specific defaults

(a) purpose / driving question first, and repeated
- Advance organizers: Luiten, Ames & Ackerson (1980, AERJ 17(2)) and Stone (1983, J. Exp. Educ. 51) are the two
  meta-analyses; search returned their references only, no effect sizes. Hattie's synthesis is quoted secondhand
  at d = 0.41 for advance organizers. (snippet; the usual figures of roughly 0.2 for Luiten and 0.5 to 0.66 for
  Stone are from memory, not verified)
- Prequestions: Carpenter & Toftness (2017, JARMAC 6(1)): prequestions before a video improved later memory;
  in some conditions non-prequestioned information too. A 2024 meta-analysis: specific effect (on the
  questioned material) g = 0.54, k = 97; general effect (on the rest) g = 0.04, k = 91. Pan & Carpenter (2023,
  Educ. Psychol. Review) review pretesting and prequestioning for memory and transfer. (snippet)
  Bearing: a question asked first helps what answers THAT question, and hardly anything else. That is an argument
  for the driving question being the lesson's actual point, and says nothing for restating it.
- Problem first: Sinha & Kapur (2021), Review of Educational Research 91(5), 53 studies, 166 comparisons:
  problem-solving before instruction beats instruction first, g = 0.36 [0.20, 0.51]; g 0.37 to 0.58 with high
  fidelity to productive failure; favours instruction-first for grades 2 to 5 and for domain-general skills.
  (snippet) Note: this is learners attempting a problem, not a tutor stating a question.
- Repeating the question at every segment: see end of this section.

(c) concrete before abstract
- Fyfe, McNeil, Son & Goldstone (2014), Educ. Psychol. Review 26, 9-25, "Concreteness fading in mathematics and
  science instruction: a systematic review": argues for starting concrete and fading to symbols, claiming
  benefits beyond concrete alone or abstract alone. (snippet; abstract only partly seen)
- Kaminski, Sloutsky & Heckler (2008, Science): search did not return it. The usual summary (undergraduates who
  learned a rule from a generic symbolic instance transferred better than those given one or several concrete
  instances) is from memory. (not verified) It is the main counter-case: concrete-ONLY can anchor the idea to
  the example; fading, not staying concrete, is what the review recommends.

(d) segmenting
- Rey, Beege, Nebel, Wirzberger, Schmitt & Schneider (2019), Educ. Psychol. Review 31, 389-419: 56
  investigations, 88 comparisons; a significant segmenting effect, small to medium for retention and transfer;
  learners with HIGH prior knowledge gained more on retention than low. (snippet; the usual g of about 0.32
  retention and 0.36 transfer is from memory, not verified)

(e) prediction before the answer
- Brod (2021), Psychonomic Bulletin & Review, "Predicting as a learning strategy" (theoretical review): asking
  for a prediction before the answer helps through surprise at being wrong, which sharpens attention to the
  correct answer; it also raises curiosity (Brod & Breitwieser 2019); it needs some prior familiarity; the review
  covers simple declarative learning only. (snippet; PMC refused the fetch)
- Crouch et al. (2004) and Richland, Kornell & Kao (2009): not searched in this pass. (not verified)
- Whether an OPTIONAL prediction (one the learner may skip) works as well as a required one: nothing found.

Repeating the driving question at every part: what was looked for and what came back
- No study was found that isolates restating the same question or objective at the start of each segment,
  for or against. A search for redundancy, boredom or condescension from repeated objectives returned nothing.
- Nearest evidence FOR, indirect: organisational signals in general help. Alpizar, Adesope & Wong (2020):
  29 studies, 44 effects, N = 2,726, d = 0.38. Richter, Scheiter & Eitel (2016): r = 0.17 for signalled
  material, strongest for LOW prior knowledge. Schneider et al. (2018), Educ. Research Review 23: reference
  only. (snippet, all three)
- Nearest evidence AGAINST, indirect: expertise reversal (support that helps novices is redundant for the
  knowledgeable: Kalyuga 2007, snippet); the prequestion benefit is specific to what the question asks
  (g = 0.54 vs 0.04, snippet), so repetition adds no new material to benefit.

What this supports: a question or purpose stated first (prequestions g about 0.5 on the questioned material;
advance organizers small to medium); short segments (small to medium); concrete first THEN faded to symbols;
a prediction before the answer where the learner knows enough to make one. All are average effects of small to
medium size, each with a boundary: prior knowledge moderates nearly every one.
Not supported / unknown: restating the question at every part (no direct evidence either way); announcing the
number of steps (not searched); "one picture kept through the lesson" (not searched); a fixed 3 to 6 parts
(segmenting is supported, a particular count is not); prediction when the learner may skip it. Several effect
sizes here are from search summaries or memory, marked as such.

## 4. Adaptive instruction: what to personalise

- Tetzlaff, Schmiedek & Brod (2021), Educ. Psychol. Review, "Developing personalized education: a dynamic
  framework": personalisation is the data-based adjustment of instruction to relevant learner characteristics;
  learners change during instruction, so the model of the learner must be dynamic. A later summary by two of the
  authors: adapting to dynamic characteristics such as prior knowledge appears more effective than adapting to
  static traits. Stated preferences / learning styles did not come up in what was returned. (snippet; the PDF
  timed out)
- Corbalan, Kester & van Merriënboer (2008), Contemporary Educational Psychology 33(4), "Selecting learning
  tasks: effects of adaptation and shared control on efficiency and task involvement"; related 2006 model and
  2010 paper define shared control as: the system preselects a set of suitable tasks, the learner makes the
  final choice. A 2011 study: learner choice among tasks differing in surface features helped efficiency on far
  transfer, not effectiveness. (snippet; the 2008 results themselves NOT read)
- Tennyson's advisement studies, Cronbach & Snow's ATI handbook, and default effects: not found / not searched.
  The usual summary (learner control with the program's advice about what the learner still needs beats unaided
  learner control) is from memory. (not verified)
- From section 1 and 3, opened or snippet as marked there: prior knowledge is the one moderator that recurs
  (expertise reversal; segmenting; signalling; Deslauriers' novices judging their learning worst).

What this supports: adapt to what the learner knows (and keep updating it), not to how they say they like to be
taught. The structure with the most support in this family is a default the system chooses plus a bounded
choice by the learner, not either extreme.
Not supported / unknown: this section rests on search summaries; no primary result for shared control or
advisement was read. No evidence was found on free-text preferences as the adaptation signal.

## 5. LLM tutors, and what vendors say about rigid prompts

Evidence on tutors
- Bastani et al. (2025), PNAS 122, "Generative AI without guardrails can harm learning": field experiment,
  nearly 1,000 high-school maths students. GPT Base (a standard chat interface): practice performance +48%;
  GPT Tutor (prompts designed to safeguard learning): +127%. When access was removed, GPT Base students did 17%
  WORSE than students who never had it; GPT Tutor's safeguards largely removed that harm. (opened: abstract via
  EconPapers) GPT Tutor students were statistically level with control on the exam (no gain); GPT Base students
  did not perceive that they had learned less. (snippet)
  Caveat for this decision: that was problem practice, where the default model hands over answers. For an
  explanation-on-demand tutor the mechanism of harm is different; the study shows the default is not a teacher,
  not that explanation is harmful.
- LearnLM, "Improving Gemini for learning" (arXiv 2412.16429, Dec 2024): current models are tuned to present
  information by default rather than to teach; the authors deliberately did NOT build one definition of good
  pedagogy into the model, and instead trained it to follow system-level pedagogical instructions that a
  teacher or developer writes. Expert raters preferred it by 31% over GPT-4o, 11% over Claude 3.5 Sonnet, 13%
  over Gemini 1.5 Pro. (opened: arXiv abstract) The report says prompting will likely remain how product
  developers specify behaviour. (snippet)
  Bearing: the vendor's own position is that the pedagogy belongs in the product's instructions, written by
  someone who knows teaching. It is about developers and teachers specifying, not learners.
- Jurenka et al. (2024), "Towards responsible development of generative AI for education" (arXiv 2407.12687):
  a tutor fine-tuned for pedagogy was preferred by educators and learners over a prompted base model on most
  pedagogical dimensions. (snippet)
- Kestin, Miller, Klales, Milbourne & Ponti (2025), Scientific Reports 15:17458: RCT, 194 students, intro
  physics; an AI tutor built with engineered prompts on the same practices as the active-learning class;
  students learned more in less time (post-test 4.4 vs 3.6 raw; "more than twice" the gain per the preprint
  summary) and reported more engagement and motivation. (snippet; publisher and PMC refused the fetch, so the
  prompt's contents and effect size were NOT read)
- Sycophancy: "Check my work?" (arXiv 2506.10297, 2025): when the student mentions a wrong answer, model
  correctness drops by up to 15 points. "Invisible saboteurs" (arXiv 2510.03667, 2025): 24 students,
  within-subjects; a highly sycophantic chatbot improved their mental models less, and they did not notice.
  (snippet)
- A study that lets learners set the tutor's method or persona and measures learning: none found. A 2024
  workshop paper on prompting for learning styles reported no clear benefit. (snippet, excerpt incomplete)
- Tutor CoPilot (Wang et al. 2024): not searched.

Vendor guidance on over-specified prompts
- Anthropic, "Prompting best practices" (opened): give the reason behind an instruction and the model
  generalises from it (their example: a bare "never use ellipses" versus saying the text is read by a speech
  engine); models from Opus 4.5 on are more responsive to the system prompt, so forceful wording ("CRITICAL",
  "MUST") now overtriggers and should be softened; for reasoning, prefer general instructions over a hand-written
  step-by-step plan; make examples varied so unintended patterns are not picked up. The table of model pages
  lists "literal instruction following" as a difference for two recent models.
- Anthropic, "Prompting Claude Fable 5" (opened): instruction following is strong enough that a brief
  instruction steers as well as listing each behaviour; instructions and skills written for earlier models
  "are often too prescriptive" and can lower output quality: review them and consider removing ones where
  default performance is better; give the reason, not only the request.
- OpenAI, GPT-5 prompting guide and coding cheat sheet (snippet): closer instruction following means vague or
  contradictory instructions cost more; over-emphatic instructions can backfire because the model overdoes them;
  be prescriptive only where needed.
- Google's Gemini 3 guidance: not found.

What this supports: (1) a default, unprompted model presents information and, in practice settings, harms
learning relative to a designed tutor; every positive learning result found used a designed prompt or a
fine-tune. (2) Recent models follow a system prompt closely, so a fixed rule is applied even where it does not
fit; vendors advise stating the purpose, dropping emphatic absolutes, and testing each older instruction
against the model's default before keeping it. These two point the same way: keep the pedagogy in the prompt,
written as reasons and defaults with stated exceptions, and remove only what a with/without comparison shows
is not earning its place.
Not supported / unknown: no study compares a detailed pedagogical prompt with a minimal one on LEARNING with a
current model; LearnLM's and Jurenka's outcomes are rater preferences. No study measures learner-customised
method. Vendor guidance is engineering advice, not a controlled result, and "too prescriptive" is said mostly of
agentic and coding work.

## Across the five

(i) Fixed defaults vs learner-chosen method. Learner-chosen instruction has averaged about zero gain in learning
for thirty years (section 1); learners' own sense of what teaches them can be reversed in sign (section 2); an
unprompted model is not a tutor (section 5). Nothing found supports removing the method and following stated
preferences as a way to teach better. What preferences buy is motivation and continued use, which no study here
measured for a voluntary tool.
(ii) Control worth giving: pace (pause, replay, speed: segmenting and learner pacing); what the learner already
knows and how much reminding they want (the one adaptation with consistent support, and the one that decides
whether concrete-first, signalling and guidance help or are redundant); choices that do not touch the method
(voice, look, register, the examples' subject matter: the largest motivational effect, d = 0.59); skipping the
prediction. Not: sequence, method or strategy.
(iii) Restating the driving question at every part: no direct evidence either way. Indirectly, it is an
organisational signal (small to medium average benefit, larger for novices) that carries no new information
(so no further prequestion benefit) and may be redundant for the knowledgeable. No evidence of annoyance was
found, and none was found of benefit from the repetition itself.

Budget actually used: 25 searches, 18 page fetches of which 8 returned content (publisher and PubMed/PMC pages
mostly refused automated reading). Items marked "not verified" or "from memory" should be read before relying
on them.

