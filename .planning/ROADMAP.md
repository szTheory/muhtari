# Roadmap: muhtari

## Milestones

- [ ] **v16.0 — Nightly signal and first-use checks** — phases 38–39; planned. [Requirements](REQUIREMENTS.md)
- [x] **v15.0 — Windows ARM64 publisher control profiling** — phases 36–37; delivered. [Audit](milestones/v15.0-MILESTONE-AUDIT.md) · [Archive](milestones/v15.0-ROADMAP.md) · [Requirements](milestones/v15.0-REQUIREMENTS.md)
- [x] **v14.0 — Gameplay replay qualification** — phase 35; delivered. [Audit](milestones/v14.0-MILESTONE-AUDIT.md) · [Archive](milestones/v14.0-ROADMAP.md) · [Requirements](milestones/v14.0-REQUIREMENTS.md)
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

## v16.0 — Nightly signal and first-use checks

v16.0 is planned and Phase 38 has not started. The
[research summary](research/v16.0/SUMMARY.md) records the basis for the scope.

## Phases

- [x] **Phase 38: Nightly property signal** - The Nightly property job completes, and its failures are reported. (completed 2026-12-15)
- [x] **Phase 39: First-use checks** - The three recorded first-use check gaps are closed. (completed 2026-12-15)

## Phase Details

### Phase 38: Nightly property signal

**Goal**: A maintainer can trust the Nightly property result again. This is also the milestone tune-up (SEED-007), limited to this weakest signal. Order: raise both limits provisionally, dispatch one hosted run from the branch (owner authorized), calibrate from complete results, then report `prop` failures. This explicitly changes the SEED-010 deferral and the ten-successes rule.

**Depends on**: Nothing

**Requirements**: NIGHT-01, NIGHT-02, NIGHT-03

**Success Criteria** (what must be TRUE):

1. One hosted run shows all eight properties passing at 10,000 cases each, with cases, properties and fixtures unchanged; its run URL, seed and eight times are recorded.
2. The per-test scale and job cap are each twice the slowest measured time from complete hosted results, with the run ID beside each. An incomplete run sets neither.
3. A failed or cancelled property job shows in the Nightly report and its rolling issue.
4. `prop` is still not a required merge check.

**Plans**: 2/2 plans complete

- [x] 38-01-PLAN.md — provisional bounds, one hosted dispatch (run by the orchestrator)
- [x] 38-02-PLAN.md — calibrate, report `prop` failures, docs and SEED-010

### Phase 39: First-use checks

**Goal**: Release and consumer checks catch the recorded first-use faults, and the quickstart gets matching source. This can proceed while the Phase 38 hosted run is in flight.

**Depends on**: Nothing

**Requirements**: CHECK-01, CHECK-02, DOCS-01

**Success Criteria** (what must be TRUE):

1. The release check fails when the `.info` file in the native libretro ZIP differs from the generated file, and passes on the real archive.
2. A consumer test fails when the libretro core stops logging its Atari 2600 refusal.
3. A C host developer following the quickstart, on a POSIX shell or PowerShell, gets the example source at the tag matching the downloaded package.

**Plans**: 1/1 plans complete

- [x] 39-01-PLAN.md — close the three first-use check gaps

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 38. Nightly property signal | 2/2 | Complete    | 2026-12-15 |
| 39. First-use checks | 1/1 | Complete    | 2026-12-15 |

## Completed phases

<details>
<summary>v15.0 — Windows ARM64 publisher control profiling (phases 36–37)</summary>

- [x] Phase 36: Attribute publisher control time (1/1 plan).
- [x] Phase 37: Verify and deliver the profiling outcome (1/1 plan).
- [Profile](milestones/v15.0-phases/36-attribute-publisher-control-time/36-PROFILE.md) · [Decision](milestones/v15.0-phases/37-verify-and-deliver-the-profiling-outcome/37-DISPOSITION.md) · [Delivery](milestones/v15.0-phases/37-verify-and-deliver-the-profiling-outcome/37-DELIVERY.md)

</details>

<details>
<summary>v14.0 — Gameplay replay qualification (phase 35)</summary>

- [x] Phase 35: Qualify one finite gameplay replay (1/1 plan).
- [Qualification](milestones/v14.0-phases/35-qualify-one-finite-gameplay-replay/35-QUALIFICATION.md) · [Audit](milestones/v14.0-MILESTONE-AUDIT.md)

</details>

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
