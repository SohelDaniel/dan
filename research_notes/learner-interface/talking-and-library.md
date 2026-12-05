# Talking to the tutor, and a library of lessons: research notes

2026-12-05, for `reports/Learner interface audit 2026-12-05.md` (sections 2.5, 2.6, 3.4, 3.5, 4.9, 4.10, 5.7, 5.8).
Every source here was read as a search engine's summary of the page, not opened, unless it says "opened". Numbers
quoted from a summary are marked so in the report.

## Speaking against typing, with a tutor

- Litman, Rosé, Forbes-Riley, VanLehn, Bhembe, Silliman (2006), "Spoken versus typed human and computer dialogue
  tutoring", IJAIED 16:145-170. Two experiments, one with human tutors and one with a computer tutor. Changing
  from text to speech made large differences to learning gains and time with human tutors; with the computer
  tutor it made less difference. Figures not obtained.
  https://content.iospress.com/articles/international-journal-of-artificial-intelligence-in-education/jai16-2-04
- D'Mello, Dowell, Graesser (2011), "Does it really matter whether students' contributions are spoken versus
  typed in an intelligent tutoring system with natural language?", J Exp Psychol Appl 17(1):1-17. The abstract:
  results generally support equivalence of the two; highly motivated learners reported lower load and learned
  more when typing. https://pubmed.ncbi.nlm.nih.gov/21443377/
- A related AutoTutor study (24 participants, DOI 10.1080/07370024.2010.499850): learning gains on par for both
  and above a no-instruction control; speech recognition errors were unrelated to learning gains but were linked
  to how participants rated the tutor. Whether this is the same study as the 2011 paper was not confirmed.
- Hausmann and Chi (2002), "Can a computer interface support self-explaining?", Cognitive Technology 7(1):4-14.
  Through papers that cite it: spontaneous self-explanation is far more frequent when speaking than when typing.
  Chou and Liang (2009) found typed self-explanation could reach a similar share of good explanations. The
  original was not found. https://learntechlib.org/p/75180
- Ruan, Wobbrock, Liou, Ng, Landay (2016/2017): speech input 2.93 times as fast as a phone's on-screen keyboard
  in English (153 against 52 words a minute); corrected errors lower, errors left in slightly higher. A phone
  keyboard, not a laptop's.
- Dhakal, Feit, Kristensson, Oulasvirta (2018), "Observations on Typing from 136 Million Keystrokes", CHI: 168,000
  volunteers on a physical keyboard. The average speed (about 52 words a minute, from memory) was not in the
  summary read. https://userinterfaces.aalto.fi/136Mkeystrokes/

## Turn-taking and waiting

- Stivers et al. (2009), through secondary sources: the median gap between turns in conversation is near 200 ms
  across ten languages (239 ms given for English). https://arxiv.org/html/2404.16053v1 ,
  https://picovoice.ai/guide/voice-agents/voice-ux-latency-turn-taking/
- Stanford HAI (2022): voice assistants wait 700 to 1,000 ms of silence before they answer.
  https://hai.stanford.edu/news/it-my-turn-yet-teaching-voice-assistant-when-speak
- No peer-reviewed threshold for "how long a spoken answer may take" was found.

## Talking in front of other people

- Creative Strategies survey (2016), through press reports: 98% of iPhone owners had tried Siri; about 3% used it
  in public; 6% used any voice assistant in public (12% of Android users). Reports disagree on the figures (The
  Register gives 1.3%). Consumer assistants, not tutors; nothing found on students talking to a tutor in a
  library. https://fortune.com/2016/06/06/siri-use-public-apple/ ,
  https://www.theregister.com/2016/06/07/so_why_dont_people_talk_to_invisible_robots_in_public/

## What other tutors do

- Khanmigo: a microphone icon in the chat; after a short pause it shows the text of what it heard and carries on
  from that message. Reading its answers aloud is a separate feature.
  https://support.khanacademy.org/hc/en-us/articles/37785606729101
- OpenMAIC v1.1.0: microphone input (from `other-tutors.md`).
- Nothing found on what share of people use a voice mode where one is offered.

## Ways to hear a learner on a Mac

- macOS Dictation: started by its shortcut or by Edit > Start Dictation, into the text field that has the
  insertion point. An app built in Xcode gets the menu item by itself; removing it is done through an
  undocumented default (`NSDisabledDictationMenuItem`). Nothing found that speaks of a web view in particular.
  https://support.apple.com/guide/mac-help/mh40584/mac , https://developer.apple.com/forums/thread/768960
- Apple's Speech framework (`SFSpeechRecognizer`): on-device recognition where `supportsOnDeviceRecognition` is
  true; the limits on requests and length apply to the server path, not on-device (WWDC 2019, session 256);
  the user is asked to allow speech recognition. Developer reports of trouble: transcripts dropped at a new
  sentence with on-device set, error 1101 when offline dictation is not set up.
  https://developer.apple.com/videos/play/wwdc2019/256
- `SpeechAnalyzer` (macOS 26): Argmax's test on 12 hours of earnings calls: word error rate 14.0, against 15.2
  for Whisper base.en and 12.8 for small.en. A third-party test on LibriSpeech (clean read speech): 2.12%,
  against 3.74% for Whisper small. No test against Whisper large-v3-turbo on the same data.
  https://www.argmaxinc.com/blog/apple-and-argmax ,
  https://www.developersdigest.tech/blog/apple-speechanalyzer-vs-whisper-benchmark
- Inworld Realtime STT: by the second of audio; $0.10 an hour on its home page, $0.15 in a June 2026 press
  release and a competitor's table; a file endpoint and a streaming one. https://docs.inworld.ai/stt/overview
- A web view's own speech recognition (`webkitSpeechRecognition`) and microphone (`getUserMedia`): only dated
  and conflicting forum reports for macOS.
- Microphone permission and the signature: forum reports say a grant is tied to the app's signature, and an
  ad-hoc signature (a new one at every build) does not keep it. Not tested here.

## A library: what to come back to

- YouTube's home: "more than 70%" of time watched comes from its recommendations (Neal Mohan, CES 2018; reported
  as 70, "more than 70" and 75 by different outlets). Those are other people's videos.
  https://www.tubefilter.com/2018/01/11/youtube-most-watch-time-driven-by-recommendations/
- Dunlosky, Rawson, Marsh, Nathan, Willingham (2013), Psychological Science in the Public Interest 14(1):4-58:
  of ten study techniques, practice testing and distributed practice are rated high utility; rereading,
  highlighting, summarising, the keyword mnemonic and imagery for text are rated low.
  https://doi.org/10.1177/1529100612453266
- Cepeda, Pashler, Vul, Wixted, Rohrer (2006), Psychological Bulletin 132(3):354-380: 839 assessments of
  distributed practice in 317 experiments from 184 articles; the best gap between sessions grows with how long
  the thing must be remembered. The pooled effect was not in what was read.
  https://pubmed.ncbi.nlm.nih.gov/16719566/
- Not checked against any source, from memory: pictures seen once are recognised far better than words (Standing
  1973; Shepard 1967); the "articulation barrier" of an empty prompt box (Nielsen, 2023).
- Nothing found on what share of viewing a "Continue watching" row carries.
