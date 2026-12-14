# Roadmap: muhtari

## Milestones

- [ ] **v14.0 — Gameplay replay qualification** — phase 35; scoped 2026-12-14. [Requirements](REQUIREMENTS.md) · [Product roadmap](PRODUCT-ROADMAP.md)
- [x] **v13.0 — CI turnaround** — phases 32–34; documentation shipped 2026-12-14. [Audit](milestones/v13.0-MILESTONE-AUDIT.md) · [Archive](milestones/v13.0-ROADMAP.md) · [Requirements](milestones/v13.0-REQUIREMENTS.md)
- [x] **v12.0 — First-use readiness** — phases 30–31; shipped as v0.18.1 on 2026-11-20. [Audit](milestones/v12.0-MILESTONE-AUDIT.md) · [Archive](milestones/v12.0-ROADMAP.md) · [Requirements](milestones/v12.0-REQUIREMENTS.md)
- [x] **v11.0 — Windows extended-path support** — phases 28–29; shipped as v0.18.0 on 2026-11-19. [Audit](milestones/v11.0-MILESTONE-AUDIT.md) · [Archive](milestones/v11.0-ROADMAP.md) · [Requirements](milestones/v11.0-REQUIREMENTS.md)
- [x] **v10.0 — Headless developer trace** — phases 26–27; shipped as v0.17.0 on 2026-11-17. [Audit](milestones/v10.0-MILESTONE-AUDIT.md) · [Archive](milestones/v10.0-ROADMAP.md) · [Requirements](milestones/v10.0-REQUIREMENTS.md)
- [x] **v9.0 — Publish the corrected Souper mapper package** — shipped as v0.16.0 on 2026-11-16. [Audit](milestones/v9.0-MILESTONE-AUDIT.md) · [Archive](milestones/v9.0-ROADMAP.md)
- [x] **v8.0 — GameDrive streamed-audio contract qualification** — closed locally 2026-11-15; implementation readiness NO-GO. [Audit](milestones/v8.0-MILESTONE-AUDIT.md) · [Archive](milestones/v8.0-ROADMAP.md)
- [x] **v7.0 — Souper homebrew mapper** — closed locally 2026-11-14. [Audit](milestones/v7.0-MILESTONE-AUDIT.md) · [Archive](milestones/v7.0-ROADMAP.md)
- [x] **v6.0 — YM2151 homebrew sound** — shipped as v0.14.0. [Archive](milestones/v6.0-ROADMAP.md)
- [x] **v5.0 — Downloadable WebAssembly core** — shipped as v0.13.1. [Archive](milestones/v5.0-ROADMAP.md)
- [x] **v4.0 — Browser/WebAssembly core readiness** — shipped through PR #47 and package v0.12.0. [Archive](milestones/v4.0-ROADMAP.md)
- [x] **v3.0 — Playstead-ready play and states** — closed with nine requirements deferred. [Audit](milestones/v3.0-MILESTONE-AUDIT.md) · [Archive](milestones/v3.0-ROADMAP.md)
- [x] **v2.0 — The whole library** — shipped. [Archive](milestones/v2.0-ROADMAP.md)
- [x] **v1.0 — 7800 games play with sound in RetroArch** — shipped. [Archive](milestones/v1.0-ROADMAP.md)

## Current position

v14.0 qualifies one finite Atari 7800 replay and ends with a documented
go/no-go decision. See the [successor review](research/next-milestone/2026-12-14-v13.0-successor-review.md).

## v14.0 — Gameplay replay qualification

- [x] **Phase 35: Qualify one finite gameplay replay** — The independent result passed. Fixture rights block implementation. Main delivery checks are pending.

### Phase 35: Qualify one finite gameplay replay

**Goal**: A runner user or maintainer can tell whether one exact Atari 7800
scenario is ready to become a reproducible gameplay replay.

**Requirements**: REPLAY-01, REPLAY-02, REPLAY-03, REPLAY-04

**Success Criteria** (what must be TRUE):

1. The qualification records the candidate revision, intended use and source-bound permission evidence or the precise gap preventing use.
2. The record specifies the cartridge and input profile, starting conditions, finite input and observation window, and what a successful in-game result would look like. Unknowns that prevent reproduction are explicit.
3. An independent reference supports the expected result and a wrong-input control distinguishes the intended event from passive progression, or the report identifies the specific missing evidence. Any Muhtari hash result is attributed to repeatability.
4. The report recommends go only with both fixture permission and a discriminating independent result for the exact scenario. A no-go names the evidence required to revisit it. Closeout verifies normal documentation delivery and green `main`.

## Completed phases

<details>
<summary>v13.0 — CI turnaround (phases 32–34) — delivered 2026-12-14</summary>

- [x] Phase 32: Measured CI critical-path attribution (1/1 plan).
- [x] Phase 33: Evidence-backed CI change or no-change (1/1 plan).
- [x] Phase 34: Runbook, delivery and green main (1/1 plan).

[Archived phase records](milestones/v13.0-phases/) preserve the exact-source
timing, disposition and delivery receipts.

</details>

<details>
<summary>✅ v12.0 — First-use readiness (phases 30–31) — SHIPPED 2026-11-20</summary>

- [x] Phase 30: User jobs and player/runner first use (1/1 plan) — verified.
- [x] Phase 31: Installed C library quickstart (2/2 plans) — verified.

Stable v0.18.1 shipped after corrected-source CI and Release passed; all 20
assets and the latest-install check passed. Four follow-ups remain non-blocking,
and one pre-existing whitespace note was acknowledged at close. See the
[v12.0 audit](milestones/v12.0-MILESTONE-AUDIT.md),
[requirements](milestones/v12.0-REQUIREMENTS.md) and
[phase records](milestones/v12.0-phases/).
</details>

<details>
<summary>✅ v11.0 — Windows extended-path support (phases 28–29) — SHIPPED 2026-11-19</summary>

- [x] Phase 28: Measured milestone tune-up (2/2 plans) — TUNE-15 and TUNE-16 verified.
- [x] Phase 29: Windows extended-path runner support (3/3 plans) — WINPATH-01–04 verified.

Stable v0.18.0 shipped after exact-source CI and Release passed; all 20 assets
and the latest-install check passed. See the [v11.0 audit](milestones/v11.0-MILESTONE-AUDIT.md),
[requirements](milestones/v11.0-REQUIREMENTS.md),
[phase records](milestones/v11.0-phases/) and
[archived roadmap](milestones/v11.0-ROADMAP.md).
</details>

Earlier phase and milestone detail is preserved in the linked archives and
[MILESTONES.md](MILESTONES.md).
