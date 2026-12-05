# How comparable tutors and explainers are built (survey, 2026-12-05)

Format per claim: URL, then opened: yes / no. "not found" = I could not see it.

## NotebookLM (Google): Audio Overview, interactive mode, Video Overviews
- Audio Overview help page. opened: yes. https://support.google.com/notebooklm/answer/16212820
  - Playback: speed change (More menu), thumbs up/down, download. Pause/skip not mentioned on the page.
  - Customize at generation: format (Deep Dive, Brief = one speaker under 2 min, Critique, Debate), language (80+), length (Shorter/Default/Longer, English), a free prompt (topics, expertise level).
  - Interactive mode (launched Dec 2024, English only, only for newly generated overviews): choose Interactive, press "Join" while listening; the hosts "call on" you, you speak, they answer from your sources then resume. Warns of delay and glitches such as random speaker switches. Shared links cannot be interactive.
- Video Overviews (launched 2025-07-29): narrated slides, pulls images, diagrams, quotes, numbers from sources; you give focus, learning goals, audience. Player controls, chapters, interactivity: not found in the post. https://blog.google/technology/google-labs/notebooklm-video-overviews-studio-upgrades/ opened: yes
- Search snippets only: no join feature found for Video Overviews. https://techcrunch.com/2025/07/29/googles-notebooklm-rolls-out-video-overviews opened: no (search snippet only)

## OpenMAIC (Tsinghua THU-MAIC), open source
- https://github.com/THU-MAIC/OpenMAIC opened: yes. 45.8k stars (as shown on page). Node >= 20, pnpm.
- Topic or document -> an interactive classroom; AI teacher and classmates speak, draw on a shared whiteboard, spotlight effects, laser-pointer animation. Learner can "jump in anytime"; Q&A mode. Models set in openmaic.yml and in a settings UI; TTS voices customizable; a workbench sets the agent roster. Course generation runs on the server; offline HTML export plays without network.
- Player controls (pause, speed, timeline, chapters): not found on the README.

## TheoremExplainAgent (TIGER-AI-Lab)
- Planner agent + coding agent writing Manim; videos pre-rendered. https://arxiv.org/abs/2502.19400 opened: no (search snippet only). Star count: not found.

## OpenMAIC, more (opened: yes) https://raw.githubusercontent.com/THU-MAIC/OpenMAIC/main/README.md
- Slides with voice narration, spotlight and laser pointer, shared whiteboard, quizzes graded live, simulations, roundtable of agents with personas. Q&A mode: ask freely, teacher answers with slides/diagrams/whiteboard; v1.1.0 added chat about any slide element or whiteboard drawing; microphone input. Workbench opens the classroom full screen with Learn | Edit modes.
- Pause, resume, speed, scene list, progress bar in the classroom: not found in the README (it mentions only a playback state machine, idle/playing/live).

## ChatGPT Study Mode (July 2025)
- Review by a teacher. https://leonfurze.com/2025/07/30/first-impressions-of-chatgpts-study-mode/ opened: yes
  - Toggle at any point in a chat; short dot-pointed sections, follow-up questions, quizzes, saves year level/subject to memory; model choice inside Study Mode changes behaviour (o3 asks, GPT-4o mostly answers).
  - Complaints: several questions plus a quiz at once without waiting; flattery; easy to switch off.
- Other reviews (snippets): Edutopia, Inside Higher Ed ("still in the driver's seat"), Axios: opened: no (search snippet only). https://www.edutopia.org/article/putting-chatgpts-study-mode-through-its-paces/

## Gemini Guided Learning (Aug 2025) (opened: no, search snippets only)
- https://support.google.com/gemini/answer/16448384 ; https://blog.google/products-and-platforms/products/gemini/guided-learning-google-gemini/
- A mode picked at the bottom of the Gemini web app; step by step, probing questions; responses may include images, diagrams, YouTube videos, interactive quizzes with hints; flashcards and study guides on request.

## Khanmigo (Khan Academy)
- KQED MindShift. https://www.kqed.org/mindshift/66662/students-didnt-get-answers-from-khanmigo-they-didnt-want-its-questions-either opened: yes
  - Students tried to get answers; when it offered hints/questions most stopped using it. Researchers: "the answer is: not much." 18 Tennessee middle schools: gains no bigger than Khan Academy without the AI.
  - Changes: built into the lesson page rather than a separate tab; before an attempt it gives only a brief hint; after a wrong answer it appears and offers to work through it; schools can turn it off.
- Common Sense Media rating (snippet only, opened: no) https://www.commonsensemedia.org/ai-ratings/khanmigo : bias, maths errors.

## YouTube "Ask" on the watch page
- https://support.google.com/youtube/answer/14110396 opened: yes. Button below the video; suggested prompts ("summarize this video") or type; voice on TV; thumbs up/down; live streams cover about the last 10 min. Timestamps in answers: not on this page (a news snippet claims "direct timestamps", opened: no).

## Duolingo Max (snippets, opened: no)
- Video Call with Lily: spoken chat, remembers earlier calls, transcript afterwards, "no penalty for mistakes"; later push-to-talk, captions, post-call feedback. Explain My Answer made free for all on 2026-01-01 (per a review site). https://storylearning.com/duolingo-max-review ; https://blog.duolingo.com/video-call
- Review (low-authority): AI explanations sometimes wrong on grammar; off-topic prompts get redirected. https://dev.to/incubadora_6c1fc80706dda7/duolingo-max-gpt-4-worth-paying-for-in-2026-2o71

## Open source: question to Manim video (all pre-rendered, none has a learner player found)
- TheoremExplainAgent (TIGER-AI-Lab), ~1.5k stars, 203 forks. https://github.com/TIGER-AI-Lab/TheoremExplainAgent opened: yes. Planner + coder agents; command line only (generate_video.py); videos plus SRT subtitle; baseline videos downloadable. No learner interface, no interactivity.
- Code2Video (midikang), 1 star. https://github.com/midikang/Code2Video opened: yes. Knowledge point to Manim code; Vue 3 web UI for the operator: generation form, task status, video library (browse, play, download). Learner interaction: not found. Mentions a Critic agent doing layout refinement with "anchors" (production-time).
- generative-manim (marcelo-earth / 360macky): ~820 to ~944 stars by two listings, GPT-4o/Claude backends. https://github.com/360macky/generative-manim opened: no (search snippet only). Player: not found.
- manim-generator (makefinks): code writer plus reviewer loop. https://awesome.ecosyste.ms/projects/github.com%2Fmakefinks%2Fmanim-generator opened: no (search snippet only).
- "Math-To-Manim": no result found by search.

## DeepTutor (HKUDS)
- https://github.com/HKUDS/DeepTutor opened: yes (first 100k chars). 65.6k stars, 7.9k forks. Home with Chat (default, tools, attachments), Quiz, Solve ("worked reasoning"), Visualize (can render Manim with render_mode=manim_video), a Video Lesson capability, v1.7.0 added "narrated video lessons". Settings: providers, language models, task models, voice. Personas: reusable teaching style/voice/response policy; "Customize page" sets visible modes, skills, MCP, partners (TutorBot), starting prompts. Player controls: not found (only a YouTube player in Reading).

## Synthesis Tutor, Brilliant, Photomath (snippets only, opened: no)
- Synthesis Tutor (ages 5-11): adaptive, game-like, digital teacher guides lessons. Criticisms in reviews: overreliance on tech, weak for kids far behind or far ahead. https://brighterly.com/blog/synthesis-tutor-review ; https://www.unite.ai/synthesis-tutor-review
- Brilliant: interactive lessons; layout details not found; free plan limited lessons per day (app-store review). https://apps.apple.com/app/brilliant-learn-by-doing/id913335252
- Photomath: step-by-step solutions with animated explanations (TechRadar). https://www.techradar.com/computing/websites-apps/photomath

## Claude learning style (Aug 2025; snippets, opened: no)
- A "Learning" style in the style dropdown: Socratic questions; can be turned off any time; implemented as modified system prompts. Claude Code has Explanatory and Learning output styles (Learning pauses and leaves #TODO for the user). https://www.tomsguide.com/ai/claudes-new-learning-modes-take-on-chatgpts-study-mode-heres-what-they-do ; https://engadget.com/ai/anthropic-brings-claudes-learning-mode-to-regular-users-and-devs-170018471.html

## NotebookLM, reviews (snippets, opened: no)
- Video Overviews: "usefully informative but rather dull powerpoint presentations"; one AI speaker, slides with text and illustrations. https://www.techradar.com/ai-platforms-assistants/gemini/i-tried-using-notebooklms-new-ai-video-overviews-and-ended-up-with-some-usefully-informative-but-rather-dull-powerpoint-presentations
- Help page says voices and visuals are AI-generated and may contain inaccuracies or glitches; generation can take over 30 minutes. https://support.google.com/notebooklm/answer/16454555
- Interactive audio: Engadget says asking slowed the overview but the hosts folded the answer in; Google and VentureBeat warn of a pause after Join and awkward pauses. https://www.engadget.com/ai/googles-notebooklm-audio-overviews-will-now-let-you-call-in-with-a-question-210700150.html ; https://venturebeat.com/ai/notebooklm-updates-business-to-plus-more-audio-all-users-interact-with-ai-hosts/

## Math Academy (snippets, opened: no)
- Lessons are small modules (explanation, example, question) advanced with Continue; a fully worked example opens each knowledge point; slides in the introduction. https://notes.andymatuschak.org/Math_Academy ; https://pershmail.substack.com/p/math-academy-wants-to-supercharge
- Critics: procedural, little motivation or meaning; usually just one worked example before exercises; long worked examples tiring to read.

## Student and hackathon "AI whiteboard tutors" (not products with users; snippets and two pages)
- SolveWave (single developer, Gemini Live). https://dev.to/mohamed_ghareeb_d1dab4200/i-built-a-live-ai-math-tutor-you-can-interrupt-mid-sentence-290d opened: yes. Speak over it, it stops almost at once, an orange "Interrupted" flash for 900 ms confirms the interruption registered. No board.
- LiveClassroom (Product Hunt, beta). https://www.producthunt.com/p/liveclassroom/liveclassroom-beta-v1 opened: yes. Speaks, listens, draws a live canvas; pause/interrupt/replay as learner controls: not found (a maker says it can "pause for clarification" and "revisit an earlier step").
- Other hackathon projects (Neo, ChalkAI, Tutori, ALISA) on Devpost: opened: no (search snippet only). Mostly tldraw canvas plus a voice layer. No funded product with animation plus interrupt found.

## YouTube chapters (the reference player) 
- https://support.google.com/youtube/answer/12825599 opened: yes. Chapters are marks on the progress bar; the title shows while scrubbing; the chapter title sits above the bar and is clickable; list in the description. Creator rule (9to5Google snippet, opened: no): first timestamp 0:00, at least 3, each at least 10 s.

## Khan Academy player
- Speed 0.25x to 2x in a cogwheel, Transcript under the video (click a line to jump), CC captions. From a search summary of https://support.khanacademy.org/hc/tr/articles/204794840 ; opened: no (403). In-video questions: not found.

## Distill, "Communicating with Interactive Articles" (opened: yes) https://distill.pub/2020/communicating-with-interactive-articles/
- Play/pause/scrub lets readers set their pace (segmenting into bite-sized parts); interactive video lets the viewer take control while narration continues; "predict before reveal" (You Draw It); details-on-demand; do not repeat the same information in narration and graphics; one study: step layouts beat scrolling for comprehension.

## Scrollytelling / explorable (snippets, opened: no)
- Reader sets the pace is the main argument; scroll-hijacking is the main complaint; accessibility risks. Steppers give the author control of the animation between steps. https://medium.com/@zanarmstrong/why-choose-scrollytelling-steppers-155a59dd97fe ; https://redblobgames.com/x/2306-educ432 (critical of open sandboxes: guide the reader through main concepts).
- Bartosz Ciechanowski and 3Blue1Brown chapter/attention practice: not found (no page read). 3b1b FAQ https://www.3blue1brown.com/faq/ opened: no.
