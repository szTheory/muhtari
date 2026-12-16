# Roadmap: muhtari

## Milestones

- [ ] **v22.0 — Practice-reset qualification** — phases 50–51. [Requirements](REQUIREMENTS.md)
- [x] **v21.0 — Atari 7800 play-session qualification** — phases 48–49; delivered 2026-12-15. [Audit](milestones/v21.0-MILESTONE-AUDIT.md) · [Archive](milestones/v21.0-ROADMAP.md) · [Requirements](milestones/v21.0-REQUIREMENTS.md)
- [x] **v20.0 — Input-response baseline** — phases 46–47; delivered 2026-12-15. [Audit](milestones/v20.0-MILESTONE-AUDIT.md) · [Archive](milestones/v20.0-ROADMAP.md) · [Requirements](milestones/v20.0-REQUIREMENTS.md)
- [x] **v19.0 — SuperGame gameplay qualification** — phases 44–45; delivered 2026-12-15. [Audit](milestones/v19.0-MILESTONE-AUDIT.md) · [Archive](milestones/v19.0-ROADMAP.md) · [Requirements](milestones/v19.0-REQUIREMENTS.md)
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

## v22.0 — Practice-reset qualification

Qualify one reversible position reset in the generated first-party
SuperGame Motion scene using an offline host that loads Muhtari's
libretro core. The reset depends on qualifying the existing writable
cartridge-RAM descriptor for CPU `$4000`. A blocked route produces a
report identifying the missing prerequisite and the evidence needed
to resume. [Successor review](research/next-milestone/2026-12-15-v21.0-successor-review.md)

## Phases

- [x] **Phase 50: Tune-up and qualify the practice-reset route** - Review the maintenance baseline and establish the exact image, movement and writable cartridge-RAM route. (completed 2026-12-16)
- [x] **Phase 51: Verify and deliver the practice reset** - Reproduce the reset, controls and continuation through the qualified route, or publish the specific blocker. (completed 2026-12-16)

## Phase Details

### Phase 50: Tune-up and qualify the practice-reset route

**Goal**: A host integrator can identify the exact scene and determine
whether the loaded core exposes its position byte through the existing
writable cartridge-RAM descriptor.
**Depends on**: Nothing
**Requirements**: TUNE-21, RESET-01
**Success Criteria**:

1. A maintainer can trace the largest measured bottleneck and any supported
   maintenance action to recent exact-source CI and Release receipts and the
   calibrated scheduled Nightly. The disposition preserves required coverage
   and fault rejection and cites comparable evidence for any test-limit change.
2. An integrator can identify the exact generated SuperGame Motion image
   and configuration and reproduce the square moving from 32 to 96 after
   P1 Right.
3. An offline host can resolve CPU `$4000` to a writable cartridge-RAM
   descriptor from the loaded core and confirm the byte matches the scene's
   position. If qualification fails, the integrator can identify the first
   blocking prerequisite and the evidence needed to proceed.

**Plans**: TBD

### Phase 51: Verify and deliver the practice reset

**Goal**: An integrator can reproduce a reversible position reset in the
qualified scene with a built core and offline host, or locate the exact
prerequisite blocking qualification.
**Depends on**: Phase 50
**Requirements**: RESET-02, RESET-03, RESET-04
**Success Criteria**:

1. On the qualified image and route, one write of 32 returns the square
   from 96 to 32. Omitting the write leaves the square at 96, and the
   harness refuses a different image before writing.
2. Undo restores the square to 96. Saving and loading positions 32 and 96
   reproduces each visible result without reapplying the edit, and repeated
   runs agree.
3. An integrator can reproduce the result with a built core and generated
   fixture and identify the tested host scope. A regression test for the
   qualified result runs through the ordinary CI workflow.
4. If qualification fails, the delivery report identifies the first
   blocker and the evidence needed to resume. The practice-reset
   behavior remains unverified.
5. The delivery record for either outcome shows passing required main CI
   and Release evaluation on the delivered source.

**Plans**: TBD

## Progress

| Phase | Plans complete | Status | Completed |
| --- | --- | --- | --- |
| 50. Tune-up and qualify the practice-reset route | 0/0 | Complete    | 2026-12-16 |
| 51. Verify and deliver the practice reset | 0/0 | Complete    | 2026-12-16 |

## Completed phases

<details>
<summary>v21.0 — Atari 7800 play-session qualification (phases 48–49) — delivered 2026-12-15</summary>

- [x] Phase 48: Tune-up and qualify a reference play session (1/1 plan).
- [x] Phase 49: Verify replay, continuation and delivery (1/1 plan).

[Replay guide](../docs/bomb-man-replay.md) · [Audit](milestones/v21.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v21.0-phases/)

</details>

<details>
<summary>v20.0 — Input-response baseline (phases 46–47) — delivered 2026-12-15</summary>

- [x] Phase 46: Tune-up and measure input response (1/1 plan).
- [x] Phase 47: Verify and deliver the input-response baseline (1/1 plan).
- [Audit](milestones/v20.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v20.0-phases/)

</details>

<details>
<summary>v19.0 — SuperGame gameplay qualification (phases 44–45) — delivered 2026-12-15</summary>

- [x] Phase 44: Tune-up and SuperGame gameplay qualification (2/2 plans).
- [x] Phase 45: Automate and deliver the qualified SuperGame replay (1/1 plan).
- [Audit](milestones/v19.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v19.0-phases/)

</details>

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
