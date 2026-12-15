# Roadmap: muhtari

## Milestones

- [ ] **v15.0 — Windows ARM64 publisher control profiling** — phases 36–37. [Requirements](REQUIREMENTS.md)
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

## Current position

Phase 36 profiled the publisher controls. Phase 37 documents the measured
decision and confirms delivery. The [successor review](research/next-milestone/2026-12-14-v14.0-successor-review.md)
records the baseline and the fixture permission that still gates replay integration.

## v15.0 — Windows ARM64 publisher control profiling

- [x] **Phase 36: Attribute publisher control time** — Time setup and existing fault-control groups with a focused local preflight and normal Windows ARM64 CI.
- [ ] **Phase 37: Verify and deliver the profiling outcome** — Deliver a verified narrow speedup or document the case for keeping the harness as it is. Confirm green `main`.

### Phase 36: Attribute publisher control time

**Goal**: A maintainer can identify which groups explain the Windows ARM64 cost and use that profile to evaluate a narrow improvement.

**Requirements**: PUBPROF-01, PUBPROF-02, PUBPROF-03

**Success Criteria**

1. A focused local check accounts for setup and each existing fault-control group, verifies the timing output, and confirms that observations preserve pass and fault verdicts.
2. Completed Windows ARM64 CI receipts bind group and whole-test timings to the source that executed them. Candidate and independent-base results record source, attempt, runner and toolchain conditions, with unavailable group data called out for revisions that predate instrumentation.
3. The baseline describes repeatability and variation across comparable runs, distinguishes queue and test execution time, and records the metric for evaluating a potential change.

### Phase 37: Verify and deliver the profiling outcome

**Goal**: A maintainer can tell whether a safe reduction was demonstrated and reproduce the decision from the saved evidence.

**Depends on**: Phase 36

**Requirements**: PUBPROF-04, PUBPROF-05, PUBPROF-06

**Success Criteria**

1. A proposed reduction passes equivalent fault checks and demonstrates improvement across repeated comparable hosted before/after measurements. If no candidate qualifies, the decision records what was measured and what evidence would warrant revisiting it.
2. Acceptance records preserve the current and independent-base test inventories, source binding, release equality, attestation and latest-install checks. The maintainer documentation explains the measurement method and outcome.
3. Normal delivery receipts confirm green `main` and the Release evaluation for the delivered source. The closeout reviews queue, critical path, job durations and cancellations.

## Completed phases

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
