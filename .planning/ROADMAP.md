# Roadmap: muhtari

## Milestones

- [ ] **v24.0 — Choplifter NTSC rescue qualification** — phases 54–55. [Requirements](REQUIREMENTS.md)
- [x] **v23.0 — Windows ARM64 CI cost attribution** — phases 52–53; delivered 2026-12-16. [Audit](milestones/v23.0-MILESTONE-AUDIT.md) · [Archive](milestones/v23.0-ROADMAP.md) · [Requirements](milestones/v23.0-REQUIREMENTS.md)
- [x] **v22.0 — Practice-reset qualification** — phases 50–51; delivered 2026-12-16. [Audit](milestones/v22.0-MILESTONE-AUDIT.md) · [Archive](milestones/v22.0-ROADMAP.md) · [Requirements](milestones/v22.0-REQUIREMENTS.md)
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

## v24.0 — Choplifter NTSC rescue qualification

Qualify one hostage return to base on the pinned Choplifter! (NTSC) linear
cartridge, then document what Muhtari reproduces or where qualification stops.
[Successor evidence](research/next-milestone/2026-12-16-v23.0-successor-review.md)

## Phases

- [x] **Phase 54: Tune-up and qualify the reference rescue** - Establish the maintenance baseline and independently observe the bounded rescue.
- [x] **Phase 55: Verify and deliver the Muhtari rescue result** - Replay the qualified inputs and publish the scope of the evidence.

## Phase Details

### Phase 54: Tune-up and qualify the reference rescue

**Goal**: A developer can reproduce a hostage return to base on the exact
NTSC image in a released reference emulator, or identify what blocks it.
**Depends on**: Nothing
**Requirements**: TUNE-23, RESCUE-01, RESCUE-02
**Success Criteria**:

1. Current maintenance receipts account for run queue, critical path, job
   durations and cancellations. The decision retains required coverage and
   accounts for the scheduled Nightly evidence.
2. The local image identity, linear cartridge, region, boot and controller
   settings, and reference binary version and hash are recorded.
3. Fresh reference processes reproduce the visible rescue with the action
   sequence and omit the rescue with the matched input control. If the
   prerequisite or result fails qualification, record the reason and what
   would allow comparison to proceed.

**Plans**: 1/1 complete

### Phase 55: Verify and deliver the Muhtari rescue result

**Goal**: A player can tell whether Muhtari reproduced the qualified rescue
under the recorded conditions.
**Depends on**: Phase 54
**Requirements**: RESCUE-03, RESCUE-04
**Success Criteria**:

1. Replay the qualified action and omission in fresh runner processes on
   pinned Muhtari source. Record the observable outcome for each case or
   the missing reference evidence that blocks comparison.
2. Record the first observable divergence and smallest reproducible
   case if the comparison differs.
3. Publish the tested conditions, reproduction instructions and outcome or
   blocker in the compatibility guide. Keep game and capture bytes local.
   Preserve the ledger status contract and verify required main CI and
   Release evaluation at delivery.

**Plans**: 1/1 complete

## Progress

| Phase | Plans complete | Status | Completed |
| --- | --- | --- | --- |
| 54. Tune-up and qualify the reference rescue | 1/1 | Verified | 2026-12-16 |
| 55. Verify and deliver the Muhtari rescue result | 1/1 | Locally verified, delivery pending | 2026-12-16 |

## Completed phases

<details>
<summary>v23.0 — Windows ARM64 CI cost attribution (phases 52–53) — delivered 2026-12-16</summary>

- [x] Phase 52: Tune-up and attribute independent-base cost (1/1 plan).
- [x] Phase 53: Verify and deliver the cost decision (1/1 plan).

[Decision](milestones/v23.0-phases/53-verify-and-deliver-the-cost-decision/53-DECISION.md) · [Delivery](milestones/v23.0-phases/53-verify-and-deliver-the-cost-decision/53-DELIVERY.md) · [Audit](milestones/v23.0-MILESTONE-AUDIT.md)

</details>

<details>
<summary>v22.0 — Practice-reset qualification (phases 50–51) — delivered 2026-12-16</summary>

- [x] Phase 50: Tune-up and qualify the practice-reset route (1/1 plan).
- [x] Phase 51: Verify and deliver the practice reset (1/1 plan).

[Headless recipe](../docs/libretro.md#headless-practice-reset) · [Audit](milestones/v22.0-MILESTONE-AUDIT.md) · [Phase records](milestones/v22.0-phases/)

</details>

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
