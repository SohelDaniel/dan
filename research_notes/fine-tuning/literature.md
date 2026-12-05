# Fine-tuning for the lesson writer: what the literature says

Written by a research agent (Claude Sonnet, web search and page fetches only) for
`reports/Fine-tuning a model for Dan 2026-12-05.md`, then read by the session that wrote the report. That session
opened two of the papers again and found the numbers as given below: the production DSL fine-tune (arXiv
2604.09952: 68,000 pairs, 0.72 against 0.70, 1.3 s against 13.0 s, "may quickly become stale or misaligned
without retraining") and TutorBench (arXiv 2510.02663; it adds that models are weakest at examples and analogies,
32.8% on average, and at alternative solutions, 41.9%). Nothing else here was checked twice. The arXiv numbers
this file calls odd (2607, 2608, 2610) are ordinary for papers of July to October 2026; they stay under "not
verified" because nobody opened them. "About 25,000 tokens of prompt" below: measured later, about 28,000.

Written 2026-12-05. About 34 searches and page fetches.

Source marks:
- [opened] means the page was fetched and read through a fetch tool. That tool returns a short answer drawn from the page, not the raw text, so "opened" is not "read every table".
- [search summary] means only a search engine's snippet or summary was seen. Numbers from those are second-hand.
- "number not seen" means the figure was not on anything fetched.

Earlier work already in this project (ManimBench, ManimTrainer, SynCode, MultiPL-T, LIMA, "SFT memorizes, RL generalizes", Yue et al. and the rest) is not repeated.

---

## 1. How many examples a custom DSL needs

### Takeaway
No source seen draws a learning curve for a DSL in the 100 to 1,000 example range. The published DSL fine-tunes that work well use tens of thousands of pairs, mostly written by a strong model and filtered by a parser or compiler. Vendors say 50 to 500 examples show an effect, but that is for style and format, not for a new language. The one rigorous comparison of fine-tuning against retrieval (Microsoft) found retrieval reached parity on similarity and was better on unseen API names.

### Findings
- Microsoft, "A Comparative Study of DSL Code Generation: Fine-Tuning vs. Optimized Retrieval Augmentation" (2024, arXiv 2407.02742). 67k synthetic prompt/flow pairs to fine-tune Codex; 1,000 test pairs. Fine-tuning scored best on similarity; optimized retrieval reached parity. Both still produced syntax errors. Few-shot count was tested only at 5 and 20, with a "plateau" claimed beyond; no learning curve. The abstract and the body disagree on some hallucination numbers (abstract: retrieval lags by 1 point on API names, 2 on parameter keys; Table 4 shows +1.7 and +1.11 in retrieval's favour in one reading). Authors say retrieval helps with new, unseen API names. https://arxiv.org/html/2407.02742v1 [opened]
- Follow-up from the same group, "SLM Finetuning for Natural Language to Domain Specific Code Generation in Production" (2026, arXiv 2604.09952). About 68,000 NL/DSL pairs: roughly 22,000 curated by experts, 46,000 sampled from production flows; GPT-4 wrote most of the natural-language sides, experts proofread a sample. LoRA on Mistral 7B and other models. Against a GPT-4 retrieval baseline (similarity 0.70, 2.1% unparsed), fine-tuned Mistral 7B scored 0.72 and 1.8% unparsed. Latency P50 1.3 s against 13.0 s. No cost figures. The limitations section says fine-tuned models go stale as the domain changes and need retraining. https://arxiv.org/html/2604.09952 [opened]
- "Exploring different approaches to customize language models for domain-specific text-to-code generation" (2026, arXiv 2603.16526). Not DSLs but narrow Python domains (general Python, scikit-learn, OpenCV). About 21k exercises per domain written by GPT-4o and validated; StarCoder-1B and DeepSeekCoder-1.3B. LoRA gave the largest and most consistent gains; few-shot and retrieval were inconsistent and sometimes worse than the baseline (scikit-learn pass@1 for StarCoder: baseline 13.2, few-shot 3.9, LoRA 20.4). Training-set size was not varied. https://arxiv.org/html/2603.16526v1 [opened]
- RTLCoder (Verilog, arXiv 2312.08617). Over 27,000 instruction/code pairs from an automated flow; a 7B model reported to beat GPT-3.5 on the authors' benchmarks. Margins not seen. https://arxiv.org/abs/2312.08617 [search summary]
- CodeV, MG-Verilog (Verilog, 2024): both include dataset-size ablations; CodeV says performance generally rises with size, up to 100K, with one exception. Numbers not seen. https://arxiv.org/pdf/2407.10424 and https://arxiv.org/pdf/2407.01910 [search summary]
- Vendor guidance. OpenAI: the minimum is 10 examples; "improvements from fine-tuning on 50-100 examples"; start with 50 and evaluate. Quote from the page: "OpenAI is winding down the fine-tuning platform"; closed to new users, existing customers can create jobs until 15 December 2026. https://developers.openai.com/api/docs/guides/supervised-fine-tuning [opened]. Google Vertex AI: "for best results, provide at least 100 to 500 examples". https://docs.cloud.google.com/vertex-ai/generative-ai/docs/models/gemini-supervised-tuning-prepare [search summary]. Mistral and Together: not searched.
- Staleness. VersiCode (2024, arXiv 2406.07411): 300 libraries, 2,207 versions; models keep outdated version knowledge; GPT-4o reached Pass@1 70.44 on it against above 85 on HumanEval and MBPP. https://arxiv.org/html/2406.07411v1 [search summary]. A verified-lifting paper argues per-DSL fine-tuning is "often infeasible" because DSLs change faster than data can be collected (2406.03003) [search summary]. Nothing seen that measures how fast a fine-tune decays when its language changes.

### What this means here (inferences)
- 140 real answers plus 40 scripts is two orders of magnitude below what the working DSL cases used. To reach 20,000 or more pairs the owner would need a strong model to write them, and the checker as the filter. The keep rate of that pipeline is unknown; no keep rate was seen in any source above.
- Every pair would carry the language as it is today. The language is still changing here; each change makes part of a fine-tune stale. Retrieval or a prompt does not have that problem.
- The 25k-token prompt is the thing a fine-tune would replace. The Microsoft result suggests retrieval of relevant examples can match a fine-tune on similarity; this project already includes the whole language reference in every prompt.

### Not verified / gaps
- No learning curve for a DSL with fewer than 5,000 examples. No source on keep rates of compiler-filtered synthetic data. Mistral and Together guidance not read. Gemini's page was seen only as a snippet. IterGen and similar not read.

---

## 2. Distilling judgement-heavy behaviour into a small model

### Takeaway
Small models can be trained to match a frontier model on a rubric score, and sometimes beat it on that score, but the evidence comes from short single-turn math tutoring, judged by a rubric that a frontier model also wrote or applied. Nothing seen distils a long, planned, multi-modal explanation. Imitation studies warn that students copy style before substance, and that human raters are fooled by style.

### Findings
- "Training LLM-based Tutors to Improve Student Learning Outcomes in Dialogues" (AIED 2025, arXiv 2503.06424). Llama 3.1 8B fine-tuned on GPT-4o-written tutor turns (483 training dialogues; 3,080 utterances), then DPO on 9,662 preference pairs. GPT-4o rubric score out of 10: DPO model 9.37, GPT-4o 9.40, distilled-only 8.93, base 7.20. Human study: two annotators, 50 turns from 10 dialogues; rubric score human tutor 7.36, GPT-4o 8.07, DPO 8.55. Annotators barely agreed on correctness ranking (Kendall tau about 0.06). Limits stated by the authors: simulated students, math only, next-turn reward, GPT-4o both generated and judged. https://arxiv.org/html/2503.06424v1 [opened]
- MathTutorBench (EMNLP 2025, arXiv 2502.18940). Size did not buy pedagogy: scaffolding win rate Llama-3.1-70B 0.63, 8B 0.61, 3B 0.64, while problem-solving accuracy went 0.91, 0.70, 0.60. A math-only model solved well (0.88) and scaffolded almost not at all (0.06). A tutoring-tuned 7B (SocraticLM) scored 0.39 on scaffolding. LearnLM-1.5-Pro was the most balanced and the only one that held up over longer dialogues. A small reward model (Qwen2.5-1.5B) reached 0.84 accuracy at preferring expert over novice teacher replies; LLM-as-judge prompts stayed under 0.70. https://arxiv.org/html/2502.18940v2 [opened]
- "The False Promise of Imitating Proprietary LLMs" (ICLR 2024, arXiv 2305.15717). Crowd workers rated imitation models as competitive with ChatGPT; targeted tests showed the models copied style, not factuality; more imitation data did not close the gap; a stronger base model did. https://arxiv.org/abs/2305.15717 [search summary]
- ConvoLearn (2026, arXiv 2601.08950): Mistral-7B fine-tuned on a teacher-validated dialogue set. Numbers not seen. https://arxiv.org/pdf/2601.08950 [search summary]
- Answer-leakage studies (2026, e.g. arXiv 2604.18660): tutor-tuned open models leaked answers more (up to 40% for one math-tuned model); a bigger open model did not help; GPT-5 withheld answers more reliably. One setup tested. https://arxiv.org/pdf/2604.18660 [search summary]
- Google/Eedi: LearnLM (a tuned Gemini) drafting messages under expert supervision, exploratory RCT of 165 UK students: 66.2% against 60.7% on novel problems, 76.4% of drafts approved with no or tiny edits (arXiv 2512.23633). https://arxiv.org/abs/2512.23633 [opened]. A larger version with 1,179 students is reported as matching human tutors, 94.7% of drafts approved unchanged. https://www.the74million.org/?p=1041340 [search summary]. This is a large model tuned, not a small one distilled.

### What this means here (inferences)
- The best small-model tutor result seen is on a 10-point rubric a GPT-4o judge applies to one tutor turn. Here the unit is a whole lesson with a plan, a picture and 30-odd spoken sentences. That is a different and harder target and no source measures it.
- "Fraction of quality kept" for a judgement task was not found as a number anywhere; the nearest are rubric ratios like 9.37 against 9.40, which say little because the judge is near its ceiling.
- Imitation's lesson: whatever the owner or a judge sees first (tone, structure) will copy well; whether it explains correctly and in a good order will copy less well. The checker only tests structure.

### Not verified / gaps
- No study found that fine-tunes a small model to write multi-part explanations and measures learner gains. "Knowledge Distillation for Automated AI Tutor Evaluation" (arXiv 2607.10647) appeared in a search; it distils an evaluator, not a tutor, and was not read.

---

## 3. Grammar-constrained decoding

### Takeaway
Forcing a format can hurt reasoning when the format makes the model answer before it thinks, and can be neutral or helpful when it does not. A grammar that fixes structure but leaves strings and a free plan alone is the safe shape. Overhead is from negative (faster) to about 3x per token, depending on engine.

### Findings
- "Let Me Speak Freely?" (Tam et al., EMNLP 2024 industry, arXiv 2408.02442). GSM8K free text against JSON schema: GPT-3.5 75.99 vs 49.25; LLaMA-3-8B 75.13 vs 48.90; Claude 3 Haiku 86.51 vs 23.44; Gemini 1.5 Flash 89.33 vs 89.66 (flat). Last Letter, GPT-3.5: 56.7 vs 25.2, traced to JSON-mode writing the "answer" key before the "reason" key in 100% of outputs. Classification tasks improved under JSON (DDXPlus: Claude 33.8 to 52.0). Answering freely, then converting, matched free text. v3: gpt-4o-mini GSM8K 91.71 with a structured-outputs schema, 86.95 JSON mode, 94.57 free text. Limits: small models, a two-field schema, an LLM parsing answers; no large models. https://arxiv.org/html/2408.02442v3 [opened]
- CRANE (ICML 2025, arXiv 2502.09061). Explains why strict grammars hurt reasoning; adding rules that let the model reason first keeps both; up to 10 points over constrained and unconstrained baselines on GSM-symbolic and FOLIO. https://arxiv.org/abs/2502.09061 [opened, abstract]
- Grammar-Aligned Decoding (NeurIPS 2024, arXiv 2405.21047). Standard grammar-constrained decoding distorts the model's distribution; ASAp corrects it and gives more likely outputs. Numbers not seen. https://arxiv.org/abs/2405.21047 [search summary]
- JSONSchemaBench (2025, arXiv 2501.10868). Llama-3.1-8B: unconstrained 15 to 17 ms per token; Guidance 6 to 8 (skips forced tokens); LlamaCpp 27 to 30; Outlines 30 to 47 with 3.5 to 8 s compile; XGrammar on HF 0.12 to 0.30 s compile and about 65 to 67 ms per token. GSM8K: unconstrained 80.1%, Guidance 83.8, XGrammar 83.7, LlamaCpp 82.4, Outlines 81.6 (constrained all above, with schema-shaped output). Coverage of hard schemas ranged 0.03 to 0.41 across engines. https://arxiv.org/html/2501.10868v3 [opened]
- XGrammar (2024, arXiv 2411.15100): claims up to 100x faster grammar processing and near-zero end-to-end overhead when overlapped with GPU work. Abstract only. https://arxiv.org/abs/2411.15100 [opened, abstract]

### What this means here (inferences)
- The lesson language is a good fit for constrained decoding of structure: the verbs are few. The risk is the free English inside `Say:` and the order of plan before markup. If the grammar lets the plan come first, in free text, the CRANE case applies.
- Constrained decoding fixes syntax; the checker's other lints (said but not shown, layout) are semantic and would remain.
- Hosted frontier models cannot be given a custom grammar, so this is a local-model option only.

### Not verified / gaps
- Nothing seen on DSLs that mix code with long natural-language strings. IterGen, llguidance, and replies to Tam et al. from the structured-output vendors were not read.

---

## 4. Does a newer or bigger model teach measurably better?

### Takeaway
Yes, in some measurements. On TutorBench the newer GPT-5 beats GPT-4o by about 19 points, and thinking variants beat non-thinking by 3 to 4 points; Opus 4.1 beats Opus 4 by about 1 to 2 points. But all of this is rubric scoring by a model judge, and the top frontier models sit within a few points of each other. Size alone did not help pedagogy in MathTutorBench. The only learning-gain RCTs used a GPT-4 tutor with a heavily scripted prompt and a tuned Gemini; none compares model generations on real learning.

### Findings
- TutorBench (Scale AI, arXiv 2510.02663; 1,490 samples, LLM judge with per-sample rubrics, 16 models). Overall %: Gemini 2.5 Pro 55.65, GPT-5 55.33, o3 Pro 54.62, Claude Opus 4.1 (thinking) 50.78, Opus 4 (thinking) 49.71, Opus 4.1 47.40, Opus 4 45.46, Llama 4 Maverick 40.20, GPT-4o 36.12. Text-only: gpt-oss-120b 56.01, gpt-oss-20b 49.01, DeepSeek-R1 48.38. The judge (Claude Sonnet 4) agreed with humans 78% of the time, against 75% between human experts. No self-preference analysis. https://arxiv.org/html/2510.02663v1 [opened]
- LearnLM (Google, arXiv 2412.16429): experts preferred it by +31% over GPT-4o, +11% over Claude 3.5 Sonnet, +13% over Gemini 1.5 Pro. https://arxiv.org/abs/2412.16429 [opened, abstract]. Raters are Google-recruited; independence not checked.
- "Evaluating Gemini in an arena for learning" (arXiv 2505.24477): 189 educators role-played, 206 experts judged pairs; Gemini 2.5 Pro preferred in 73.2% of match-ups against Claude 3.7 Sonnet, GPT-4o and o3 (ties excluded). The educators who played students ranked Gemini and GPT-4o as equal; the experts put Gemini first. The authors note there are no widely accepted learning benchmarks. https://arxiv.org/abs/2505.24477v1 [search summary]
- MathTutorBench: no gain from 3B to 70B on scaffolding (see section 2). [opened]
- Kestin et al. (Scientific Reports, June 2025): crossover RCT, 194 eligible Harvard physics students; median post-test 4.5 for the AI tutor against 3.5 for active learning in class; effect size 0.63 (an underestimate by the authors' account); median time 49 minutes against 60 assumed. The tutor was GPT-4 with custom prompts and pre-written step-by-step solutions. Students rated the AI lesson higher on engagement (4.1 vs 3.6) and measured learning agreed. Caveats: authors were the instructors; ceiling effects; one course; retention not measured. https://pmc.ncbi.nlm.nih.gov/articles/PMC12179260/ [opened]
- Tutor CoPilot (Wang et al., arXiv 2410.03017): live tutoring, students 4 points more likely to reach mastery with the AI-assist; 9 points for students of lower-rated tutors. Sample reported as 900 tutors and 1,800 students in the preprint, over 700 and 1,000 in a later version. https://arxiv.org/abs/2410.03017 [search summary]
- Bastani et al. (PNAS 2025): close to 1,000 Turkish high-school students; unguarded GPT access made students 17% worse than control once taken away; a guard-railed tutor prompt avoided the harm. https://chibe.upenn.edu/publications/generative-ai-without-guardrails-can-harm-learning-evidence-from-high-school-mathematics [search summary]

### What this means here (inferences)
- The evidence for "newest teaches better" is real on rubric benchmarks across generations, small (1 to 2 points) between adjacent versions of one vendor, and not tied to learning. A single person's impression that the newest model teaches better is consistent with it but is not tested by it.
- Prompt design mattered more than the model in both RCTs. This matches the project's own heavy prompt.
- No source tests lessons that are drawn and spoken.

### Not verified / gaps
- No 2026 pedagogy benchmark was found that includes the newest Claude models. The TutorBench leaderboard page was not opened. The 2026 benchmarks that surfaced (ELBench arXiv 2608.09548, "Do LLM Tutors Actually Teach?" arXiv 2610.15692) were only seen as titles.

---

## 5. A cheap blind test by one person

### Takeaway
A learner's feeling of clarity is a weak guide to learning, so a one-person test of "which teaches me better" should be backed by a short quiz on each lesson, not only a preference. Preference between two lessons needs roughly 30 comparisons to detect a 75% preference and roughly 85 for 65%. A model judge from the same vendor as one candidate has a documented, but disputed, tendency to favour it.

### Findings
- Deslauriers et al. (PNAS 2019): in large physics courses, students in the active-learning class learned more but rated their learning lower than the students in a passive lecture by highly rated instructors. https://pubmed.ncbi.nlm.nih.gov/31484770/ [search summary]
- Muller, Bewes, Sharma and Reimann (2008, J. Computer Assisted Learning 24(2), 144 to 155): videos that discuss misconceptions taught more than ones that did not, tested before and after with mechanics concept questions. Only secondary summaries seen; the full text and any clarity ratings not seen. https://meadcj.github.io/posts/2023-11-13-saying-the-wrong-thing.html [search summary]
- Kestin et al. above: engagement ratings and learning moved the same way there, so feeling and learning are not always opposed. [opened]
- Bastani et al. above: students using unguarded AI were overconfident (Wharton summary; survey numbers not seen). [search summary]
- Self-preference. Panickssery et al. (NeurIPS 2024, arXiv 2404.13076): GPT-4 and Llama 2 can tell their own text from others at above-chance accuracy, and the strength of self-preference tracks self-recognition after fine-tuning. https://arxiv.org/abs/2404.13076 [opened, abstract]. "Are LLM Evaluators Really Narcissists?" (ICML 2026, arXiv 2601.22548): reports that evaluator uncertainty accounts for on average 89.6% of measured self-preference in four earlier studies, and only 51% of examples stay significant against a baseline. https://arxiv.org/html/2601.22548v2 [search summary]. Chen et al., "Do LLM Evaluators Prefer Themselves for a Reason?" (arXiv 2504.03846): harmful self-preference persists when the evaluator errs as a generator. [search summary]
- Pairwise against absolute. Mixed. One 2025 paper (Tripathi et al., cited in a search summary) reports pairwise preferences flipping in about 35% of cases against 9% for absolute scores in LLM judging; others claim pairwise is more stable. Original papers not opened. Position bias in pairwise LLM judging is well documented (e.g. arXiv 2310.01432, title only). [search summary]
- Sample size (my own calculation, not from a source; normal approximation to a two-sided sign test at alpha 0.05, 80% power, ties dropped): about 85 non-tied comparisons to detect a true 65% preference, about 30 for 75%. One-sided: about 67 and about 23. An exact binomial test needs a few more. A search result gives a different benchmark: with 100 pairs, 95% power only for 70% against 50%. Bradley-Terry over many items needs a separate calculation, not done. For one person, one pair is one lesson topic, so 85 pairs is 85 lessons read twice.

### What this means here (inferences)
- A self-run blind test is open to the exact illusion Deslauriers describes. Cheaper than 85 pairs: use fewer topics and quiz yourself a few days later on each, in order randomised, with model labels hidden.
- A Claude judge scoring a Claude-written lesson is the case the self-preference papers worry about. Whether the effect is real or an artefact of ability is disputed; the safe design is a judge from another vendor or a human.

### Not verified / gaps
- Muller 2008 and Deslauriers were not seen in full text. No data on the reliability of one person's pairwise preferences over days. The Tripathi et al. figures were not opened.

---

## Not verified (could not confirm, left out of the findings)
- Papers seen only as titles in results: arXiv 2607.10647, 2608.09548, 2610.15692, 2608.00515. Several have arXiv numbers later than normal and should be checked before citing.
- IterGen, llguidance, CAD-Coder, Text2CAD, Lean, Ansible fine-tunes, Mistral and Together vendor guides: not searched in this pass.
