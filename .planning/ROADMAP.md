# Roadmap: muhtari

## Milestones

- [ ] **v17.0 — Digest minutes and testing-doc budget** — phases 40–41; in progress.
- [x] **v16.0 — Nightly signal and first-use checks** — phases 38–39; delivered. [Audit](milestones/v16.0-MILESTONE-AUDIT.md) · [Archive](milestones/v16.0-ROADMAP.md) · [Requirements](milestones/v16.0-REQUIREMENTS.md)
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

## Current position

v17.0 is selected and not started. The [rolling product roadmap](PRODUCT-ROADMAP.md)
records why this small maintenance scope was chosen over holding.

## Phases

- [x] **Phase 40: Digest minutes** — The monthly digest reports measured runner minutes even when some jobs never started. (completed 2026-12-15)
- [x] **Phase 41: Testing doc budget** — `docs/testing.md` is accurate about nightly pull-request runs and has budget headroom. (completed 2026-12-15)

### Phase 40: Digest minutes

**Goal:** A maintainer reading the monthly digest gets runner minutes and minutes per merged PR from the jobs that have timestamps, with the excluded count shown.
**Requirements:** DIGEST-01, DIGEST-02, DIGEST-03
**Success criteria:**
1. A digest fixture with one cancelled, timestamp-less job still prints a minutes total and per-PR figure.
2. The same output names how many jobs were left out for lacking timestamps.
3. A fixture with no timestamped jobs still prints "unavailable".
4. The digest policy test fails against the old behavior and passes against the new, in `cmake --workflow --preset ci`.

### Phase 41: Testing doc budget

**Goal:** `docs/testing.md` describes the nightly pull-request behavior correctly and sits comfortably inside its budget.
**Requirements:** DOCS-01, DOCS-02
**Success criteria:**
1. The nightly paragraph says a pull request runs the workflow, writes no issue, and only when a trigger-listed file changes.
2. The file is at least 200 bytes under its budget and the budget check passes.
3. No behavior described in the file is removed; only wording is shortened.

## Completed phases

<details>
<summary>v16.0 — Nightly signal and first-use checks (phases 38–39)</summary>

- [x] Phase 38: Nightly property signal (2/2 plans).
- [x] Phase 39: First-use checks (1/1 plan).
- [Hosted run](milestones/v16.0-phases/38-nightly-property-signal/38-HOSTED-RUN.md) · [Phase 38 verification](milestones/v16.0-phases/38-nightly-property-signal/38-VERIFICATION.md) · [Phase 39 verification](milestones/v16.0-phases/39-first-use-checks/39-VERIFICATION.md)

</details>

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
