# Roadmap: muhtari

## Milestones

- [ ] **v13.0 — CI turnaround** — phases 32–34; in progress.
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

v13.0 local work is verified. Phases 32 and 33 attributed the Windows ARM64
critical path and recorded a no-change disposition. Phase 34's runbook passed
local verification. Exact-source main CI, stable publication and latest-install
remain the shipping gate before milestone closure.


## Phases

- [x] **Phase 32: Measured CI critical-path attribution** - Capture source-bound Windows ARM64 current-build and independent-base timing, attribute the slowest work, and set a comparable multi-run baseline.
- [x] **Phase 33: Evidence-backed CI change or no-change** - Land at least one safe measured reduction, or record a documented no-change disposition, with every guardrail preserved.
- [x] **Phase 34: Runbook, delivery and green main** - Document the measured method and disposition, then deliver with green `main` and the normal release and installation checks.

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

## Phase Details

### Phase 32: Measured CI critical-path attribution
**Goal**: A source-bound, multi-run measurement of the Windows ARM64 critical path identifies the slowest attributable work and sets an explicit success metric before any workflow change.
**Depends on**: Nothing (first phase of v13.0)
**Requirements**: CIM-01, CIM-02, CIM-03
**Success Criteria** (what must be TRUE):
  1. Source-bound timing receipts capture queue, critical path, job and step durations, and cancelled work for the Windows ARM64 current-build and independent-base jobs from real CI and Release runs, with run URLs and exact source identities.
  2. The independent-base comparison is attributed to its slowest stages or cases, and each is classified as reducible work or fixed cost from evidence rather than assumption.
  3. A comparable baseline and an explicit success metric (for example critical-path minutes across several runs) are recorded before any workflow change.
**Plans:** 1/1 plan complete

Plans:
- [x] 32-01-PLAN.md — Measure and attribute hosted timing

### Phase 33: Evidence-backed CI change or no-change
**Goal**: The measured critical path improves through at least one safe, evidence-backed reduction, or the milestone records a reasoned no-change disposition, with every current, independent-base, release and installation gate preserved.
**Depends on**: Phase 32
**Requirements**: CIO-01, CIO-02, CIO-03, CIG-01, CIG-02
**Success Criteria** (what must be TRUE):
  1. At least one safe reduction to the measured critical path lands, or a documented no-change disposition explains — with evidence — why no safe reduction is supported.
  2. Any change is verified by before/after measurements across comparable runs rather than a single sample.
  3. Current and independent-base test inventories, fault controls, source identity, release equality, attestation and latest-install checks still pass; no timeout, cache, topology, parallelism, resource or membership change is made without comparable completed measurements, and no required coverage is reduced.
  4. Any compatible local `act` or local-runner preflight used is recorded as separate local evidence, distinct from hosted platform, permission, OIDC, artifact and release evidence.
**Plans:** 1/1 plan complete

Plans:
- [x] 33-01-PLAN.md — Review safe reductions and verify preserved gates

### Phase 34: Runbook, delivery and green main
**Goal**: The measured method, findings and disposition are durable maintainer documentation, and the milestone closes through the normal delivery path with green `main` and release checks.
**Depends on**: Phase 33
**Requirements**: CID-01, CID-02
**Success Criteria** (what must be TRUE):
  1. `docs/maintaining.md` and any tuning record describe the measurement method, findings and final disposition accurately enough for the next maintainer to repeat them.
  2. `main` CI is green on the delivered source.
  3. The normal release and publication checks pass at the milestone delivery point, including latest-install verification.
**Plans:** 1/1 plan complete

Plans:
- [x] 34-01-PLAN.md — Document and verify the CI timing runbook

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 32. Measured CI critical-path attribution | 1/1 | Complete | 2026-12-14 |
| 33. Evidence-backed CI change or no-change | 1/1 | Complete | 2026-12-14 |
| 34. Runbook, delivery and green main | 1/1 | Complete | 2026-12-14 |
