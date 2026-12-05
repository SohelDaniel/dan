# Player controls, chapters and transitions: evidence notes

Research notes (web research, no code changed). Each claim: finding, citation, URL, opened yes/no.

## 1. How learners use player controls

- Kim, Guo, Seaton, Mitros, Gajos, Miller 2014, "Understanding In-Video Dropouts and Interaction Peaks in Online Lecture Videos", ACM L@S 2014, pp. 31-40. https://up.csail.mit.edu/other-pubs/las2014-juhokim-peaks.pdf (opened: yes, full text)
  - 862 videos, four edX courses, second-by-second logs.
  - Dropout rises with length: linear fit r=0.55; predicted dropout 53% for a 10-min video, 71% for 20-min. Mean 55.2% of sessions dropped out, 36.6% of those within the first 3% of the video.
  - Re-watchers drop out more (78.6%) than first-time watchers (48.6%); tutorials 61.3% vs lectures 54.1%.
  - Interaction peaks (spikes of replay/play): mean peak width 2.7% of video (median 9 s). Tutorials 4.1 peaks per video vs lectures 3.6.
  - Sample of 80 videos: 61% of peaks accompany a visual transition (e.g. talking head -> slide). Causes of peaks (all/lecture/tutorial): beginning of new material 25/30/12%; returning to earlier content 23/25/15%; tutorial step 7/0/30%; replaying a segment 6/7/1%; non-visual explanation (re-hearing) 39/38/42%.
  - Takeaway for design: re-watching concentrates at the start of new material and at section transitions.
- Gritz, Salih, Hoppe, Ewerth 2025, "From Formulas to Figures: How Visual Elements Impact User Interactions in Educational Videos", arXiv 2505.01753. https://arxiv.org/pdf/2505.01753 (opened: yes)
  - 25 videos (5-11 min), 8,180 sessions with a play event, 2018-2023: 40,012 pauses, 15,308 rewinds, 34,350 skips. That is about 4.9 pauses, 1.9 rewinds and 4.2 skips per session (my division of their totals).
  - States "recent studies found that learners barely use the pause function" (cites Biard et al. and Merkt et al.), and that system-determined pauses raised outcomes vs continuous video (Liu et al.) with no difference between system- and learner-determined pauses.
  - Pause effect of visual element type: p=0.009, partial eta^2=0.64 (more pauses at complex segments).
  - Cites Merkt, Hoppe, Bruns, Ewerth, Huff 2022 "Pushing the button: Why do learners pause online videos?" Computers & Education 176, 104355 (not yet opened).

## 2. Segmenting / pacing control

- Rey, Beege, Nebel, Wirzberger, Schmitt, Schneider 2019, "A meta-analysis of the segmenting effect", Educational Psychology Review 31, 389-419, doi 10.1007/s10648-018-9456-4. https://www.doi.org/10.1007/S10648-018-9456-4 (opened: no, search snippet only)
  - 56 investigations, 88 comparisons. Significant small-to-medium effects on retention and transfer; lower cognitive load; more learning time. Effects confirmed for system-paced segmentation. Larger retention gain for high prior knowledge than for low/none. Exact g values NOT yet confirmed.

## 3. Chapters / scaffolding

- Cojean & Jamet 2017, Computers in Human Behavior 74, 294-302, doi 10.1016/j.chb.2017.04.052: micro + macro scaffolding combined facilitates information seeking. (opened: no, snippet)
- Cojean & Jamet 2018, J Computer Assisted Learning, "The role of scaffolding in improving information seeking in videos": table of contents plus timeline markers made seeking efficient but gave less accurate mental representations of the video. (opened: no, snippet)

### Segmenting meta-analysis, numbers (opened: yes, full text of the author copy)
Rey et al. 2019 (as above), https://maria-wirzberger.de/wp-content/uploads/2019/01/Rey2019_Article_AMeta-analysisOfTheSegmentingE.pdf (opened: yes). Effect size is Cohen's d (small 0.2, medium 0.4, large 0.6).
- Overall: retention d=0.32 (SE 0.06, 67 effect sizes); transfer d=0.36 (56); overall cognitive load d=0.23 (20); learning time d=-0.92 (segmented takes longer; 19). Heterogeneity is large (Q significant everywhere).
- System-paced segmentation (the system inserts the break): retention d=0.42 (32 es, p<.001), transfer d=0.35 (30), cognitive load d=0.29 (10), learning time d=-0.87.
- Learner-paced segmentation (learner clicks to continue): retention d=0.19 (21 es, NOT significant, p=0.10), transfer d=0.45 (16, p<.001), cognitive load d=0.08 (n.s.), learning time n.s.
- Prior knowledge moderator (retention / transfer): none 0.29 / 0.31; low -0.12 (n.s.) / 0.17; high 0.73 / 0.51. Authors note the abstract: high-prior-knowledge learners benefited more for retention (opposite of their own hypothesis, which expected novices to gain more).
- Option to repeat the material: retention 0.14 (n.s.) with option vs 0.40 without; transfer 0.55 with vs 0.29 without.
- Option to manipulate sequence: retention 0.15 (n.s.) with vs 0.32 without; transfer 0.46 vs 0.45.

### Pacing control without use
- Hasler, Kersten, Sweller 2007, "Learner control, cognitive load and instructional animation", Applied Cognitive Psychology 21(6), 713-729, doi 10.1002/acp.1345. (opened: no, abstract and secondary reviews via search) Learner-paced groups (discrete segments, or stop/play buttons) scored higher with lower cognitive load than system-paced continuous animation, although the stop/play buttons were rarely used. A review in the same search says evidence on learner control in animations is mixed.
- Biard, Cojean, Jamet 2018, "Effects of segmentation and pacing on procedural learning by video", Computers in Human Behavior 89, 411-417, doi 10.1016/j.chb.2017.12.002. https://hal.archives-ouvertes.fr/hal-01783949 (opened: no, abstract via search). 68 occupational therapy students, 3 groups (non-interactive; interactive learner-paced; segmented system-paced interruptions). Segmented format best for procedural learning; recall no difference; pause button used very little when available.
- Spanjers, van Gog, Wouters, van Merrienboer 2012, Computers & Education 59, 274-280: 161 secondary students, 4 conditions (non-segmented, pauses only, darkening cue only, both): both pauses and cues contribute, differently. (opened: no, snippet; animation not video)
- Merkt, Ballmann, Felfeli, Schwan 2018, "Pauses in educational videos: Testing the transience explanation against the structuring explanation", Computers in Human Behavior 89, 399-410, doi 10.1016/j.chb.2018.01.013. Result NOT retrieved.
- Merkt, Hoppe, Bruns, Ewerth, Huff 2022, "Pushing the button: Why do learners pause online videos?", Computers & Education 176, 104355. Result NOT retrieved yet.

### Guo, Kim, Rubin 2014 (opened: partial)
"How Video Production Affects Student Engagement: An Empirical Study of MOOC Videos", L@S 2014, pp. 41-50, doi 10.1145/2556325.2566239. https://pg.ucsd.edu/publications/edX-MOOC-video-production-and-engagement_LAS-2014.txt (opened: yes, summary page only) and secondary summary (search): 6.9 million watching sessions, four edX courses; shorter videos much more engaging; recommendation to keep videos under 6 minutes (secondary source). Exact engagement-by-length numbers NOT confirmed by me.

## 3. Event boundaries (snippets only)
- Radvansky & colleagues' location-updating ("doorway") effect: forgetting is greater after a shift between locations/events than within one; account is that a boundary forces effortful updating of the event model. Zacks' Event Segmentation Theory: event models are updated at boundaries, often prediction errors. Sources seen as search results, opened: no: https://pmc.ncbi.nlm.nih.gov/articles/PMC5734104 , https://pmc.ncbi.nlm.nih.gov/articles/PMC4955252 . One study cited in the snippet: performing the event segmentation task gave better memory at 10 min to 1 month delays (not verified, no author named in snippet).

## 3 (cont.) Chapters, tables of contents, signaling
- Cojean & Jamet 2022, "Does an interactive table of contents promote learning from videos? A study of consultation strategies and learning outcomes", British Journal of Educational Technology 53(2), 269-285 (doi 10.1111/bjet.13164; HAL https://hal.archives-ouvertes.fr/hal-03616018). (opened: no, abstract via search). 57 higher-education students, 3 groups (no ToC / static ToC / interactive ToC). ToC boosted topic recall; interactive ToC led to more relevant reviewing; but reviewing was mostly timeline-driven and learners did not actively use the interactive ToC; no significant effect on memorization or comprehension.
- Interactive Learning Environments 2020 (a player with headings + ToC; authors not captured, scholar.lib.ntnu.edu.tw record "Development and evaluation of a video playing interface with headings and table of contents"; opened: no, snippet): headings and ToC helped remember structure, not detail; ToC may be detrimental for learning and navigation when learners had time to view the whole video, helpful when little time.
- Kim, Nguyen, Weir, Guo, Miller, Gajos 2014, "Data-driven interaction techniques for improving navigation of educational videos", UIST 2014, pp. 563-572, doi 10.1145/2642918.2647389. https://pg.ucsd.edu/publications/data-driven-educational-video-navigation_UIST-2014.txt (opened: yes, abstract only). Lab study with simulated tasks (LectureScape): participants rated interaction-data-augmented navigation efficient and useful; NO significant difference in task performance. Participant count not retrieved.
- Nielsen Norman Group, "Videos as Instructional Content: User Behaviors and UX Guidelines". https://www.nngroup.com/articles/instructional-video-guidelines/ (opened: yes). Qualitative study, 8 participants. Videos move at the creator's pace; participants paused and replayed repeatedly and found rewinding by clicks tedious. Recommends one short video per step; chapters / time markers on long videos (example: webinar player with chapter dots on the scrub bar); show video length up front; captions. 26% of views on NN/g's own video channel use subtitles (their own analytics).
- NN/g "Video and Streaming Media" (older article) https://www.nngroup.com/articles/video-and-streaming-media/ (opened: no, snippet): says linear playback is passive, recommends segmenting longer presentations into short chapters chosen from a menu.
- Signaling meta-analyses (snippets only, opened: no): Alpizar, Adesope, Wong 2020, Educational Technology Research and Development: signaling overall d=.38. Richter, Scheiter, Eitel 2016, Educational Research Review (text-picture signaling): transfer/comprehension r=0.17 [.11,.22], moderated by prior knowledge. Schneider, Beege, Nebel, Rey 2018 meta-analysis not retrieved. These are signaling inside a picture/text, not chapter headings.
- Mayer & Chandler 2001, "When learning is just a click away: Does simple user interaction foster deeper understanding of multimedia messages?", J Educational Psychology 93(2), 390-397. (opened: no, secondary description). Lightning animation, segments with a "Continue" button the learner clicks, vs continuous: segmented/continue-button condition learned better on transfer; per secondary review, no difference in mental-effort ratings. This is the closest published match to this product's "click Continue between parts" design.

## 4. Conventions
- YouTube keyboard shortcuts, official help page. https://support.google.com/youtube/answer/7631406 (opened: yes). Space or K play/pause; J back 10 s; L forward 10 s; Left/Right arrow back/forward 5 s (when the seek bar has focus); 0-9 jump to 0%-90%; Home/End start/end; , and . frame step when paused; < and > slow/speed; Ctrl+Left/Right (Win) or Option+Left/Right (Mac) previous/next chapter; C captions; F fullscreen; M mute.
- NotebookLM Video Overview player, official help. https://support.google.com/notebooklm/answer/16454555 (opened: yes). Controls listed: play button, speed menu (1x), playback slider to scrub forward/back, rewind and skip-forward buttons, full screen, good/bad video feedback. No chapters or captions mentioned on that page.
- YouTube chapters impact on watch time: only a blog-level number found (Influencer Marketing Hub, 2.96% vs 1.25% for videos under 20 minutes, metric and origin unstated), opened: no (snippet). NOT verified; do not rely on it.
- 3Blue1Brown: search found only the numbered series structure (Essence of Linear Algebra chapters 1..), nothing confirming recap or title cards at transitions. NOT confirmed.

## 1 (cont.) More interaction data
- Zhang et al. 2017, "Smart Jump: Automated navigation suggestion for videos in MOOCs", WWW'17 Companion, doi 10.1145/3041021.3054166. https://keg.cs.tsinghua.edu.cn/jietang/publications/WWW17-Zhang-et-al-Smart-Jump.pdf (opened: yes, abstract/intro). On average each user "jumps back" 2.6 times while navigating a course video; more than half of jump-backs are due to the "bad" position of the previous jump-back (users overshoot and jump again). Science courses jump back more from the first half of the video.
- Sinha, Jermann, Li, Dillenbourg 2014, "Your click decides your fate", arXiv 1407.7131 (opened: yes, partial): Coursera player logs play, pause, seek fwd/back, scroll fwd/back, rate change; 65,969 students' sessions in the data set (21,952 used for analysis). No per-control usage rates extracted.
- EPFL "MOOCs navigation explorer" news page (opened: no, snippet): "on average half of the learners just press play and watch". https://actu.epfl.ch/news/moocs-navigation-explorer/ (secondary; unverified).
- Glandorf, Fawzi, Kaeser 2026 (AIED 2026), arXiv 2604.04482 (opened: yes, abstract): 77 million video control events from 66 online courses; interaction peaks (pausing, skipping, rewinding) predictable from video content; no per-control numbers in the abstract.
- Merkt et al. 2018 (opened: no, highlights): two experiments with pauses in a longer video found NO effects in planned analyses. Merkt et al. 2022 (as cited by Gritz et al. 2025, opened: yes): pauses increased with perceived comprehension difficulty and at meaningful structural breakpoints.
- NN/g 8-participant qualitative finding of repeated pause/replay is in section 3 above.
- Monash "Is faster better? a study of video playback speed" (opened: no, snippet): random assignment to 1.0x vs 1.25x; no percent-of-users-who-change-speed figure found anywhere.

## 3 (cont.) Summaries and recaps between segments
- Wang, Wang, Mayer, Hu, Gong 2023, "Benefits of prompting students to generate summaries during pauses in segmented multimedia lessons", J Computer Assisted Learning 39(4), 1259-1273, doi 10.1111/jcal.12797. https://digitalcommons.memphis.edu/facpubs/19176 (opened: yes, abstract). Exp 1: segmenting helped retention, not transfer. Exp 2: writing summaries in pauses improved both. Exp 3: imagining or writing summaries improved retention and transfer; merely being GIVEN a summary improved retention only. No statistics in abstract.
- University of Twente student thesis (opened: no, snippet; low-grade source): reviews inserted between segments did not beat equal-length pauses.
- Progress indicators: only blog-level and unverified items surfaced (a commentary citing d=1.31 for a progress bar on perceived course structure, original not found; a learning-analytics claim that a progress bar increased completed exercises initially). Treat as unverified.
- Hypertext "lost in hyperspace" literature (snippets only): disorientation is reduced by structural aids such as headers; maps/outlines can have mixed effects (Stanton et al.).

## 4/5 (cont.)
- Jakob's law: https://lawsofux.com/jakobs-law/ and https://www.nngroup.com/videos/jakobs-law-internet-ux/ (opened: no, snippets). Principle only, no figure.
- Live / DVR players (vendor docs, opened: no, snippets): Vidstack https://vidstack.io/docs/player/api/live - live edge is a window; min DVR window default 60 s before seeking is allowed. Video.js SeekToLive button: clickable when behind live, indicator grey when behind, red at live. Resume-after-pause policy differs by vendor (Cloudflare resumes at paused point; Google Cast receiver resumes at live edge; Kaltura returns to live if pause exceeds DVR window). 
- NotebookLM Audio Overview interactive mode: "Join" lets the user ask a question and a host calls on them (Google help, snippet only, opened: no). Video Overview controls listed in section 4.
- "Generative Lecture" (arXiv 2512.21796; 8-student design study, 12-participant within-subjects study; opened: no, snippet): AI clone instructor over lecture videos. No finding on chapters/pause UI.
- Not found: Khan Academy, Coursera, edX player specifics at section transitions; 3Blue1Brown transition conventions; any published share of viewers using YouTube chapters or keyboard shortcuts; any study of players for live-generated lessons.
