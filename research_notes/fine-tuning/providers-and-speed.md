# What is on offer: fine-tuning, prices, constrained output, fast hosts, local Apple Silicon

Written by a research agent (Claude Sonnet, web search and page fetches only) for
`reports/Fine-tuning a model for Dan 2026-12-05.md`, then read by the session that wrote the report. That session
opened three of the pages again and found them as described: OpenAI's page on fine-tuning (existing customers may
create jobs "until December 15, 2026"), Claude Code's page on prompt caching (a `-p` run is the main
conversation: one hour on a subscription, five minutes on an API key; the cache is "effectively scoped to one
machine and directory"), and the llama.cpp table (base M5: 722.79 and 31.88 tokens a second, a row marked with a
yellow square the page does not explain). Nothing else here was checked twice. Where these notes say "a
25k-token prompt": measured later, the tutor's prompt is about 28,000 tokens and a chat's first request about
41,000 (`internal-counts.md`).

Research date: 2026-12-05. Marks: [opened] = I fetched and read the page (some pages were long and only the first part was read; noted). [search summary] = only a search engine's snippet or summary. Provider pages are mostly undated; where a date is visible it is given.

## 1. Fine-tuning on offer

Takeaway
- No current Claude model is fine-tunable anywhere I could verify. Bedrock's own table lists only Claude 3 Haiku, which is reported retired (2026-09-10). Anthropic's API has no fine-tuning page that I found.
- OpenAI fine-tuning is closed to new users; existing customers may create jobs until 2026-12-15, on gpt-4.1 / 4.1-mini / 4o-era models only.
- The live options are open models: Together (LoRA and full, many current small models), Google Gemini SFT on Vertex, Bedrock Nova and Llama. Whether weights can be taken away is stated by none of the pages I read, except mlx-lm (local). So independence from a vendor means training an open model yourself.

Findings
- Bedrock fine-tuning table: Anthropic only Claude 3 Haiku (us-west-2). Also Nova Micro/Lite/Pro/2 Lite, Llama 3.1 8B/70B, 3.2 1B/3B/11B/90B, 3.3 70B. No Claude 4.x or 5.x. https://docs.aws.amazon.com/bedrock/latest/userguide/custom-model-supported.html [opened]
- Claude 3 Haiku end of life 2026-09-10 on Bedrock (an AWS blog notice, per the snippet). https://aws.amazon.com/blogs/machine-learning/fine-tune-anthropics-claude-3-haiku-in-amazon-bedrock-to-boost-model-accuracy-and-quality [search summary]
- Anthropic pricing page lists Claude on Vertex (Google managed) and Bedrock but says nothing about tuning. https://platform.claude.com/docs/en/about-claude/pricing [opened]
- OpenAI: SFT and DPO on gpt-4.1 and gpt-4.1-mini; vision fine-tuning on gpt-4o; no reinforcement fine-tuning mentioned on the page; no example-count guidance on the page; "eligible existing customers can create new training jobs until December 15, 2026". https://developers.openai.com/api/docs/guides/model-optimization [opened]
- OpenAI prices per 1M tokens (training / input / output): gpt-4.1 $25 / $3 / $12; gpt-4.1-mini $5 / $0.80 / $3.20; gpt-4o-mini $3 / $0.30 / $1.20. "Fine-tuning is closed to new users." For comparison the page's base gpt-4.1-mini is $0.40 / $1.60, so a tuned mini costs 2x base. Stored completions / distillation: not on the pages read. https://developers.openai.com/api/docs/pricing [opened]
- Google Vertex Gemini: SFT only on that page. Models: Gemini 3.8 Flash, 3.5 Flash, 3.5 Flash-Lite, 3.1 Flash-Lite, 2.5 Pro / Flash / Flash-Lite. Recommends "at least 100 to 500 examples", JSONL in Cloud Storage, an "adapter size" setting. Nothing about exporting weights. Tuning price not found. https://docs.cloud.google.com/vertex-ai/generative-ai/docs/models/gemini-use-supervised-tuning [opened]
- Together: LoRA on 31 models, full fine-tuning on 10 (Qwen3.5 / 3.6, Gemma 4 31B, gpt-oss 20B and 120B, Llama 4 Scout / Maverick, DeepSeek V4 Flash, Llama 3.3 70B, Mixtral). SFT context 16k to 131k tokens, DPO 12k to 65k. Training price per 1M tokens: $0.34 to $0.38 for Qwen3.5 0.8B to 9B and Llama 3.1 8B; $1.05 to $1.16 for Qwen3.5 27B, Gemma 4 31B, Mixtral; minimum job $4. (The pricing page has two tables with unlabeled LoRA/full; I could not tell which is which.) Serving price of a tuned model and weight download are not on these pages; "some models can be fine-tuned but cannot be deployed as dedicated endpoints". https://docs.together.ai/docs/fine-tuning-models and https://www.together.ai/pricing [opened]
- Fireworks: managed SFT and DPO "no longer accept new jobs"; a migration guide points to a newer training product. LoRA rank 1 to 128, or full; deployed on a dedicated deployment. Prices, weight download, serverless LoRA not on the page. https://docs.fireworks.ai/fine-tuning/fine-tuning-models [opened]
- Groq: LoRA inference for enterprise customers only, only Llama 3.1 8B. Price: ask sales. https://console.groq.com/docs/lora [opened]
- Tinker (Thinking Machines): LoRA only, open models 1B to 1T+, metered per million tokens (prefill / sample / train); reports that adapters can be downloaded. The official pricing page was not opened. https://tinker-docs.thinkingmachines.ai/tinker/ [search summary]
- Local: mlx-lm LoRA / QLoRA on a Mac; see section 5.

Not verified
- Any Anthropic first-party fine-tuning; Claude tuning on Vertex.
- Mistral (docs URL returned 404), Cohere, OpenPipe, Predibase, Nebius, Baseten, Bedrock Nova prices, Gemini tuning price.
- Weight download on Together, Fireworks, Vertex; serverless LoRA at base price anywhere (the one case I could check, Groq, is enterprise only).
- Tinker price and its weight export (secondary sources only).

## 2. Hosted prices

Takeaway
- Cheap Claude option: Haiku 5.5 at $0.10 in / $0.50 out per 1M tokens (prompts up to 100k tokens). A 25k-token cached prompt read there is $0.01 per 1M, so about $0.00025 per answer for the prompt plus about $0.0005 for 1,000 output tokens. The same answer on Opus 5.5 is about $0.005 (cache read at $0.20 per 1M) plus $0.02 for 1,000 output tokens, plus thinking tokens (billed as output). These are my arithmetic from list prices, not measured bills; they ignore cache writes and the roughly 30% more tokens that 4.7+ tokenizers make.
- The owner's own use goes through a Claude subscription, where the dollar price is not what is charged; plan usage limits apply instead.
- Claude Code docs say the main conversation, including `claude -p`, gets a one-hour cache on a subscription within plan usage, and a five-minute cache with an API key.

Findings (all per 1M tokens; Anthropic page undated, read 2026-12-05; https://platform.claude.com/docs/en/about-claude/pricing [opened])
- Fable 5.2: $8 in, $40 out; 5-minute cache write $10, 1-hour write $16, read $0.20. Fable 5 / 5.1: $10 / $50.
- Opus 5.5: $4 / $20; write 5m $5, 1h $8; read $0.20 (0.05x). Opus 5 and 4.5 to 4.8: $5 / $25, read $0.50.
- Sonnet 5.5: $2 / $10; write 5m $2.50, 1h $4; read $0.10 (0.05x). Sonnet 5: $2 / $10 (the planned rise to $3 / $15 was cancelled). Sonnet 4.6: $3 / $15.
- Haiku 5.5: $0.10 / $0.50 up to 100k-token prompts, $0.50 / $2.50 above; write 5m $0.125, 1h $0.20, read $0.01. Haiku 4.5: $1 / $5.
- Batch API: 50% off input and output, stacks with caching; not with fast mode. Fast mode (Opus 5.5 $8 / $40; up to 2.5x output speed).
- Cache multipliers: 5m write 1.25x, 1h write 2x, read 0.1x on most models. Minimum cacheable prompt 512 tokens for Opus 5.5, Sonnet 5.5, Haiku 5.5. Default TTL 5 minutes; 1h via `ttl`. https://platform.claude.com/docs/en/build-with-claude/prompt-caching [opened, first 100k of 155k characters]
- Claude 4.7 and later tokenizer produces about 30% more tokens for the same text (same pricing page).
- Claude Code: cache is prefix-based; the system prompt is the first layer, and changing it, the model, or (on older models) the effort level invalidates everything after. The system prompt flag text matters: "different `--append-system-prompt` text on the resume" changes the prompt. Main conversation incl. `-p` runs: 1 hour TTL on a subscription within plan usage; 5 minutes on API key or usage credits; settable with `promptCacheTtl` / `CLAUDE_CODE_PROMPT_CACHE_TTL`. Cache is scoped to machine and directory in practice. `claude -p "hello" --output-format json` shows `usage.cache_creation` to confirm. https://code.claude.com/docs/en/prompt-caching.md [opened]
- OpenAI small models (input / output): gpt-5.4-nano $0.20 / $1.25; gpt-5-nano $0.05 / $0.40; gpt-5.4-mini $0.75 / $4.50; gpt-5-mini $0.25 / $2; gpt-4.1-mini $0.40 / $1.60. https://developers.openai.com/api/docs/pricing [opened; undated]
- Google (paid, standard): Gemini 3.5 Flash-Lite $0.30 / $2.50; 3.1 Flash-Lite $0.25 / $1.50; 3.8 Flash $0.75 / $3.75 until 2026-12-31, then $1.50 / $7.50; cache read $0.03 on 3.5 Flash-Lite; batch about half. https://aistudio.google.com/docs/pricing [opened, first 100k of 112k characters]

Not verified: exact thinking-token volume per answer for each model; Claude Code's own request shape for a `-p` run with a long appended prompt (only the general rules above); real subscription limits.

## 3. Structured output and grammar-constrained decoding

Takeaway
- No hosted frontier API I read accepts a custom line-based grammar for ordinary text output except OpenAI (custom tools, Lark or regex) and Fireworks (GBNF). Anthropic is JSON Schema only. Cerebras is JSON Schema only.
- OpenAI's grammar is attached to a custom tool call, so the model would have to emit the whole lesson as the tool's input; the page does not say which models support it, or how it streams. Treat it as a candidate to test, not a known fit.
- Locally, llama.cpp takes GBNF directly (server `grammar` field), which fits a line-based language. Streaming is not discussed on the pages read, though a llama.cpp server streams by design (not verified here).

Findings
- Anthropic structured outputs: `output_config.format` with `json_schema` only; strict tool use uses the same pipeline; no recursive schemas, no `oneOf`; works with streaming but JSON is complete only at the end; first request with a new schema is slower, compiled grammar cached 24 h; changing the format invalidates the prompt cache. Models: Haiku 5.5, Sonnet 5.5, Opus 5.5 and others. https://platform.claude.com/docs/en/build-with-claude/structured-outputs [opened, first 100k of 114k characters]
- OpenAI: custom tools can be constrained by a context-free grammar in Lark or regex syntax (Rust regex syntax); unsupported: lookarounds, lazy modifiers, some Lark features; a too-complex grammar may be rejected; page names no supported models and has no streaming note for grammars. https://developers.openai.com/api/docs/guides/function-calling [opened]
- Fireworks: `response_format {"type":"grammar","grammar":...}` with GBNF, "all fireworks models support this"; streaming and limits not addressed. https://docs.fireworks.ai/structured-responses/structured-output-grammar-based [opened]
- Cerebras: JSON Schema strict mode (token-level constrained decoding); regex and grammar not supported; streaming not stated. https://inference-docs.cerebras.ai/capabilities/structured-outputs [opened]
- llama.cpp: GBNF in CLI and server; JSON schema converted to GBNF; "performance gotchas" with some repetition forms. No llguidance mention; streaming and prompt-cache interplay not covered on that page. https://github.com/ggml-org/llama.cpp/blob/master/grammars/README.md [opened]
- mlx-lm: no native grammar support confirmed; third-party libraries exist (an llguidance-based processor in a Rust port, a Swift package). https://docs.rs/crate/mlxrs/0.1.0/source/src/lm/structured.rs [search summary]

Not verified: Together and Groq grammar support (Groq page only links to a structured-outputs page I did not open); OpenAI streaming of grammar-constrained tools; Ollama grammar and KV-cache behaviour; mlx-lm prompt cache (I know `mlx_lm.cache_prompt` exists from memory; not checked).

## 4. Fast hosts for open models

Takeaway
- Hosted speed for gpt-oss-120b is 470 to 1,800 tokens per second depending on host; a 1,000-token answer would take about 1 to 2 seconds. That is much faster than Opus with long thinking, but none of these hosts serves a customer's own tuned weights on a self-serve tier that I could verify.
- The practical routes for a tuned model are a dedicated deployment on Together or Fireworks, or enterprise LoRA on Groq (8B only).

Findings
- Groq production list: gpt-oss-120b 500 tokens/s, $0.33 in / $0.71 out; gpt-oss-20b 1,000 tokens/s, $0.17 / $0.36; Llama 3.1 8B 560 tokens/s and Llama 3.3 70B 280 tokens/s (price: contact sales). https://console.groq.com/docs/models [opened]
- Artificial Analysis (independent) for gpt-oss-120b: Cerebras about 1,650 to 1,790 tokens/s, SambaNova about 700 to 735, Groq about 470, Fireworks about 97 (snapshot varies). https://artificialanalysis.ai/ja/models/gpt-oss-120b/providers [search summary]
- Aggregator prices for gpt-oss-120b (input / output per 1M): SambaNova $0.22 / $0.59, Groq $0.33 / $0.71, Cerebras $0.35 / $0.75. https://www.requesty.ai/blog/gpt-oss-120b-api-providers [search summary; an aggregator, conflicts only in that it is not the vendors' pages]
- Cerebras pricing page showed no per-token prices in the text I got. https://www.cerebras.ai/pricing [opened]
- Together serverless: Qwen3.5 9B $0.17 / $0.25 per 1M. https://www.together.ai/pricing [opened]

Not verified: tokens per second for 4B to 30B models on SambaNova, Together, Fireworks; custom-weights hosting on Cerebras, SambaNova; Nebius, Baseten.

## 5. Local on Apple Silicon

Takeaway
- Measured on the base M5 (10-core GPU) with llama.cpp, Llama 7B Q4_0: prompt processing 723 tokens/s, generation 31.9 tokens/s (llama.cpp community table). A 25k-token prompt at that speed is about 35 s of prefill (my arithmetic; real speed falls as the context grows and for bigger models) unless the KV cache of the fixed prompt is reused. Generating 1,000 tokens at about 30 tokens/s is about 33 s.
- Apple's own MLX post confirms the M5 gain is mostly in prefill: time to first token 3.3x to 4.1x faster than M4, generation only 1.19x to 1.27x (bandwidth 153 vs 120 GB/s). Absolute numbers are only in a chart, so I cannot quote them.
- Generation speed on a base M5 is bandwidth-bound: a dense 14B at 4-bit (9 GB) would be well under 20 tokens/s; mixture-of-experts models (about 3B to 4B active) are the sensible way to get 30B-class quality at usable speed. This is an inference from bandwidth, not a measurement.
- LoRA on a 32 GB Mac is possible with mlx-lm for models up to the 7B to 14B class (QLoRA, small batch, gradient checkpointing); no first-party number for the base M5.

Findings
- Apple MLX / M5 post (MacBook Pro 24 GB for both chips): speedups M5 over M4, TTFT / generation: Qwen3-1.7B bf16 3.57x / 1.27x; Qwen3-8B 4-bit 3.97x / 1.24x (5.61 GB); Qwen3-14B 4-bit 4.06x / 1.19x (9.16 GB); gpt-oss-20b MXFP4 3.33x / 1.24x (12.08 GB); Qwen3-30B-A3B 4-bit 3.52x / 1.25x (17.31 GB). https://machinelearning.apple.com/research/exploring-llms-mlx-m5 [opened]
- llama.cpp Apple Silicon table, Llama 7B Q4_0 (PP512 / TG128, tokens/s): M4 10-core 221 / 24.1; M4 Pro 20-core 440 / 50.7; M4 Max 40-core 886 / 83.1; M5 10-core 723 / 31.9; M5 Pro 16-core 1,340 / 67.6; M5 Pro 20-core 1,621 / 66.3; M5 Max 40-core 3,220 / 119.9. M5 rows were measured on a newer build than the M4 rows; the base M5 row is flagged as not fully added. https://github.com/ggml-org/llama.cpp/discussions/4167 [opened]
- Current model families and dates seen: Gemma 4 released 2026-04-02 (Apache 2.0): E2B (2.3B effective), E4B (4.5B effective, 8B with embeddings), 12B dense, 31B dense, 26B-A4B MoE, context 128K to 256K. https://huggingface.co/blog/gemma4 [opened]. Qwen3.6-35B-A3B (35B total, 3B active, Apache 2.0, collection updated Apr 22 2026). https://huggingface.co/Qwen/Qwen3.6-35B-A3B [opened]. A guide lists Qwen3.6-27B (Apr 22 2026), Qwen 3.5 4B / 9B, Qwen 3 14B, gpt-oss-20b. https://www.insiderllm.com/guides/best-local-llms-mac-2026/ [opened; page dated 2026-02-05, updated 2026-07-23]
- Same guide, community ranges, chip mostly not stated (treat as rough): about 4B 25 to 45 tokens/s; 8B-9B 20 to 40; 14B 15 to 30; Qwen3.6-27B Q4 18 to 28; Gemma 4 26B-A4B 30 to 45; Qwen3.6-35B-A3B 35 to 55 (about 40 to 55 on an M4 Max). The guide says it has no measured base-M5 numbers and no prompt-processing speeds. [opened]
- Ollama: version 0.19 (2026-03-30) moved its Apple Silicon path to MLX; one M5 Max figure for Qwen3.5-35B-A3B decode 58 to 112 tokens/s (Ollama's numbers, per a summary of an aggregator). https://ai-beat.github.io/news/2026/03/ollama-mlx-apple-silicon/ [search summary]
- mlx-lm LoRA page: LoRA and QLoRA (a quantized model gives QLoRA); about 250 tokens/s training for Mistral 7B, batch 1, 4 layers, on an M1 Max 32 GB; memory levers: quantize, lower batch size, fewer layers, gradient checkpointing, shorter examples; `mlx_lm.fuse` merges adapters, optional GGUF export for Llama-style models. The model list on that page is old (Mistral, Llama, Qwen2, Gemma), so the page may be a stale copy. https://github.com/ml-explore/mlx-lm/blob/main/mlx_lm/LORA.md [opened]
- Where a 25k-token prompt matters: prefill at the base-M5 figure above is the cost; the Claude-side equivalent is a cache read.

Not verified
- Measured generation and prefill tokens/s on a base M5 for 4B, 8B, 14B and 30B-class models with MLX (Apple's post gives ratios only; no primary table found).
- Time for a 25k-token prompt on any model on a base M5; prefill at long context.
- Memory and speed of LoRA on a base 32 GB M5 for 8B or 14B; whether current Gemma 4 and Qwen 3.5/3.6 are supported by mlx-lm training.
- Prompt (KV) cache of a long fixed system prompt in mlx-lm, llama.cpp (server slots, `--prompt-cache`) and Ollama, and how it interacts with grammars.
- Phi, Mistral, Llama current generation; I did not look.
- Sources that conflict: none found directly. The aggregator tok/s ranges are vague and mix chips.

## 6. The terms: training another model on Claude's output

Added by the session that wrote the report. Both pages were read through a fetch tool that answers from the page
(not the raw text), on 2026-12-05.

- Anthropic's consumer terms (what a subscription is under; effective 2025-10-08), section 3, in its list of
  uses that are not allowed: using the service to develop products that compete with it, and that item goes on
  to name developing or training machine-learning models and reselling. https://www.anthropic.com/legal/consumer-terms [opened]
- Anthropic's commercial terms (the API; effective 2025-06-17), section D.4: a customer may not use the
  services to build a competing product, training competing AI models included, unless Anthropic approves.
  https://www.anthropic.com/legal/commercial-terms [opened]
- Not decided here: whether a small model that writes Dan for this tutor is "competing". That is a legal
  question. Read both pages whole, or ask, before generating training data with Claude.

## 7. The tutor's own numbers these notes are compared with

Measured after the agent wrote the above; details in `internal-counts.md`.

- The prompt is about 28,000 tokens; a chat's first request about 41,000; an answer about 6,000 output tokens
  with thinking.
- At Opus 5.5's list prices a first answer is about $0.44 and a later one about $0.22. The agent's "$0.005 plus
  $0.02" in section 2 left out cache writes and thinking, as it says.
- Reading a 28,000-token prompt at the base M5's 723 tokens a second is about 39 s, not 35.
