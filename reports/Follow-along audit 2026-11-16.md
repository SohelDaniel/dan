# Follow-along audit

2026-11-16. The user's complaint: the visuals are right and the teaching words are right, yet the lessons are hard
to follow, where a 3Blue1Brown video "just connects". This note holds what was measured, what a second pass
corrected, what was built, and what was left alone. Claims are marked [read] (read at the source), [measured]
(measured here), or [unverified].

## 1. What was measured

On the 77 spoken answers in 47 recorded chats, and on a frame-by-frame replay of one four-minute lesson:

| | the tutor | 3Blue1Brown |
|---|---|---|
| a typical answer | 139 words, 8 sentences, about 50 s [measured] | 1,750 to 4,900 words per video (7 transcripts) [measured] |
| attention, as a topic | 1,681 words (lecture parts 4 to 6) | 4,897 words (one video) [measured] |
| "you" per 1,000 words | 11 | 16 to 26 [measured] |
| distinct content words per 140 spoken | 41 | 41 to 50 [measured] |
| gap between sentences, real voice | about 0.56 s, 1.5 s after a formula step [measured] | median 0.62 s, 21% of gaps at 1 s or more (`research_notes/Pacing/`) |
| speaking rate | 186 words a minute, clips with their silence [measured] | 205 speaking, 180 with silences |

- **The picture was the smallest thing on the stage.** In the lesson's last frame the formulas covered 25% of the
  window and the surface 5%. A plot under a band of formulas was left as little as 40% of a 494 px stage; a plane
  squeezed that flat shows stripes where the voice says "ellipses". About half of twelve other end frames were
  dominated by formulas in the same way (by eye).
- **A third of picture changes arrive at the end of their sentence.** Of 659 cued picture changes, 57% begin in the
  second half of the sentence and 33% with three or fewer words left. A morph blocks the next sentence until it
  lands, and then the sentence started at once; a new thing fades in for a second without blocking, so the next
  sentence began while it was still arriving.
- **Labels drew "x?Kx".** The label font (Arial Unicode) has no raised T.
- **Word for word the tutor is not denser than Grant**: the vocabulary rate is the same. He spends about three
  times the words on the one topic compared, and addresses the viewer about twice as often.

## 2. What the second pass corrected

The first report was checked again, by re-measuring and by an independent fact-check told to refute it.

- **"Nothing rests on a picture; speech fills 90%" was wrong.** It came from muted timing, which has no gap. The
  real voice leaves about 0.56 s between sentences (0.37 s of silence ends each Inworld clip, the engine adds
  0.15 s), close to Grant's 0.62 s median, and its speech share is about his. What holds is the narrower point
  above: a change cued late lands as the next sentence starts.
- **"Text identical to the narration is a well-replicated way to make a lesson worse" was overstated.** A
  meta-analysis of 57 studies found added text helps overall, mostly for low-prior-knowledge learners and
  picture-free material; with visuals the studies disagree [read]. For second-language learners subtitles helped
  (Lee & Mayer 2018) [read]. Viewers spend 40 to 45% of the time a subtitle is shown reading it [read], and one
  study of word-by-word highlighted captions found no gain and learners called the highlighting distracting
  [read]. The subtitles stay; they moved out of the picture's room.
- **Muller's result:** misconception treatments gained about twice the expository one (effect sizes 0.79 and
  0.83, N = 364) [read]. "Exposition teaches little" is not supported by anything read; and his longer exposition
  with added interesting material gained no more than the plain one [read]. Length alone buys nothing.
- **Grant Sanderson:** the 30-second "why should I care" rule is a Summer of Math Exposition judging criterion
  [read]; "a lot of it is just deciding what's worth saying in the first place" is his, 30 June 2026 [read].
  "Keep one or two examples central" was not found, and the naive-attempt-then-repair template is something he
  praised in one entry, not a recommendation. Both are withdrawn.
- **Pauses:** Fiorella & Mayer 2018 list "inserting pauses throughout the video" among things that did not help,
  resting on one study of automatic 3 s pauses (a null, not harm) [read]; Spanjers et al. found 2 s pauses made
  novices more efficient [read]. Nobody has tested beats under a second.
- **Picture size:** no study of relative size was found. The support for a large plot is Grant's practice (axes
  take 50 to 75% of his frame, `docs/3b1b-habits.md`) and the finding that novices look where salience is, so
  salience should match relevance (Boucheix & Lowe) [read].
- **Comparable systems:** TheoremExplainAgent takes 19 to 40 minutes a video and Code2Video 9 to 17 [read];
  layout is the lowest dimension for TheoremExplainAgent in seven of eight configurations [read]. The "60 against
  99" layout figure for Code2Video is from eight raters, and the same table has it level with 3Blue1Brown on a
  quiz [read].

## 3. What was built (branch `followable-lessons`)

Each with a test that fails on the old engine.

1. **Subtitles in a caption band under the video frame.** The window is the 1280x720 frame plus 110 px; the stage
   grew from 494 to 614 px tall. Nothing on the stage has to avoid the subtitles any more.
2. **The picture leads.** A plot keeps at least 60% of the stage (it was 40%); a taller band of formulas has the
   whole stage drawn smaller. Old engine: a plot under a 12-line block got 231 of 617 px; now 60%.
3. **The picture lands before the next sentence.** A line that changed the picture holds the next sentence until
   the stage has been still for 0.6 s (at most 1.6 s). On the replayed lesson: 265.4 s against 263.0 s with the
   real voice.
4. **A font fallback**: a character the first font file lacks comes from the next, matched in size.
5. **Bugs:** an interrupt during a staggered animation froze the stage (the old engine hangs on the new test); a
   slip like `{i+}` in an each-line threw and ended the server; the server now also survives an unhandled
   rejection.
6. **Exposure:** the playground and the MCP HTTP server listened on every network interface, and the MCP tools
   read any path a caller named. They listen on 127.0.0.1 now, and over HTTP `files` is refused.

Measured: unit tests 101 of 101 (21 + 14 + 11 + 55); `make check` 124 of 124; mean layout score over 52 scripts
97.5 to 99.6 (new placer). Three scripts dip lower at one half-second sample each, at the same moments the old
engine dipped (things in flight); every final frame scores 100. The real-chat replay is in `docs/history.md`.

## 4. What was left alone

**The lesson's shape in the prompt.** The first report proposed longer answers with a question first and a wrong
first attempt. The second pass does not support that as stated: the prompt already limits those moves to the
cases the evidence favours (a real misconception, a why whose obvious guess is wrong), and added length alone
gained nothing in Muller's study. No prompt or language line was changed. What the evidence would support testing:
an opening sentence that says why the question matters (the 30-second rule), and fewer ideas per answer rather
than more words. It needs an A/B the user watches, because the judge scores frames and cannot see time.

Not done, and worth doing: a watchdog for a voice stream that stalls mid-sentence (read in code, not reproduced);
an interrupted answer is generated to its end before the next question is sent; the python sandbox is a
deny-list; two old commits still contain a home-folder path (b89c781, ca4ffe6); `chat/server.mjs` has no tests.

## 5. Sources

- Adesope & Nesbit, verbal redundancy meta-analysis: https://rex.libraries.wsu.edu/esploro/outputs/journalArticle/Verbal-Redundancy-in-Multimedia-Learning-Environments/99900601157101842
- Redundancy review, 2023: https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2023.1148035/full
- Lee & Mayer 2018, second-language video: https://pure.uos.ac.kr/en/publications/fostering-learning-from-instructional-video-in-a-second-language/
- Subtitle reading time: https://journals.plos.org/plosone/article?id=10.1371%2Fjournal.pone.0199331 ; highlighted captions: https://arxiv.org/html/2307.05870v1
- Muller, Bewes, Sharma & Reimann 2008: https://eric.ed.gov/?id=EJ788046 ; Muller & Sharma 2007: https://openjournals.library.sydney.edu.au/IISME/article/view/6345/6984
- Summer of Math Exposition criteria: https://www.3blue1brown.com/blog/some1/ ; FAQ: https://www.3blue1brown.com/faq/ ; Dwarkesh Patel, 30 June 2026: https://www.dwarkesh.com/p/grant-sanderson-2
- Fiorella & Mayer 2018: https://ecrhub.org/publications/what-works-and-doesnt-work-instructional-video ; Spanjers et al. 2010: https://repub.eur.nl/pub/19682/201020040109.pdf
- Boucheix & Lowe: https://tecfa.unige.ch/tecfa/teaching/methodo/boucheix-lowe2012.pdf ; de Koning et al. 2009: https://nschwartz.yourweb.csuchico.edu/DeKoning%20et%20al._2009_attention%20cueing.pdf
- Guo, Kim & Rubin 2014: https://up.csail.mit.edu/other-pubs/las2014-pguo-engagement.pdf
- TheoremExplainAgent: https://arxiv.org/html/2502.19400 ; Code2Video: https://arxiv.org/html/2510.01174v1 ; Manimator: https://arxiv.org/html/2507.14306
- 3Blue1Brown captions (the seven transcripts measured: eigenvalues, linear-transformations, determinant, gradient-descent, neural-networks, fourier-transforms, attention): https://github.com/3b1b/captions
