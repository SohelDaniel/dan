# Learning evidence for four additions: prerequisite cards, the end-of-part panel, "Explain again", acting on the picture

Started 2026-12-05. Web research only; nothing built. Written as I went, so the sections fill in order.

Each fact is marked:
- **(opened)**: I read the paper or page itself (for PDFs: the text extracted from the file).
- **(summary)**: only an abstract or a search engine's summary.
- **(memory)**: my own recollection, unchecked. Treat as a lead, not a finding.

The four additions, for reference:
- **A.** A card when the lesson leans on a prerequisite; a click opens a short side lesson, then back to the sentence.
- **B.** A panel at the end of a part: continue, explain again, this part's prerequisites.
- **C.** An "Explain again" button that is always there and asks what exactly to re-explain.
- **D.** Things on the stage can be clicked, hovered, dragged, and none of it ever holds the explanation up.

---

## 1. Optional help: who uses it

**Aleven, Stahl, Schworm, Fischer and Wallace (2003).** Help seeking and help design in interactive learning
environments. *Review of Educational Research* 73(3), 277-320. DOI 10.3102/00346543073003277. (summary)
- A selective review. Its central tension: effective use of on-demand help goes with better learning, and
  learners mostly do not use help effectively. Factors named: the design of the help system, and the learner's
  prior knowledge and beliefs, and how the two interact. (summary)
- (memory) The review reports that glossaries and other "help you look up" were rarely used in the systems
  reviewed, and that context-sensitive hints were used more than context-free help such as a glossary. Not
  checked against the text.

**Roll, Aleven, McLaren and Koedinger (2011).** Improving students' help-seeking skills using metacognitive
feedback in an intelligent tutoring system. *Learning and Instruction* 21(2), 267-280. Author's PDF:
https://www.cs.cmu.edu/~bmclaren/pubs/RollEtAl-ImprovingMetacogSkillsWithITS-LandI2010.pdf (opened)
- Two forms of misuse: help avoidance (under-use) and help abuse (over-use, e.g. clicking through hints to the
  bottom-out answer). "Students who are most in need of help make poorer decisions regarding their help-seeking
  behavior" (citing Karabenick and Newman 2009, Renkl 2002, Wood and Wood 1999). (opened)
- Study 1, 58 students, Geometry Cognitive Tutor, six 45-minute sessions; the tutor has two help mechanisms,
  on-demand contextual hints and a glossary. In the control group 36% of hint requests were judged faulty, and
  70% of hint sequences went to the bottom-out hint; with the Help Tutor 26% and 48% (d = 1.51 and d = 1.07).
  Overall help-seeking error rate 16% vs 14% of actions (d = 0.50). (opened)
- **Help avoidance did not fall.** The authors: "Perhaps the Help Tutor was a victim of the same behavior it
  attempts to cure", the students who avoid help also ignored the advice about help. (opened)
- No effect on domain learning gains in Study 1 (both groups improved; reported in Roll et al. 2006). Study 2
  (67 students) added instruction on help seeking and self-assessment; the better help-seeking transferred to new
  content in the following month. (opened for Study 1; summary for Study 2)
- Students with better help-seeking in the tutor scored higher on a test of judging when help is due, 77% vs 59%,
  d = 0.83 (median split, n = 30 with posttests). (opened)

**Razzaq and Heffernan (2010).** Hints: is it better to give or wait to be asked? *Intelligent Tutoring Systems
2010*, LNCS 6094. DOI 10.1007/978-3-642-13388-6_39. PDF:
https://web.cs.wpi.edu/~nth/pubs_and_grants/papers/2010/ITS/Razzaq%20Hints%20Is%20It%20Better%20to%20Give%20or%20Wait.pdf (opened)
- 72 eighth-graders (61 completed both conditions), ASSISTments, within-subjects: hints on demand vs a hint given
  proactively after every error. Gain 0.137 on demand vs 0.04 proactive, F = 4.42, p = .04, effect size 0.35 with
  a 95% CI of 0.02 to 0.74. (opened)
- Low-ability students asked for about twice the hints (11 vs 5.4). The advantage of on-demand hints was
  significant for those who ask for many hints (p = .01) and absent for those who ask for few (p = .78). No
  aptitude-by-treatment interaction on math ability. (opened)
- One class, one period, two topics, small gains: a single data point. The search summary notes later studies in
  which unsolicited hints helped learners with low prior knowledge; I did not open those. (summary)

**Aleven and Koedinger (2000).** Limitations of student control: do students know when they need help? *ITS
2000*, LNCS 1839, 292-303. DOI 10.1007/3-540-45108-0_33. (summary)
- Data from the Geometry Tutor suggest students often lack the judgement of when help is due and which help to
  use. The tutor had a glossary of rules with short examples; hints were written to send students to it.
  (summary) (memory) The paper reports the glossary was used very little, even when the hint pointed to it.

**DeStefano and LeFevre (2007).** Cognitive load in hypertext reading: a review. *Computers in Human Behavior*
23(3), 1616-1641. (summary)
- Deciding whether to follow a link and the extra visual processing cost comprehension; readers with low working
  memory and low prior knowledge were hurt most; fewer link options helped. The claim is contested (Wenger and
  Payne 1996: a different balance of resources, not more). (summary)

What it means here: an optional prerequisite link will mostly be clicked by those who need it least, and avoided
by those who need it most. Training the learner to seek help changed behaviour, not learning, in Study 1. The one
head-to-head study found help the learner asks for beat help pushed at them, but only for the learners who ask.
Each visible option is itself a small decision that costs attention while reading (or listening).

## 2. Prerequisites: before, or at the moment of need

**Altmann and Trafton (2004).** Task interruption: resumption lag and the role of cues. *Proceedings of the
Cognitive Science Society* 26. https://escholarship.org/uc/item/18b4r661 (opened)
- 96 participants, four experiments of 24, a fast resource-allocation task interrupted 30 times for 30 to 45 s.
  The first action after an interruption took 3.8 s against 1.9 s between ordinary actions: double. (opened)
- When the task's display stayed visible during the few seconds before the interruption (a cue to encode where
  one was), resumption was faster, but only when that warning period was long: no effect at 2 and 4 s, marginal
  at 6 s (p = .056), reliable at 8 s (F(1,22) = 5.7, p < .03); across experiments marginal (p = .060). (opened)
- The model behind it (memory for goals, Altmann and Trafton 2002): a suspended goal decays and must be
  re-activated by a cue on return. (opened, as described in the paper)

**Mayer, pre-training principle.** Chapter "Pre-training principle" in *Multimedia Learning* (2nd ed., 2009),
Cambridge University Press. https://www.cambridge.org/core/books/abs/multimedia-learning/pretraining-principle/01791D57F5D4164251269E6DF56A8BF1 (summary)
- Five of five tests: learners did better on problem-solving transfer when a lesson was preceded by training in
  the names and characteristics of its key components; median d = 0.85. (summary)
- (memory) The studies are short system lessons (brakes, pumps, a geology game) with novices; Mayer's account is
  that pre-training removes the work of learning what each part is while also learning how the parts work
  together. (memory) Mayer also reports the effect is for low prior knowledge learners, not high.

**Kester, Kirschner, van Merrienboer and Baumer (2001).** Just-in-time information presentation and the
acquisition of complex cognitive skills. *Computers in Human Behavior* 17, 373-391. (summary)
- 4C/ID's just-in-time rule: supportive information (how a domain is organised, how to approach problems) is best
  given before practice on a class of tasks; procedural / prerequisite information (what one needs to do this
  step) is best given during practice, exactly when needed. (summary)
- A 2x2 test of the timing with 88 high-school students on troubleshooting electrical circuits (Kester et al.,
  "Information presentation and troubleshooting in electrical circuits"): the summary names the "supportive
  before, procedural during" format as best; I did not see the numbers. Another Kester study found "supportive
  during, schema before" most efficient; the summary itself says findings on timing are mixed. (summary)
- Note: this is about practising a skill, where the prerequisite is a fact needed for the step in hand. A
  prerequisite concept a whole explanation leans on (the dot product under a projection) is closer to Mayer's
  pre-training than to a just-in-time procedural fact. (my reading)

**Resumption (see Altmann and Trafton above).** What makes return cheap is a cue to the suspended goal, encoded
before leaving and visible on return. In their task a cue helped only when there were 6 to 8 s to encode it; with
2 to 4 s it made no difference. Their task is a fast control task, not learning from an explanation: the transfer
to "returning to the sentence I left" is my inference.
- (memory) Later interruption work (e.g. Trafton et al. 2003; Monk, Trafton and Boehm-Davis 2008) found that longer
  and more demanding interruptions lengthen resumption lag, and that a rehearsal or an explicit "you were here"
  marker shortens it. Not checked.

What it means here: the evidence for pre-training is strong (but on small lessons, with novices); the evidence on
"at the moment of need" is mostly from skill practice. Leaving mid-sentence for a side lesson is an interruption
of the main goal; its cost grows with the side lesson's length and difficulty, and is cut by a visible cue of
where one was and what was being built.

## 3. Interaction that does not block

**Mayer and Chandler (2001).** When learning is just a click away: does simple user interaction foster deeper
understanding of multimedia messages? *Journal of Educational Psychology* 93(2), 390-397. (summary)
- A narrated animation of lightning, either continuous or in segments with a "continue" click: the segmented,
  learner-paced version gave better transfer. No difference in rated mental effort. (summary)

**Hasler, Kersten and Sweller (2007).** Learner control, cognitive load and instructional animation. *Applied
Cognitive Psychology* 21, 713-729. DOI 10.1002/acp.1345. (summary)
- Day and night cycle; system-paced continuous vs learner-paced segments vs a continuous animation with pause and
  play. Both learner-paced groups scored higher and reported lower load, **although the pause and play buttons
  were rarely used.** The authors put it down to deeper involvement. (summary) Sample size not seen.

**Rey et al. (2019).** A meta-analysis of the segmenting effect. *Educational Psychology Review* 31, 389-419. DOI
10.1007/s10648-018-9456-4. (summary)
- 56 investigations, 88 comparisons: small to medium segmenting effects on retention and transfer; learners with
  high prior knowledge gained more on retention than those with low. Exact g values not seen. (summary)

**Karich, Burns and Maki (2014).** Updated meta-analysis of learner control within educational technology.
*Review of Educational Research* 84(3). (summary)
- 18 studies, 1996-2012: the effect of giving learners control was about zero, g = 0.05 (quoted by a secondary
  source). Higher control went with better outcomes in some settings (language, social studies, home-based).
  (summary)

What it means here: pausing and segmenting help, and the benefit seems to come from the pauses being there, not
from heavy use of them. Learner control in general (what to study, in what order) does about nothing on average.

**Moving pictures and pictures one can move.**
- Hoffler and Leutner (2007), Instructional animation versus static pictures: a meta-analysis. *Learning and
  Instruction* 17, 722-738. 26 studies, 76 comparisons, d = 0.37 for animation over static pictures. Berney and
  Betrancourt (2016, *Computers & Education* 101, 150-167), 140 comparisons: smaller, g = 0.226 (the g as quoted
  by a later re-analysis). (summary)
- A study of interactive vs animated vs static diagrams of mechanical systems (Springer LNCS chapter, DOI
  10.1007/978-3-642-02577-8_98; authors and sample not seen): the interactive group did better on comprehension,
  all groups the same on recall. A review notes that in many animation studies only the animated version was
  interactive, so interactivity, not motion, may be the cause. (summary; the chapter itself was behind a login)
- Lowe (2004), Interrogation of a dynamic visualization during learning. *Learning and Instruction* 14, 257-274.
  Novices with a weather-map animation they could control explored narrowly (single features, local groups) and
  missed the relations that mattered; the author: they need guidance on where to look. (summary)
- (memory) Schwan and Riempp (2004, *Learning and Instruction*): learning to tie nautical knots from video, those
  who could control the video (pause, rewind, slow) learned faster; a frequent, positive result for control over
  *pace*, not over content. Not checked.
- The search summary for "interactive features" also notes studies in which interactive animations did worse than
  static pictures because the controls added load. (summary, no study named)

**PhET: implicit scaffolding.** Podolefsky, Moore and Perkins (2013), Implicit scaffolding in interactive
simulations: design strategies to support multiple educational goals. arXiv 1306.6544,
https://arxiv.org/abs/1306.6544 (summary)
- Guidance without instructions: affordances (what looks draggable), constraints (what cannot be done), cueing,
  and immediate feedback, so the learner feels free and is still led to what matters. Moore, Herzog and Perkins
  (2013, *Chemistry Education Research and Practice*): a sim used in a large class with no written instructions;
  groups explored on average 18 of 23 features. Chamberlain et al. (2014): the amount of guidance in the activity
  strongly shapes what students explore. (summary)
- These are sims that are the whole activity, not a figure beside a narration. I found no study of manipulating a
  figure *while* a narration keeps going.

**Manipulating while listening.** I found no direct study. What theory and nearby evidence say (memory unless
marked): narration is transient; a learner who looks away to drag something misses words that do not come back
(the transient information effect); acting on a figure and following new speech compete for the same attention
(dual-task cost). Segmenting results above say the cheap fix is a pause. My inference: touching the picture should
pause the voice, or the voice should be at a natural rest when it happens; the owner's "never hold the explanation
up" is about the tutor never waiting for the learner, which a pause the learner causes does not break.

**ICAP.** Chi and Wylie (2014), The ICAP framework: linking cognitive engagement to active learning outcomes.
*Educational Psychologist* 49(4), 219-243. https://csi.asu.edu/wp-content/uploads/2018/01/ChiWylie2014ICAP.pdf
(summary): predicts Interactive > Constructive > Active > Passive. Thurn, Edelsbrunner, Berkowitz, Deiglmayr and
Schalk (2023), Questioning central assumptions of the ICAP framework. *npj Science of Learning* 8, 49. DOI
10.1038/s41539-023-00197-4 (opened):
- ICAP sorts by overt behaviour, while learning follows covert processing: watching can be constructive, and
  clicking can be shallow. (opened)
- The ordering is not well supported: in Menekse et al. (2013, first study, 42 students) interactive and
  constructive did not differ; direct instruction beat more "active" self-learning materials for sixth-grade
  algebra (Ziegler et al. 2018). (opened, as reported there; no numbers given)
- For this design: dragging a point is "active" in ICAP's terms, which ICAP ranks *below* constructive (generating
  something new, such as a prediction or an explanation). Manipulation alone is the weakest of the three
  non-passive modes even by ICAP's own account. (my reading of the framework)

**Questions one is not made to answer.**
- Carpenter and Toftness (2017), The effect of prequestions on learning from video presentations. *Journal of
  Applied Research in Memory and Cognition* 6, 104-109. 85 students, a short video in three segments, two
  prequestions before each: better on the prequestioned items and on new items. (summary)
- St. Hilaire, Chan and Ahn (2024), Guessing as a learning intervention: a meta-analytic review of the prequestion
  effect. *Psychonomic Bulletin & Review* 31, 411-441. DOI 10.3758/s13423-023-02353-8. Preregistered; g = 0.54
  (k = 97) on the prequestioned material; the general effect on other material is "virtually" nil (snippet cut
  off). As quoted by a later review: g = 0.65 when learners had to generate an answer, **g = 0.22 when they only
  read the question.** (summary)
- So a question the learner may skip still helps a little, and much less than one answered; the help is mostly for
  what the question asks about.

**Gamification.**
- Sailer and Homner (2020), The gamification of learning: a meta-analysis. *Educational Psychology Review* 32,
  77-112. DOI 10.1007/s10648-019-09498-w. Cognitive outcomes g = .49 [.30, .69], k = 19; motivational g = .36,
  k = 16; behavioural g = .25, k = 9. The cognitive effect held among the rigorous studies; the motivational and
  behavioural ones did not. Game fiction and social interaction moderated behavioural outcomes. (summary)
- Bai, Hew and Huang (2020), Does gamification improve student learning outcome? *Educational Research Review*
  30. 30 interventions, 3,202 participants: g = 0.504 [0.284, 0.723]; no difference by kind or number of game
  elements; shorter interventions showed larger effects (a novelty sign). (summary)
- Neither is about one adult learning alone from an explainer; the studies are mostly classes with points, badges
  and leaderboards. Nothing here argues for points or streaks in this tutor.

## 4. The end of a segment

**Roediger and Karpicke (2006).** Test-enhanced learning: taking memory tests improves long-term retention.
*Psychological Science* 17(3), 249-255. PDF via
https://psychology.ecu.edu/wp-content/pv-uploads/sites/216/2019/03/Roediger-Karpicke-2006.pdf (opened)
- Experiment 2, 180 undergraduates, 30 per cell. Four periods on a prose passage: SSSS, SSST or STTT, recall
  tests without feedback. After 5 minutes SSSS recalled 83%, SSST 78% (STTT lowest; SSSS vs STTT d = 1.22). After
  1 week the order reversed: STTT beat SSSS, d = 1.26, and SSST beat SSSS, d = 0.82. Over the week SSSS forgot
  52% of what it had, SSST 28%. (opened)
- **The restudy group was the most confident** it would remember in a week (4.8 vs 4.2 and 4.0 on 7 points;
  d = 0.54 and 0.61), and the least right. (opened)
- Experiment 1 (prose, one test vs one restudy): after 2 days the tested group recalled 68% vs 54% (d = 0.95). (opened)

**Muller, Bewes, Sharma and Reimann (2008).** Saying the wrong thing: improving learning with multimedia by
including misconceptions. *Journal of Computer Assisted Learning* 24(2), 144-155. (summary) And Muller and Sharma
(2007), Tackling misconceptions in introductory physics using multimedia presentations, UniServe Science
proceedings, https://openjournals.library.sydney.edu.au/IISME/article/view/6345 (opened)
- More than a thousand students over three years. Only videos that stated the common misconception and refuted it
  (Dialogue, Refutation) improved learning, by half to one standard deviation over a plain Exposition (JCAL
  abstract: effect sizes 0.79 and 0.83). (opened for the range; summary for the two numbers)
- **Confidence rose by the same 0.6 to 0.7 points (7-point scale) whichever video was watched, whether or not
  learning occurred**; students invested more mental effort in the misconception videos; misconceptions give "a
  false sense of knowing". Students in one stream were confident on the pretest while answering under 50%
  correctly. (opened) The "clear" vs "confusing" student comments come from a press account. (summary)

**Carpenter, Wilford, Kornell and Mullaney (2013).** Appearances can be deceiving: instructor fluency increases
perceptions of learning without increasing actual learning. *Psychonomic Bulletin & Review* 20, 1350-1356. DOI
10.3758/s13423-013-0442-z. (summary)
- One-minute science video, fluent vs disfluent lecturer: higher predicted learning and ratings after the fluent
  one, no difference in what was learned. Replicated with a 31-minute lecture (Toftness et al. 2018,
  *Metacognition and Learning* 13). (summary)

**Rozenblit and Keil (2002).** The misunderstood limits of folk science: an illusion of explanatory depth.
*Cognitive Science* 26, 521-562. (summary)
- People rate their understanding of how devices work, try to explain one, and rate lower afterwards; weaker for
  facts and procedures than for explanations of mechanisms. (summary)

**Choice overload.** Scheibehenne, Greifeneder and Todd (2010), Can there ever be too many options? A
meta-analytic review of choice overload. *Journal of Consumer Research* 37(3), 409-425. (summary)
- 63 conditions, 50 experiments, N = 5,036: mean effect virtually zero, large variance between studies; no
  sufficient condition found. Chernev, Bockenholt and Goodman (2015, *Journal of Consumer Psychology*) report
  moderators that make overload likely (complex choice, difficult trade-offs, no clear preference, a goal of
  deciding fast). (summary for the first; memory for the moderators)
- Hick's law (memory): decision time grows with the log of the number of equally likely options; it matters for
  rapid choices, and less when one option is the obvious default.

**Dunlosky, Rawson, Marsh, Nathan and Willingham (2013).** Improving students' learning with effective learning
techniques. *Psychological Science in the Public Interest* 14(1), 4-58. DOI 10.1177/1529100612453266. (summary)
- Of ten techniques, practice testing and distributed practice rated high utility; self-explanation and
  elaborative interrogation moderate; rereading low. Suggested swap: practice testing in place of rereading. (summary)

What it means here: what learners feel they need is a poor guide. After a clear explanation confidence rises
whether or not anything was learned (Muller; Carpenter), restudy feels better than testing and does worse a week
later (Roediger and Karpicke), and one learns where one's understanding is thin by trying to explain or answer,
not by being asked whether one understood (Rozenblit and Keil). A menu of "what to explain again" asks for the
self-judgement this evidence says is unreliable. Choice overload is not a strong effect in general, so a list of
three or four is not itself the risk; the risk is that the list asks the wrong question.

## 5. Explaining a second time

**Wittwer and Renkl (2008).** Why instructional explanations often do not work: a framework for understanding
the effectiveness of instructional explanations. *Educational Psychologist* 43(1), 49-64. (summary)
- Explanations often fail; the framework gives what an effective one does. (summary) (memory) Its four points:
  adapt to the learner's prior knowledge, focus on concepts and principles, do not replace the learner's own
  processing (have them apply or check the explanation), and make sure the explanation is integrated into the
  ongoing activity.

**Nuckles, Wittwer and Renkl (2006).** How to make instructional explanations in human tutoring more effective.
*Proceedings of the Cognitive Science Society* 28. https://escholarship.org/uc/item/7sq3g7zf (opened)
- Background they cite: tutor-generated explanations, often long and unsolicited, rarely helped tutees (Chi et al.
  2001; VanLehn et al. 2003); tutors overestimate what tutees know and underestimate their wrong beliefs (Chi,
  Siler and Jeong 2004). (opened)
- 30 dyads (15 + 15): tutors told the tutee's prior knowledge produced explanations after which tutees applied the
  knowledge better to new problems and held fewer false beliefs; declarative knowledge did not differ; tutees
  asked fewer follow-up questions. (opened)

**Muller (above).** A second explanation that names the likely wrong idea and refutes it did better than a clearer
or longer exposition (the Extended Exposition, with more interesting content, did no better than the plain one).
(opened)

**Contingent tutoring.** Wood, Wood and Middleton (1978), An experimental evaluation of four face-to-face teaching
strategies. *International Journal of Behavioral Development* 1(2), 131-147. DOI 10.1177/016502547800100203.
(summary) The rule (memory): after a failure give more help, after a success give less. Children taught
contingently did better on a construction task. A 2025 preregistered replication (Smit et al., *Journal of
Educational Psychology*) with a large sample of three-year-olds did not replicate the effect on independent
performance. (summary)

What it means here: a re-explanation works when it is aimed at the specific gap, which the tutor learns best from
the learner's own attempt (an answer, a guess, a sentence of their own), not from a menu; when it takes a different
route or picture, ideally one that names the likely wrong idea; and when the learner does something with it
afterwards. A repeat of the same words is rereading, the low-utility technique.

---

## Design rules

### A. Prerequisite card during the lesson

1. **Do not rely on the card to catch the learner who lacks the prerequisite.** Those most in need avoid optional
   help (Aleven et al. 2003; Roll et al. 2011, where even feedback about help seeking did not reduce avoidance).
   Decide from what the learner has shown (the map, earlier answers, a one-line check) and, when a prerequisite is
   likely missing, teach it *in the lesson* as a short pre-training step before the part that leans on it
   (Mayer's pre-training, median d = 0.85, five of five tests). The card is for the rest.
2. **Show it at the moment of need, small, and one at a time.** On-demand help beat pushed help in the one direct
   test (Razzaq and Heffernan 2010, effect 0.35), and only for those who ask; each visible link is a decision that
   costs attention (DeStefano and LeFevre 2007). A card that appears for a few seconds without stopping anything
   is that kind of on-demand help. Evidence that a timed card is used more than a fixed button: **none found.**
3. **On return, give the cue, not just the position.** Resumption needs a cue to the suspended goal (Altmann and
   Trafton 2004: lag doubled; cues helped only with time to encode them). Return to the start of the sentence that
   was cut off, with the picture as it was, and one spoken line of where we were ("we were projecting b onto a,
   and we needed the dot product for this"). The side lesson should end by tying the prerequisite to that use.
4. **Keep the side lesson short**: the cost of an interruption grows with its length (memory, Trafton line of
   work). Preparing it ahead so it opens at once is consistent with all of this; no evidence argues against it.
5. Evidence thin: none of this was tested on a spoken, drawn explainer. Nothing measures how often a learner
   leaves a lesson for a side lesson and comes back better off.

### B. Panel at the end of a part

1. **Make Continue the obvious default and keep the list short** (three or four). Choice overload is weak on
   average (Scheibehenne et al. 2010) but grows when choosing is hard; a clear default removes most of it.
2. **Put one question to answer before the options** (or as the first option): a quick prediction or a one-line
   "which of these is true" about the part just seen. Retrieval beats re-exposure at a week (Roediger and Karpicke
   2006: d = 0.82 to 1.26) and is what exposes a gap the learner cannot see (Muller; Rozenblit and Keil). A
   question that may be skipped still helps, less (prequestions: g = 0.22 read vs 0.65 answered).
3. **Let the answer choose the re-explanation**, rather than a self-report ("explain again" after a wrong answer
   targets that gap: Nuckles et al. 2006; Wittwer and Renkl 2008).
4. **Do not count a tap on "Continue" as understanding.** Confidence rises the same whether or not learning
   happened (Muller and Sharma 2007).
5. Points, streaks, badges: no. The gamification effects are from classes and shrink with duration (Bai et al.
   2020); the motivational effects were not robust (Sailer and Homner 2020).

### C. "Explain again", always there

1. **Keep it; it is a pause plus a repair, and segmenting and pausing help even when rarely used** (Mayer and
   Chandler 2001; Hasler et al. 2007).
2. **Default to the moment, not a menu.** Pressed during a sentence, it should mean "this" (the sentence and what
   it points at), offering at most two or three alternatives from the current part. A menu of everything asks the
   learner to diagnose themselves, which they do badly (Section 4).
3. **Ask for the learner's attempt first, cheaply**: one tap on a guess or a sentence of their own, then the repair
   (Wittwer and Renkl: adapt to the learner's knowledge; Nuckles et al.: knowing it improved application).
   Optional, one tap, never a wall.
4. **The second explanation takes a different route**: another picture, a concrete case, or the likely wrong idea
   named and refuted (Muller et al. 2008: 0.79 and 0.83 over exposition; longer exposition did nothing). Never the
   same words again (rereading: low utility, Dunlosky et al. 2013).
5. **End with a check**, so the repair is tested, not just heard (testing effect).

### D. Acting on the picture

1. **Make interaction available and quiet** (implicit scaffolding: affordances and constraints, not instructions;
   Podolefsky et al. 2013). A hover shows a value; a draggable thing looks draggable. Nothing announces it.
2. **When the learner touches the picture, the voice pauses at the end of its phrase, and resumes on release with
   the state put back or a word about the change.** Following speech while manipulating is a dual task; narration
   is transient; pausing is the evidence-backed form of learner pacing. This does not make the tutor wait for the
   learner; the learner chose to stop.
3. **Constrain what can be dragged to what matters** (Lowe 2004: free novices explore the wrong features; Moore et
   al.: unguided use does cover most features, in a sim built for it).
4. **Expect few to use it, and do not count on it for learning.** Learner control has a near-zero average effect
   (Karich et al. 2014, g = 0.05); manipulation is "active", below "constructive" even in ICAP, and ICAP's ordering
   itself is contested (Thurn et al. 2023). Interactive diagrams beat static ones in some studies, mostly when the
   interaction was used to answer a question.
5. **A prediction the learner may make, but need not**: "drag it where you think it goes" while the voice goes on
   would be the constructive version, and a skippable question still helps a little (g = 0.22). Thin evidence for
   doing this in passing.

## Where the evidence disagrees with the plan

1. **Optional prerequisite help reaches the wrong learners.** The plan relies on a card the learner may click. The
   research on help seeking says the learners who need it most avoid it, and that training them out of it did not
   reduce avoidance. The stronger evidence (pre-training) is for the tutor deciding and teaching the prerequisite
   in the lesson when the learner is likely to lack it. The card is still worth having for the learner who does
   ask.
2. **"Pick what to explain again" relies on self-diagnosis, which is unreliable.** Confidence after a clear
   explanation does not track learning, and restudy feels better than retrieval while doing worse. A small
   question at the end of a part, whose answer picks the re-explanation, follows the evidence; a menu does not.
3. **"Interaction that never holds the explanation up" fits the evidence only if touching the picture pauses the
   voice.** Interaction that runs under continuing narration splits attention; there is no study of it, and the
   theory and the segmenting results both point to pausing. And the expectation that play will improve learning
   is weak: learner control averages near zero; the evidence favours interaction aimed at a question.

## Not found or not opened

- No study of a timed, dismissible card against a permanent help button.
- No study of manipulating a figure while narration continues.
- Altmann and Trafton's task is a control task, not learning; the transfer is my inference.
- Behind logins or not reached: Aleven et al. 2003 full text, Kester et al. 2001, Mayer's pre-training chapter,
  Hasler et al. 2007, Karich et al. 2014, St. Hilaire et al. 2024, Wittwer and Renkl 2008, Sailer and Homner 2020,
  the interactive-diagram LNCS chapter.
