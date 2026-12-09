# Reading notes: counting use without accounts

Written by a research agent on 2026-12-09 from web searches. Each claim is marked OPENED (the page was read) or SUMMARY (a search result only). Nothing here was checked a second time: `notes.md` beside this file says what was made of it.

## Findings so far
- GitHub release API download_count: docs don't define it (OPENED https://docs.github.com/en/rest/releases/assets). Excl. tarball/zipball (SUMMARY github.blog changelog 2026-06-30 per-asset download counts). Re-uploaded asset resets count.
- Traffic API 14 days, needs write access (OPENED https://docs.github.com/en/rest/metrics/traffic)
- Shields.io has "downloads all assets latest release" + specific asset badges (SUMMARY https://shields.io/badges/git-hub-downloads-all-assets-latest-release)
- Homebrew analytics (OPENED https://docs.brew.sh/Analytics): InfluxDB, 365d retention, no user id/IP in payload, notice shown before enabled, opt-out brew analytics off / HOMEBREW_NO_ANALYTICS=1, public aggregates formulae.brew.sh/analytics; counts operations not users.
- Aptabase (OPENED pricing + github): free 20k events/mo, $10 for 200k, AGPL server/MIT SDK, self-host free, no unique ids, session-based.
- TelemetryDeck (SUMMARY blog pricing-update-2026): free 50k events/mo (100k grandfathered pre 2026-07-01).
- Cloudflare Analytics Engine (OPENED): free 100k datapoints written/day, 10k queries/day; not billed yet.
- Plausible (OPENED https://plausible.io/data-policy): uniques = hash(IP+UA+domain+daily salt), salt deleted every 24h, raw IP/UA never stored. => daily uniques only, no cross-day identity.
- .NET CLI (OPENED https://learn.microsoft.com/en-us/dotnet/core/tools/telemetry): on by default, first-run notice, DOTNET_CLI_TELEMETRY_OPTOUT=1, hashed MAC, 3-octet IP, aggregate data published CC-BY.
- Next.js (OPENED https://nextjs.org/telemetry): opt-out, `next telemetry disable`, NEXT_TELEMETRY_DEBUG=1 prints events, says "completely anonymous".
- Sparkle (SUMMARY https://sparkle-project.org/documentation/system-profiling/): profiling opt-in, off by default, sent with appcast fetch, max once/week.
- GoatCounter (OPENED help page, no detail): docs on sessions/visitor counter/JSON API exist; non-commercial hosted terms unverified. Umami MIT, cloud free 100k events/mo (SUMMARY dev.to). Plausible CE AGPL, needs ClickHouse.
- EDPB Guidelines 2/2023 (SUMMARY https://edpb.europa.eu/system/files/2024-10/edpb_guidelines_202302_technical_scope_art_53_eprivacydirective_v2_en_0.pdf): Art 5(3) ePrivacy applies to info access on the device, not only personal data; Breyer C-582/14: dynamic IP can be personal data.
- Israel Amendment 13 in force 2025-08-14 (SUMMARY https://www.loc.gov/item/global-legal-monitor/2025-11-17/israel-amendment-to-privacy-protection-law-goes-into-effect/); "personal data" = relating to identified/identifiable person; anonymous counter probably outside, unverified.
- Metrics (SUMMARY https://opensource.guide/metrics/ , https://www.matrix.vc/viewpoints/open-source-metrics-that-matter): stars weak/gameable; downloads closer to use; active users and outside contributors stronger.
- Not found/verified: GitHub's de-dup window (user measured 2 min itself), recruiter behaviour, Plausible events API specifics, Supabase, Simple Analytics, PostHog.
