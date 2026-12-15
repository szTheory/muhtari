# Roadmap: muhtari

## Milestones

- [ ] **v19.0 — SuperGame gameplay qualification** — phases 44–45. [Requirements](REQUIREMENTS.md)
- [x] **v18.0 — Gameplay replay** — phases 42–43; delivered 2026-12-15. [Audit](milestones/v18.0-MILESTONE-AUDIT.md) · [Archive](milestones/v18.0-ROADMAP.md) · [Requirements](milestones/v18.0-REQUIREMENTS.md)
- [x] **v17.0 — Digest minutes and testing-doc budget** — phases 40–41; delivered 2026-12-15. [Audit](milestones/v17.0-MILESTONE-AUDIT.md) · [Archive](milestones/v17.0-ROADMAP.md) · [Requirements](milestones/v17.0-REQUIREMENTS.md)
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

## v19.0 — SuperGame gameplay qualification

Qualify one player action on the approved first-party SuperGame Motion scene.
Phase 45 requires a recorded Phase 44 GO on both fixture use and the
independently observed outcome. A NO-GO records the evidence gap and
reopening condition and leaves Phase 45, SGPLAY-03 and SGPLAY-04 pending.
Review the scheduled Nightly property result when it arrives. Qualification
can proceed while that run is pending.

Phase 44 recorded a [NO-GO](phases/44-tune-up-and-supergame-gameplay-qualification/44-QUALIFICATION.md).
The pinned demo has no observed player-action effect. The owner approved
a first-party replacement. [SuperGame Motion qualified](phases/44-tune-up-and-supergame-gameplay-qualification/44-MOTION-QUALIFICATION.md)
with a repeatable move and omission in ProSystem.

## Phases

- [x] **Phase 44: Tune-up and SuperGame gameplay qualification** - Establish the delivery baseline and decide whether one bounded player action qualifies.
- [x] **Phase 45: Automate and deliver the qualified SuperGame replay** - Verify the paired replay in native and Wasm tests and document the exact evidence.

## Phase Details

### Phase 44: Tune-up and SuperGame gameplay qualification

**Goal**: Maintainers can tell whether one action on the exact pinned
SuperGame+RAM fixture is suitable for a shared gameplay regression.

**Depends on**: Nothing

**Requirements**: TUNE-18, SGPLAY-01, SGPLAY-02

**Success Criteria**:

1. The tune-up records source-specific delivery receipts, the most relevant
   quality issue, and the evidence supporting a narrow maintenance decision.
   The next scheduled Nightly property result is reviewed when available.
   Any change to existing coverage or bounds cites comparable completed runs.
2. The fixture record identifies the pinned `doublebuffer` A78 and payload,
   the NTSC SuperGame+RAM profile, and the terms for the intended local and CI
   use. It records any missing evidence.
3. The qualification record gives a reproducible, bounded player action and
   input-omission control on the same fixture. It records the observable result
   of each input sequence in a released independent reference, or identifies
   the specific evidence gap that prevents the comparison.
4. A GO cites both the fixture-use evidence and the independent outcomes. A
   NO-GO records the reason and the evidence needed to reopen qualification.

**Plans**: [44-01](phases/44-tune-up-and-supergame-gameplay-qualification/44-01-PLAN.md), [44-02](phases/44-tune-up-and-supergame-gameplay-qualification/44-02-PLAN.md)

### Phase 45: Automate and deliver the qualified SuperGame replay

**Goal**: Maintainers can detect a regression in the qualified player action
through the existing runner and users can see exactly what the test proves.

**Depends on**: Phase 44

**Requirements**: SGPLAY-03, SGPLAY-04

**Success Criteria**:

1. Native CI and the Wasm test inventory both exercise the exact fixture and
   bounded input pair through the existing runner movie path. The action
   matches the qualified outcome. Input omission matches the control outcome
   and fails the positive assertion.
2. The compatibility documentation identifies the exact sample, profile and
   action and reports the observed outcomes within those limits. Required
   main CI and Release evaluation pass on the delivered source.

**Plans**: [45-01](phases/45-automate-and-deliver-the-qualified-supergame-replay/45-01-PLAN.md)

## Progress

| Phase | Plans complete | Status |
| --- | --- | --- |
| 44. Tune-up and SuperGame gameplay qualification | 2/2 | Complete, replacement qualified |
| 45. Automate and deliver the qualified SuperGame replay | 1/1 | Complete, hosted delivery pending |

## Completed phases

<details>
<summary>v18.0 — Gameplay replay (phases 42–43) — delivered 2026-12-15</summary>

- [x] Phase 42: Tune-up and gameplay replay qualification (1/1 plan).
- [x] Phase 43: Automate the qualified gameplay replay (1/1 plan).
- [Audit](milestones/v18.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v18.0-phases/)

</details>

<details>
<summary>v17.0 — Digest minutes and testing-doc budget (phases 40–41) — delivered 2026-12-15</summary>

- [x] Phase 40: Digest minutes (1/1 plan).
- [x] Phase 41: Testing doc budget (1/1 plan).
- [Audit](milestones/v17.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v17.0-phases/)

</details>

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
