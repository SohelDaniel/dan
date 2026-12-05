# Research notes: the pointer (teacher's finger)

## Manim defaults (opened: yes, https://docs.manim.community/en/stable/_modules/manim/animation/indication.html)
- Indicate: scale_factor 1.2, colour yellow, rate_func there_and_back; run_time not declared (Animation default 1 s).
- Flash: 12 lines, run_time 1.0, time_width 1.
- Circumscribe: shape Rectangle, time_width 0.3, run_time 1, fade_out False.
- ShowPassingFlash: time_width 0.1; run_time via kwargs (default 1 s).
- FocusOn: opacity 0.2, colour grey, run_time 2 (a shrinking spotlight circle).
- Wiggle: scale 1.1, n_wiggles 6, run_time 2.
- ApplyWave: run_time 2.

## Signaling meta-analyses (opened: no, search snippets only)
- Alpizar, Adesope & Wong 2020: 44 effect sizes, 29 studies, N=2726, d=.38 (Educ Psych Review? verify).
- Richter, Scheiter & Eitel 2016 (Educ Research Review): r=0.17, 95% CI [.11,.22], text-picture signaling, comprehension/transfer.
- Schneider, Beege, Nebel & Rey 2018, Educ Res Rev, doi 10.1016/j.edurev.2017.11.001: secondary page says g+ 0.53 retention, 0.33 transfer (unverified).
- Xie et al. 2021 J Comput Assist Learn 37(4), EMME meta-analysis, 25 studies: time to first fixation d=-0.83, fixation duration d=0.74, cognitive performance d=0.43 (via Emhardt 2023 summary; opened: no).

## Richter, Scheiter & Eitel 2016 (opened: no, search snippet of abstract/dataset page)
Signaling text-picture relations: comprehensive meta-analysis, Educ Res Rev 17, 19-36. r=0.17, 95% CI [.11,.22]; 27 studies, 45 comparisons, N=2,464. Moderated by prior knowledge (helps low-prior-knowledge learners); moderators also pacing, mapping, signal distinctiveness. https://b2find.eudat.eu/dataset/edf0e3e7-9eee-56de-9e2f-904511bfe462

## Eye movement modelling examples: dot vs spotlight vs circle (opened: yes, summary of earlier studies in a review)
Jarodzka, Holmqvist & Gruber 2017, J Eye Movement Research 10(1), "Eye tracking in Educational Science" https://pmc.ncbi.nlm.nih.gov/articles/PMC7141054
- Fish-locomotion study (Jarodzka, van Gog, Dorr, Scheiter, Gerjets 2013, Learning & Instruction 25:62-70; N=75, 3 groups): time to first fixation on relevant areas: spotlight 1236 ms, dot 1530 ms, control 1632 ms. Interpretation correct: dot 74%, spotlight 69%, control 67%. Gaze coherence with model: spot 15.10, dot 15.11, control 12.07.
- Infant seizure study: circle used instead of dot so as not to hide the twitching eye. Visual search 189 ms spotlight vs 274 circle vs 289 control; interpretation 60% / 53% / 50%.
- Review says: adding a gaze display to information-rich material may overwhelm novices (reason for the spotlight design that blurs the rest); only two studies compared gaze display designs directly; some EMME studies found no or negative effects, esp. for tasks needing little perceptual input.

## Emhardt et al. 2022, J Cognitive Psychology: teacher's gaze cursor and mouse cursor in video lecture (opened: no, search snippet; PDF 403)
N=124 novices, 2x2 (mouse cursor, gaze cursor) between subjects, business-process modelling lecture. No significant effect of either cursor on mental effort or learning. Gaze cursor made the teacher easier to follow (self-report); liked more when mouse cursor absent. https://research-portal.uu.nl/en/publications/what-is-my-teacher-talking-about-effects-of-displaying-the-teache/
- Related: CHI 2023 (Wagner et al., instructor proxies), 100 students: closer gaze to proxy position -> higher quiz scores (snippet only). https://www.uni-ulm.de/fileadmin/website_uni_ulm/iui.inst.100/1-hci/hci-paper/2023/CHIEA23_Wagner_ExploringInstructorProxies.pdf

## Boucheix & Lowe 2010, Learning & Instruction (opened: no, snippet): spreading-colour cue vs arrow cue vs none on piano-mechanism animation: colour cues -> better attention to relevant low-salience parts, higher comprehension than arrows or none; Exp 2: comprehension best when cues synchronised with animation events. Boucheix et al 2013 note that conventional visuospatial cueing in animations "too often lacks educational effectiveness", citing Lowe & Boucheix 2011 (secondary citation). https://tecfa.unige.ch/tecfa/teaching/methodo/boucheix-lowe2012.pdf (PDF unreadable via fetch)
- de Koning, Tabbers, Rikers & Paas 2009, Educ Psych Review 21(2):113-140, doi 10.1007/s10648-009-9098-7: cue functions = selection, organisation, integration; animations are transient so cues should be designed for animation (abstract only). Same group 2010 L&I: cued parts looked at more often/longer, but no effects on visual search or cognitive load.

## Motion / perception
- Abrams & Christ 2003 Psychol Sci "Motion onset captures attention" (PMID 12930472): onset of motion (not motion per se) captures; moving letters among static items had no advantage, newly-moving items did. Franconeri & Simons 2003 Percept Psychophys 65:... "Moving and looming stimuli capture attention": translating and looming capture, receding does not; 2005 reply: capture by motion without onset exists. (opened: no, snippets) https://pubmed.ncbi.nlm.nih.gov/12930472/ , https://link.springer.com/article/10.3758/BF03206486
- Cue timing: facilitation at cued location for SOA < ~200-300 ms; beyond ~300 ms inhibition of return. Exogenous orienting alone in first ~150 ms. (snippets of Sereno/Pratt etc.; opened: no) https://engineering.purdue.edu/SerenoLab/publications/2000_PandP ; https://en.wikipedia.org/wiki/Inhibition_of_return (Wikipedia, secondary)
- Smooth pursuit: targets above ~30 deg/s need catch-up saccades (from a patent document, weak source; not confirmed in primary). Gegenfurtner et al 2003 J Vision 3:865 (opened: no).

## Practitioner: laser pointer (blog/university guides, not research; opened: no, snippets)
- Inside Higher Ed GradHacker "Rethinking laser pointers": hard to hold steady; twirling dot looks nervous; point for a moment, switch off; don't talk while moving; use slide animation (arrow/circle) instead. https://www.insidehighered.com/blogs/gradhacker/rethinking-laser-pointers
- Univ. Waterloo guideline: laser pointer one of the most misused aids; frequent use suggests talk too detailed. https://ece.uwaterloo.ca/~dwharder/Presentations/Guidelines/PresentationSkills/Aids/

## Material Design 1 motion (opened: yes) https://m1.material.io/motion/duration-easing.html
Mobile ~300 ms; entering 225 ms, leaving 195 ms; >400 ms feels too slow; desktop 150-200 ms; tablet +30%; simple/short-distance transitions shorter. Standard easing cubic-bezier(.4,0,.2,1), decelerate (0,0,.2,1) for entering.

## Manim (opened: yes) https://docs.manim.community/en/stable/_modules/manim/animation/indication.html
Indicate: scale 1.2, there_and_back, yellow; run_time default of Animation (1 s). Flash: run_time 1.0, 12 lines. Circumscribe: run_time 1, time_width 0.3, rectangle, fade_out False. ShowPassingFlash: time_width 0.1. FocusOn: opacity 0.2, run_time 2. Wiggle: scale 1.1, n_wiggles 6, run_time 2.

## Later additions
- Manim GL (3b1b's own engine, opened: yes, https://raw.githubusercontent.com/3b1b/manim/master/manimlib/animation/indication.py): FocusOn run_time 2, opacity .2; Indicate scale 1.2 there_and_back; Flash run_time 1, flash_radius .3; ShowPassingFlash time_width .1; VShowPassingFlash time_width .3; FlashAround time_width 1, stroke 4, yellow; WiggleOutThenIn 6 wiggles, run_time 2; ApplyWave run_time 1. Not found: any 3b1b statement on pointers (the video "How I animate 3Blue1Brown", https://www.3blue1brown.com/lessons/manim-demo/, not opened). That 3b1b uses no pointer is my knowledge of the videos, not sourced here.
- Alpizar, Adesope & Wong 2020, ETR&D 68(5):2095-2119, doi 10.1007/s11423-020-09748-7: d=.38, 44 effects, 29 studies, N=2726 (opened: no). QIC summary: prior knowledge and dynamic-vs-static moderator results inconsistent across the meta-analyses (snippet).
- Smooth pursuit (Wikipedia, secondary, opened: yes): above ~30 deg/s catch-up saccades needed; pursuit latency 90-150 ms; voluntary saccade latency 200-250 ms. https://en.wikipedia.org/wiki/Smooth_pursuit
- Reading moving text (snippets): Valsecchi, Gegenfurtner & Schuetz 2013 (J Vision): drifting text read by alternating pursuit and saccades; gliding text read slower than static (Czech catalogue record, snippet only). Not found: any study giving comprehension cost vs speed in deg/s.
- Animated vs static banners (Rettie et al., UCLan; snippet): animated banners more disruptive, most harmful during reading-for-comprehension. 2024 picture-book eye-tracking study: irrelevant animation lowered preschoolers' comprehension; relevant animation did not (snippet; J Eye Movement Res / PMC11651708 not opened). A web "skill-wiki" claim of -38% reading speed has no primary source: do not use.
- Gaze-contingent pointer (Tampere, Spakov, snippet): continuously showing the lecturer's gaze path may be distracting; proposes a pointer that appears at a fixated spot; larger pointer reduces effect of tracker jitter. https://webpages.tuni.fi/utacs_history/gasp/resources/ea2648-spakov.pdf
- Pointing agent (Mayer lab, snippet): onscreen agent making specific pointing at the narrated part -> better learning and more attention to relevant material than general/no gestures. Deictic gestures in real video lecture (Educ Inf Technol 2022, children+young adults): learning improved both groups. Pi et al 2020 "Instructor presence in video lectures: Eye gaze matters, but not body orientation" (Comput Educ) exists; not opened. Pi 2017/2019 not found/confirmed.
- Alibali & Nathan: pointing is the most frequent grounding act of a math teacher; used to link abstract relations to concrete referents (2004 ICLS single-teacher study; 2011 chapter; opened: no). Hold duration of pointing: not found.
- Murch (secondary blogs only): eye trace is 7% of his cut weighting (emotion 51, story 23, rhythm 10); blink-sync claim unverified. https://nofilmschool.com/2016/11/6-rules-good-cutting-according-oscar-winning-editor-walter-murch
- Khan Academy: no study found. Zhang, Guo, Son et al 2025 compared watching a hand drawing vs moving cursor; both beat control (abstract fragment; https://link.springer.com/article/10.1007/s10648-025-10067-7, opened: no).
  Corrected 2026-12-06: the paper is in Memory & Cognition 53(1), doi 10.3758/s13421-024-01526-7; more in `research_notes/motion-taste/pointing.md`.
- Cue-target timing: facilitation for SOA <200-300 ms, IOR beyond ~300 ms (snippets).

## Not found
Primary text of Schneider 2018 (secondary: g+ .53/.33, unverified); Pi 2017/2019; Xie 2017; Xie 2021 full text; Sauter 2022 gaze-laser distance (PDF unreadable); Emhardt full text (403); cue-type breakdown (arrow vs colour vs spotlight vs pointer) in any meta-analysis; deg/s speeds at which comprehension of a followed target drops; attentional dwell time numbers (~ attentional blink 200-500 ms: not searched); a ceiling on pointer moves per minute; pointing-hold duration; dot vs ring-held comparison; Khan Academy facts.
