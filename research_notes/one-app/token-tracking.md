# What Claude Code tells the tutor about tokens and limits (2026-12-05)

Tested, not read in documentation: one small call through `claude -p --output-format stream-json --verbose
--include-partial-messages` (Claude Code 2.1.331, on a subscription, the way the chat server calls it), and every
event it sent was listed. Nothing here was checked against Claude Code's documentation; field names can change
between versions, so the code that reads them must tolerate their absence.

## The `result` event, once per answer

- `usage`: `input_tokens`, `output_tokens`, `cache_read_input_tokens`, `cache_creation_input_tokens`,
  `output_tokens_details.thinking_tokens`, and a `cache_creation` split by how long the cache lives (5 minutes or
  1 hour; the test call's went to the 1 hour one).
- `modelUsage`: the same per model, with `costUSD`.
- `total_cost_usd`: what the call would cost at list prices. On a subscription nothing is charged per call; it is
  a way to compare calls, not a bill.
- `duration_ms`, `duration_api_ms`, `ttft_ms` (time to the first token), `num_turns`.

## A `rate_limit_event`, after the answer

`rate_limit_info`: `status` ("allowed"), `rateLimitType` ("seven_day" in the test), `resetsAt` (epoch seconds),
`unifiedWindows.seven_day.utilization` (a fraction of the weekly limit, two decimals), and whether overage is in
use. This is the same meter Claude's own apps show. Only the weekly window was in the test call's event; the
product research (`product-patterns.md`, section 9) says the status line also carries a five-hour window, after
the first response.

## What the tutor does with none of it today

`chat/server.mjs` reads the `result` event for its text and its error and drops the rest. Nothing is logged.

## What this makes possible

- A line per call in a file of the learner's own (`chat/usage.jsonl`, not in git): when, which chat, why the call
  was made (an answer, a part built ahead, a card's lesson built ahead, "explain again", a course planned), model
  and thinking level, the token counts, seconds to the first text and in all, and the weekly meter after it.
- In the app: the weekly meter as Claude reports it (percent, when it resets), and the tutor's own share of it by
  purpose, with one number set apart: built ahead and never opened.
- A guard: stop building ahead when the weekly meter passes a mark, or when several things built ahead in a row
  were not opened. (Netflix's "are you still watching" is the same guard.)

## Not known

- How much of the weekly limit one lesson takes: the meter moves in steps of 0.01, so it has to be read off many
  lessons, or estimated from tokens.
- Whether a second Claude process building ahead shares the prompt cache of the chat's own process (the prompt
  is about 67,000 characters; a cached read is charged at a fraction of a fresh one). To be measured before the
  cost of building ahead is stated.
