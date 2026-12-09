# Sources for the lesson audit of 2026-12-09

Reading notes of two research agents, as they wrote them (2026-12-09). "(opened)" means the page was fetched and
read; "(snippet)" means only a search result's summary was seen. Figures marked DERIVED are arithmetic, not a
source's. Nothing here was checked a second time.

---

## A. Research notes: pauses, TTS, metaphors, density, definitions, self-correction, Inworld markup

Marks: (opened) = page fetched and read; (snippet) = search result summary only.

### 1. Pauses and pacing
- Rey et al. 2019 meta-analysis of the segmenting effect: 56 investigations, 88 comparisons; small-to-medium effects on retention and transfer; effects confirmed for system-paced segmentation; learners with high prior knowledge gained more on retention; two proposed mechanisms (the slight pause lowers load; segmenting cues structure). https://www.doi.org/10.1007/S10648-018-9456-4 and https://is.tuebingen.mpg.de/publications/rey2018segmenting (snippet)
- Mayer's chapter reports a median d around 0.76-0.79 for segmenting; I could not tell which chapter gives which figure. Boundary conditions given: complex material, fast pace, inexperienced learners. https://www.cambridge.org/core/books/multimedia-learning/segmenting-principle/37240877DDA0362355ADB39936027982 (snippet)
- Transient information effect: spoken words vanish, so pauses or learner control are the standard remedy (Leahy and Sweller 2011 is the foundation; not read). A 2021 Frontiers study says interrupting the flow helps whatever the reason for the pause. https://frontiersin.org/articles/10.3389/fpsyg.2021.771394/full (snippet)
- Narrated video: a 2018 study (Biard and colleagues, cited second-hand) found pacing helped only when the pauses were system-determined; another study found system-determined pauses beat continuous video but did not differ from learner-determined pauses. A review reports learners barely use a pause button. https://escholarship.org/content/qt70s0949g/qt70s0949g.pdf (snippet)
- Narration speed: Murphy et al. (231 undergraduates) found little effect on comprehension up to 2x video speed; mirrored on-screen text hurt regardless of speed; a 2024 Educational Psychology Review article says the speed effect depends on audio-only versus audio-visual. Normal speech is about 150 wpm; comprehension decline is reported from about 275-300 wpm (secondary summaries). https://castel.psych.ucla.edu/wp-content/uploads/sites/111/2022/03/Applied-Cognitive-Psychology-2021-Murphy-Learning-in-double-time-The-effect-of-lecture-video-speed-on-immediate-and.pdf and https://link.springer.com/article/10.1007/s10648-024-09917-7 (snippet)

What this supports: segmenting with pauses between ideas helps, most for complex, fast material and novices; system-inserted pauses appear to help about as much as learner-chosen ones, and learners under-use pause buttons, so a built-in beat after a new idea is defensible. Not supported by anything I found: a specific pause length (seconds) after a definition; effects of a pause of 1-2 s inside a continuous narration (the segmenting studies use segment-level pauses, often learner-paced "continue" buttons). I did not find a study of silence after key statements in live lecture or video that I could cite.

### 2. TTS and learning
- Voice principle: Mayer's early reviews found human voice beat machine voice (median d about 0.78, three of three experiments). https://www.cambridge.org/core/books/multimedia-learning/personalization-voice-and-image-principles/97F9B31362E6491806A4718FECCADE3D (snippet)
- Modern voices weaken it: Craig and Schroeder 2017 found a modern TTS voice gave higher transfer than classic TTS and a human voice; other work found a human voice raised humanness and engagement ratings but not learning; Davis et al. 2019 found modern TTS about equal to human recording. https://unpaywall.org/10.1016%2Fj.compedu.2019.103605 (snippet) (details from one search summary, not verified at the source)
- A 2022 study of an enthusiastic Alexa TTS voice in multimedia learning exists (Education and Information Technologies); I could not open it (redirect). https://link.springer.com/10.1007/s10639-022-11255-6 (snippet)
- No meta-analysis of neural TTS and the voice principle turned up. Nothing found on pause placement in synthetic speech and comprehension.

What this supports: a good modern synthetic voice is probably not a learning penalty; engagement or perceived humanness may still differ. Not supported: any claim that expressive or "enthusiastic" neural voices improve learning; any rule about pause placement in TTS.

### 3. New terms and metaphors
- Glynn's Teaching-With-Analogies has six steps: introduce the target, cue the analogue, identify features, map similarities, say where the analogy breaks, draw conclusions. Analogies are called double-edged: unmapped or stretched features create misconceptions (camera-eye example). https://www.csun.edu/science/books/sourcebook/chapters/10-analogies/teaching-analogies.html (snippet)
- A recent geoscience paper advises an explicit check that the source domain is understood and relevant relations are mapped. https://www.mn.uio.no/geo/om/organisasjon/geodidaktikk/forskningsartikler/2025-the-earth-is-like-poster.pdf (snippet)
- Gentner structure mapping: the searches returned nothing on it. Not sourced here.
- "Explain a term when it first appears" is not backed by a specific study I found (the pre-training principle is the nearest relative; I did not look it up).

What this supports: a metaphor needs its mapping stated and its limits flagged (Glynn). Not supported: any effect size for an ungrounded metaphor for a technical quantity; the "first appearance" rule beyond general analogy guidance.

### 4. Teaching probability density
- A study of university students' understanding of pdfs (Journal of Statistics and Data Science Education, 2021) found uniformly poor understanding; common errors were labeling the vertical axis "probability," "count," or "frequency." https://informahealthcare.com/doi/full/10.1080/26939169.2021.1933658 (snippet; the page refused my fetch)
- Bridging probability and calculus: 31% of students who mastered the definition of a pdf did not identify f as a density function. https://arxiv.org/pdf/1808.08115 (snippet)
- Physics education work finds many students do not connect density to the probability of finding a value between x and x+dx. https://arxiv.org/pdf/1509.04081 (snippet)
- Density can exceed 1, so height cannot be probability (lecture notes). https://www.lancaster.ac.uk/~prendivs/accessible/math230/math230_notes.tex/Ch2.S4.SS1.html (snippet)
- 3Blue1Brown, "Why 'probability of 0' does not mean 'impossible'" (Probabilities of probabilities, part 2, April 2020): the lesson page I opened has only metadata (follows the binomial part; introduces probability density functions). https://www.3blue1brown.com/lessons/pdfs (opened). Third-party summaries say it uses a dartboard where every exact point has probability 0 yet the dart lands somewhere, and an infinitely thin slice has zero area. https://www.pbs.org/video/making-probability-mathematical-j4iv8k (snippet). I could not obtain a transcript, so I cannot give its picture sequence step by step.
- The "standard route" (histograms with shrinking bins, probability per unit, area as probability) is common textbook practice, but I found no source in this session that I can cite for it.

What this supports: reading height as probability is a documented, common misconception, and "vertical axis = probability" is the specific error. Not supported: that any one picture sequence beats another; the video's exact sequence.

### 5. Worked instance versus definition
- Concreteness fading (concrete, then iconic, then abstract): Fyfe and Nathan 2018 sharpen the theory and define the terms. https://scholarworks.iu.edu/dspace/items/f1ea5994-0d9f-4215-abec-152a03149277 (snippet). The Fyfe, McNeil, Son and Goldstone 2014 review did not surface; my memory is that it found support with a thin evidence base. NOT verified.
- Tall and Vinner 1981: concept image (the whole mental structure) can differ from the concept definition; examples that never exhibit a feature, such as a sequence never reaching its limit, build an image that conflicts with the formal definition. https://wrap.warwick.ac.uk/id/eprint/507 (snippet)
- Example-first versus rule-first: individuals differ in a stable tendency toward exemplar learning or rule abstraction (McDaniel et al. 2014), and rule learners transferred better analogically in one study; an older report found no difference between rule-example and example-only groups. https://www.ncbi.nlm.nih.gov/pubmed/23750912 (snippet); https://apps.dtic.mil/sti/pdfs/AD0745718.pdf (snippet)

What this supports: a path from instance toward the general statement (fading) is the best-motivated order; a reference holding only instances risks a concept image that is too narrow (Tall and Vinner, indirect). Not supported: a direct experiment showing that a study panel holding only instances harms transfer; a verdict on example-rule versus rule-example; "both" as the best reference is my inference, not a finding.

### 6. A tutor that corrects itself
- Self-correction preserved a chatbot's credibility and perceived expertise, and was read as a good-faith mistake, though trust did not fully recover for some people (preprint, social chatbots). https://arxiv.org/pdf/2606.19286 (snippet)
- LLM apology study, 162 participants: explanatory apologies generally preferred, rote least; for hallucinations no type was significantly preferred; trust was not directly measured. https://arxiv.org/html/2507.02745v1 (opened)
- A robot study reports 84% said trust rose when the robot acknowledged an error and apologized. https://arxiv.org/pdf/2403.14293 (snippet)
- A tutoring-chatbot study with planted errors (177 learners): less-trusting learners caught more errors. https://www.eurekalert.org/news-releases/1106876 (snippet)

What this supports: acknowledging an error plainly with a brief reason is not shown to hurt, and a rote apology is liked least. Not supported: any study of teacher or AI tutor self-correction and learning outcomes or perceived competence; "restate the fact plainly, no apology" as better than apologizing (untested here; it is an inference). A learner's discouragement at a tutor blaming its own wording has no direct source.

### 7. Inworld TTS markup (official docs)
- Pauses: `<break time="1s" />` or milliseconds; up to 20 breaks per request (extras ignored), each at most 10 s; works for streaming, non-streaming and WebSocket. A break does not change delivery: an active steering instruction continues after it. The page states no latency or stability cost. https://docs.inworld.ai/tts/capabilities/pause-controls.md (opened)
- Emphasis: capitalise a word or syllable, or wrap a word in single asterisks; double asterisks are read aloud. https://docs.inworld.ai/tts/best-practices/generating-speech.md (opened)
- Style/emotion: a free-form bracketed instruction before the text, English only, supported on inworld-tts-2 only; inworld-tts-2-flash ignores it. Instructions persist until changed or `[reset]`. Conflicting or text-mismatched instructions give unpredictable or degraded output. Non-verbal tags (`[laugh]`, `[sigh]`, `[breathe]`) work on both; unrecognised bracket names are treated as instructions; older models may read tags aloud. https://docs.inworld.ai/tts/capabilities/audio-markups (opened)
- Stability: `deliveryMode` STABLE, BALANCED (default), CREATIVE, on inworld-tts-2 only. Optional automatic style (`REASONING_ON`) adds a short step so first audio comes slightly later, and never blocks synthesis. Text normalisation adds slight latency. (opened, both pages above)
- Punctuation also shapes pauses: periods give natural pauses, commas shorter ones. (opened)
- A third-party post claims some paralinguistic tags produced silence; may be outdated. https://dev.to/sm1ck/inworld-tts-paralinguistic-tags-dont-work-heres-what-does-50pj (snippet)

What this supports: precise silence is available via break tags with no documented cost; emphasis by capitals or single asterisks; steering only on the full tts-2 model, with a documented first-audio delay only for the automatic reasoning option. Not verified: model names tts-1 and tts-1.5 and their markup support; any measured latency numbers.

---

### B. Fast first part of a lesson: research notes (2026-12-09)

Legend: (opened) = I fetched and read the page; (snippet) = search-result text only. Figures marked DERIVED are my arithmetic, not a source's.

### 1. Two-speed designs
- Talker-Reasoner (fast conversational "Talker" plus slow planning "Reasoner" sharing a memory): shown only in a qualitative sleep-coaching case study; no user metrics, no satisfaction or outcome measurement, latency motivates it but is not measured. https://arxiv.org/html/2410.08328v1 (opened)
- Failure modes the authors report: the Talker answers from a stale belief if the Reasoner has not updated; the two drift out of sync; the Talker can answer an easier question than the one asked; they made the Talker wait for the Reasoner in planning phases. Same source (opened)
- ConvFill: a 135M to 1.7B-parameter local "talker" trained to fill while a frontier "reasoner" works; abstract claims millisecond-level first response, accuracy within 6.3% of the frontier reasoner, and a live study (18 participants, Apple M2) rating it "significantly more responsive". No figures for satisfaction or trust beyond that. https://arxiv.org/abs/2511.07397 (opened abstract only; the PDF body was unreadable)
- micro-LM early response: an 8M to 30M on-device model writes the first 4 to 8 words, a cloud model continues; the committed prefix cannot be taken back, so they compare ways to recover when the cloud disagrees; users reportedly prefer recovery that feels integrated over visibly repaired. https://aclanthology.org/2026.emnlp-main.141.pdf (snippet; PDF unreadable). Closest published match to the worry about contradiction.
- Fillers with an LLM voice agent (VR, 54 participants, Llama 3.1 8B, delays 1.5/4/6.5 s): with no filler, delay hurt perceived response time, engagement, competence, willingness to reuse. Spoken natural fillers ("Hmm, let's see") plus a thinking gesture improved perceived response time at 4 s and 6.5 s but did NOT improve engagement/competence; spinner-plus-sound did nothing. 65% ranked natural fillers best for future use. Authors suggest staying under 4 s. https://arxiv.org/html/2507.22352v1 (opened)
- A cited study found voice agents that use fillers were seen as less intelligent. https://arxiv.org/html/2507.22352v1 related-work claim via search summary (snippet)
- Edge-cloud serving papers (Synera, speculative edge-cloud decoding) are about throughput and cost, not user satisfaction. (snippet)

Supports: a fast opening hides wait in voice contexts; a committed, unrevisable opening is the known risk; the only published mitigation is recovery wording. Does NOT support: any measured gain in learning, trust or outcome from a small-model first part of a lesson. No study found of a fast opening later contradicted by a slow plan (NOT SUPPORTED either way).

### 2. Waiting tolerance
- Nielsen: 0.1 s feels instant, 1 s keeps flow, 10 s is the attention limit; over ~10 s show progress, and for unknown work show running progress (named items) rather than a bare spinner. https://www.nngroup.com/articles/response-times-3-important-limits/ (opened)
- Controlled study, 240 people, GPT-4o chat, first-token delay 2/9/20 s: 2 s answers were rated LESS thoughtful than 9 s (p=.008) and 20 s (p=.040); 9 s rated more useful than 2 s; no effect on trust, workload or behaviour; 29%/61%/80% noticed the delay (creation task). About 31% read delays as deliberation. Caveats: no stakes, no progress cues, one model. https://arxiv.org/html/2604.06183 (opened)
- Visible "thinking" displays: showing no thinking read as low effort; displays shape expectations. https://arxiv.org/pdf/2601.16720 (snippet)
- "Worth the Wait" (response time and streaming) exists; findings not seen. https://arxiv.org/pdf/2611.33050 (snippet, reference list only)

Supports: waits of 35 to 70 s are well past Nielsen's 10 s and past the 4 s VR suggestion; a quick answer is not penalised, and short waits do not hurt trust in text chat. Does NOT support: any threshold for a spoken, animated lesson, nor that partial content beats a progress display (not found).

### 3. Anthropic latency facts
- Fast mode: up to 2.5x output tokens/s on Opus 5.5 (and Fable/Mythos 5.2), at premium price ($8 in / $40 out per MTok for Opus 5.5); gain is on output speed, NOT time to first token; different speed means a prompt-cache miss. https://platform.claude.com/docs/en/build-with-claude/fast-mode (opened)
- Effort: five levels; Opus 5.5 and Haiku 5.5 default to medium, others high; effort is a signal not a budget; lower effort thinks less on hard problems; Sonnet 5.5 can run "thinking: between_tools" (no up-front thinking) at low/medium/high; Haiku 5.5 allows thinking disabled at high or below. Changing top-level effort mid-conversation can invalidate cache; per-message effort keeps it. https://platform.claude.com/docs/en/build-with-claude/effort (opened)
- Anthropic's latency page names Haiku 5.5 the fastest tier and gives no numbers. https://platform.claude.com/docs/en/test-and-evaluate/strengthen-guardrails/reduce-latency (opened)
- Prompt caching: 5-minute default, 1-hour optional (2x write price); improves TTFT for long prompts but the doc gives no TTFT numbers; a `max_tokens: 0` request pre-warms the cache with no output; minimum cacheable 512 tokens on 5.5-generation models. https://platform.claude.com/docs/en/build-with-claude/prompt-caching (opened, first 100k chars)
- Independent: Artificial Analysis, Sonnet 5.5 at max effort: time to first answer token ~239 to 258 s by provider (reasoning included); lower-effort figures not obtained. https://artificialanalysis.ai/models/claude-sonnet-5-5/providers (opened). Summary of their pages: Haiku-class ~110 to 240 tok/s, Sonnet ~80 to 127, Opus ~97; non-reasoning TTFT about 1 to 1.5 s (older gen). https://artificialanalysis.ai/models/creators/anthropic (snippet; generations mixed, treat as rough).
- Not found: a published TTFT for a 46k-token prompt, cold or cached, for any tier. NOT SUPPORTED by any source.

### 4. Local small models
- llama.cpp Apple Silicon table, LLaMA-7B Q4_0, prompt processing pp512 / generation tg128 (t/s): M1 8-core GPU 118 / 14; M2 10-core 180 / 22; M3 10-core 187 / 21; M1 Pro 16-core 266 / 36; M2 Pro 19-core 341 / 39; M3 Pro 18-core 342 / 31; M3 Max 40-core 760 / 66. https://github.com/ggml-org/llama.cpp/discussions/4167 (opened; old build, 7B not 8B; attention slows at long context, so real long-prompt rates are lower).
- DERIVED: a 46k-token prompt at 118 to 187 t/s is about 250 to 390 s on a base M1/M2/M3 with no cache. Even a 16k prompt is 90 to 140 s. A 1B to 3B model would be roughly 2 to 5x faster (unmeasured). Prompt prefix reuse in llama-server helps only after the first run. Memory: KV cache for an 8B model is about 4 GiB at 32k in f16 (about 1 GiB with a 4-bit cache), on top of ~5 GB weights (snippet). https://dev.to/plasmon_imp/q4-kv-cache-fit-32k-context-into-8gb-vram-only-math-broke-209k (snippet)
- Windows iGPU/CPU: no like-for-like pp numbers found; an unsourced blog estimate of 8 to 12 t/s prompt eval on Iris Xe (implausibly low or CPU-only; treat as unreliable). https://zenvanriel.com/ai-engineer-blog/local-ai-integrated-graphics-vulkan-offload/ (snippet). NOT SUPPORTED.
- Long-context ability: on RULER, Qwen3-4B/8B and Llama-3.1-8B hold up at 32k (e.g. 95.0% at 4k to 87.3% at 32k for Llama-3.1-8B), while some models collapse; this is retrieval, not following a DSL. https://arxiv.org/pdf/2605.07731 (snippet)
- DSLs: grammar-constrained decoding gives syntax validity cheaply; its accuracy gain falls from ~2.7% in low-data to under 1% in high-data settings; LoRA fine-tuning gives consistently higher accuracy than few-shot/RAG for domain text-to-code. https://arxiv.org/pdf/2206.10668 and https://arxiv.org/pdf/2503.01675 (snippet); grammar masking for DSL modelling: https://arxiv.org/html/2407.06146v2 (snippet). No source tests a 46k-token DSL prompt on a 1B to 8B model.
- Licences (secondary blog sources only, verify the licence files): Qwen3-4B Apache 2.0; Phi-4-mini MIT; Gemma 3 under Gemma Terms of Use (conditions); Llama 3.2 community licence (700M-user clause, attribution); Mistral Small 24B Apache 2.0. Q4 sizes ~2.5 to 3.3 GB for 4B models. https://tech-insider.org/phi-4-mini-vs-gemma-3-vs-llama-3-2-2026/ (snippet)

Supports: local prompt processing of a 46k prompt is minutes on base laptops, so (c) cannot ship the full prompt unless the prompt is cut by an order of magnitude or fine-tuned in. Does NOT support: any claim that small models follow this DSL reliably (untested anywhere).

### 5. Small vs large as tutors
- Fine-tuned small models can match larger ones on programming-error explanation quality (40k-example set), but raw small models are weaker. https://arxiv.org/html/2507.05305v1 (snippet)
- Small models using explanation-and-analogy for math showed consistently limited pedagogical effectiveness. https://ceur-ws.org/Vol-4296/paper5.pdf (snippet)
- Sub-2B models as decimal tutors reproduce documented misconceptions. https://aclanthology.org/2026.aimecon-wip.51.pdf (snippet)
- No study found of small-writes-first, large-corrects tutoring. NOT SUPPORTED.

### Biggest unknowns
Whether any quick first part leaves learners better or worse off; TTFT of a 46k prompt per tier; local speed on Windows iGPUs; whether any small model handles this DSL.
