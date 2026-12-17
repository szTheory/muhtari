---
gsd_state_version: "1.0"
milestone: v26.0
milestone_name: Title blocker search
current_phase: 59
current_phase_name: Correct the qualified case and record the result
status: verifying
stopped_at: Completed 59-01-PLAN.md
last_updated: "2026-12-17T02:50:38.727Z"
last_activity: 2026-12-16
last_activity_desc: Phase 59 execution started
state_head: a6f5b8c8353b3e10b8d04e454ded367c9dbf2735
progress:
  total_phases: 2
  completed_phases: 1
  total_plans: 2
  completed_plans: 2
  percent: 50
---

# Project State

## Project Reference
See [PROJECT.md](PROJECT.md), the [v25.0 audit](milestones/v25.0-MILESTONE-AUDIT.md), and the [rolling product roadmap](PRODUCT-ROADMAP.md).
**Core value:** 7800 games behave as on the console, identically across platforms, from a small MIT-licensed C library hosts can embed.
**Current focus:** Phase 59 — Correct the qualified case and record the result

## Current Position

Phase: 59 (Correct the qualified case and record the result) — EXECUTING
Plan: 1 of 1
Status: Phase complete — ready for verification
Last activity: 2026-12-16 — Phase 59 execution started

Progress: [█████░░░░░] 50%

## Performance Metrics
The plan durations below are GSD elapsed time, not only test-run time. The local v12.0 serial CI suite took 481.59 seconds. Corrected-source CI and Release passed; queue was zero at one-second precision and no reviewed job was cancelled. Windows ARM64 remained the critical path because independent-base evidence took about 25–27 minutes. The [v12.0 audit](milestones/v12.0-MILESTONE-AUDIT.md#hosted-delivery-and-efficiency-review) records receipts and why they support no safe workflow change. See the [v11.0 audit](milestones/v11.0-MILESTONE-AUDIT.md#cicd-efficiency-review) for the prior comparison.
**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 30 P01 | 34m | 3 tasks | 9 files |
| Phase 31 P01 | 33min | 3 tasks | 9 files |
| Phase 31 P02 | 12min | 2 tasks | 3 files |
| Phase 39 P01 | 6min | 3 tasks | 7 files |
| Phase 58 P01 | 40min | 3 tasks | 2 files |
| Phase 59 P01 | 4min | 2 tasks | 3 files |

## Accumulated Context
### Decisions
- [v26.0]: The owner selected the title blocker search. Phase 58 (TUNE-25, TITLE-01–03) compares a few locally held titles with the released ProSystem reference and selects one case or none. Phase 59 (TITLE-04/05) corrects it only with an independent source and an owned regression. No qualifying case is a valid result.
- [v25.0]: The owner selected the timing and landing diagnosis. Test whether startup alignment explains later differences. A measured inconclusive result is valid. Any proposed core correction needs an independent hardware-backed timing invariant and a repeatable owned regression test.
- [v24.0]: The owner selected one Choplifter! (NTSC) rescue on the pinned linear cartridge. Use the released headless reference and an omission control to establish the result before comparing Muhtari. Keep commercial game and capture bytes local.
- [v23.0]: The owner selected Windows ARM64 CI cost attribution. Reuse completed receipts and keep the existing check when measured savings and equivalent coverage cannot be established. Reconcile unfinished work before each successor milestone.
- [v22.0]: The owner selected one reversible practice reset in first-party SuperGame Motion through the loaded libretro module's existing RAM descriptors. Use the previous qualification and focused local checks. RetroArch remains unqualified pending its own address-route evidence. Compatibility changes or live host checks require separate scope.
- [v21.0]: The owner selected one BOMB MAN 7800 solo sequence and a runner continuation comparison where feasible. Game and capture bytes stay local. A blocked qualification records the exact missing evidence.
- [v20.0]: The owner selected a bounded input-response baseline using one owned diagnostic and the qualified SuperGame Motion action. Use neutral and delayed inputs to verify the measurement. Core timing changes require a separate decision supported by independent evidence.
- [v19.0]: Use pinned 7800basic `doublebuffer` to qualify one bounded player action on the NTSC SuperGame+RAM profile. The pinned demo recorded NO-GO. The owner approved a first-party replacement and Phase 44 recorded a [GO](milestones/v19.0-phases/44-tune-up-and-supergame-gameplay-qualification/44-MOTION-QUALIFICATION.md). Review the next scheduled Nightly property result as it arrives while gameplay qualification proceeds.
- [v18.0]: Use the pinned 7800basic `smasteroids` sample for one finite replay. Phase 43 depends on fixture and independent outcome qualification in Phase 42. Review Nightly independently as results arrive.
- Owner selected support for explicit absolute Windows drive-letter `\\?\` and extended UNC `\\?\UNC\` paths throughout `muhtari-run`; Unicode, literal suffixes and long-path claims require the complete file-operation chain and real Windows CI evidence.
- Keep public API 8, ABI 1, existing state formats (legacy 1/6, YM 2/7, Souper 3/8 format/behavior), emulated behavior and all three deliverables unchanged. New namespaces, dependencies and host/UI work are outside this runner-only scope.
- Phase 28 maps TUNE-15/16: SEED-007/009's source-qualified measured tune-up plus count-only reconciliation to 52 total, 16 open, 0 waived, 36 fixed. Preserve every register entry and verdict. Phase 29 maps WINPATH-01–04; implementation, Windows CI acceptance, documentation and review stay together.
- Selected milestone work follows the owner's autonomous local follow-through preference. Normal Git publication, PR merge and required CI/release automation are authorized at natural delivery points; original host/remote stops remain intact.
- Run cheap source-specific consistency checks before long suites. Preserve required fault detection and measured-evidence rules; no unsupported timeout, cache, topology or quota changes. Ship the final phase before archiving its active roadmap rows.
- [Phase 28]: Preserve five hosted receipts as source-specific historical evidence.
- [Phase 28]: Make no CI topology, timeout, cache, resource, or membership change without comparable completed measurements.
- [Phase 28]: TUNE-15 and TUNE-16 passed phase verification; all register verdicts were preserved.
- [Phase 29]: Keep Windows path conversion and file operations on existing C and Win32 APIs; no dependency or public interface change.
- [Phase 29]: WINPATH-01–04 passed actual Windows x64 and ARM64 runner and SMB acceptance; the documented path limits remain evidence-bound.
- [Phase 29]: Apply one identity preflight across all runner input/output roles, using fail-closed filesystem evidence.
- [Phase 29]: Stream frame PNGs through the existing checked sibling-temp publisher to preserve prior output on failure.
- [Phase 29]: Accept WINPATH-01 through WINPATH-04 from c3 actual Windows x64 and ARM64 evidence; the synthetic CI merge tree matches reviewed source.
- [Phase 29]: The final main/Release runs confirmed Windows ARM64 as the CI critical path; no case-level profile supports a safe ordering change.
- [Phase 29]: Keep CI and Release coverage/topology intact; overlapping equality runner cost alone does not justify a changed-file classifier.
- [v12.0]: Keep player, runner/homebrew-developer and C host-integrator jobs tied to current deliverables; mark research date, evidence type, confidence and inference.
- [v12.0]: Improve first-use guidance for RetroArch, `muhtari-run` and the installed C package; focus cleanup on concrete journey friction and correctness debt.
- [v12.0]: The finite gameplay replay remains next only after exact fixture rights and an independent expected gameplay result are established.
- [Phase 30]: Keep Atari 2600 recognition and refusal; twentysixhundo owns Atari 2600 execution.
- [Phase 30]: Keep public release references version-free and link the exact historical package receipt.
- [Phase 30]: Use a fix squash title for the normal milestone delivery PR so release-please selects a patch.
- [Phase 31]: One ROM-free C17 source serves the archive CMake and pkg-config routes and staged package checks.
- [Phase 31]: Enable pkg-config archive verification only on the existing Ubuntu 26.04 x64 CI lane.
- [Phase 31]: Require the missing-export negative control to match its specific CMake diagnostic.
- [Phase 31]: Keep all fault injection in the staged test driver; leave the documented example and public API unchanged.
- [Phase 31]: Require setup and result fault checks before emitting the staged quickstart success marker.
- [v13.0]: Improve CI feedback time starting with measured Windows ARM64 critical-path attribution; do not presume a workflow edit.
- [v13.0]: Preserve current and independent-base test inventories, fault controls, source identity, release equality, attestation and latest-install checks; reduce no required coverage.
- [v13.0]: Make no timeout, cache, topology, parallelism, resource or membership change without comparable completed measurements; one sample cannot justify a structural change.
- [v13.0]: Keep local `act`/local-runner preflight evidence distinct from hosted platform, permission, OIDC, artifact and release evidence.
- [v13.0]: A documented no-change disposition is an acceptable milestone outcome when the measured evidence supports no safe reduction.
- [v15.0]: Use normal hosted CI after a focused local preflight. Attribute timings to their executed source and require repeated comparable measurements and equivalent fault rejection for any speedup.
- [v16.0]: Phase 38 raises the property job cap and per-test scale provisionally, uses one owner-authorized hosted run from the branch, and calibrates only from complete results. This is a scoped change to the SEED-010 deferral.
- [v16.0]: After calibration, add `prop` to `report.needs` and drop `continue-on-error`, replacing the ten-successes rule. `prop` stays out of the required merge check.
- [v16.0]: A branch dispatch also runs `report`, which may write the rolling Nightly issue.
- [v16.0]: Phase 39 does not depend on Phase 38.
- [Phase 58]: No title case selected: no observed difference has an independent source showing the runner is wrong; the core stays unchanged.
- [Phase 58]: No CI change: the longer main run is Windows ARM64 job time with no isolated removable cost.
- [Phase 59]: Published the five-title comparison with no selected case; TITLE-05 stays pending until main CI and Release are evaluated.

### Pending Todos
The [Windows path follow-up](todos/completed/2026-11-17-define-extended-windows-output-path-support.md) was completed in Phase 29. Other todos/seeds retain their dispositions. Root remains canonical and older dirty worktrees require content/ancestry reconciliation before import. See [workspace reconciliation](debug/workspace-reconciliation-2026-11-10.md).
### Blockers/Concerns
- [Phase 59]: Pinned-list rows stay not evaluated (`tools/compat_doc.cmake` rejects a pass on them, and CI cannot re-judge a commercial-image result). Publish verified results in the compatibility docs.
- The first calibrated scheduled Nightly passed on v21.0 delivery source. Phase 50 reviews it alongside exact-source CI and Release receipts. [Successor review](research/next-milestone/2026-12-15-v21.0-successor-review.md#v220-scope-recheck)
- v10.0 is complete and shipped as stable v0.17.0. PR #77 and release PR #78 merged; main CI [44214206424](https://github.com/szTheory/muhtari/actions/runs/44214206424) and Release [44214206354](https://github.com/szTheory/muhtari/actions/runs/44214206354) passed on source `333380b118f62b618cb6df29cdfdd4388efc7b22`. The two newly acknowledged v10.0 items are recorded as deferred; 50 earlier acknowledgments retain their original verdicts. Nine deferred v3.0 requirements remain open: TUNE-06/07, PLAY-01–04 and FRONT-02–04. The denied Phase 12 diagnostic-app request must not be retried; original Phase 12/14 host/remote stops, spent allowances, expired windows and no-retry limits remain binding.
- GameDrive implementation remains NO-GO pending authoritative timing/framing, a lawful independent exact-profile PCM oracle and finite resource facts. Preserve the [v8.0 qualification](milestones/v8.0-phases/24-qualify-the-gamedrive-audio-contract/24-QUALIFICATION.md); no unlicensed sample/encoder source is permitted.
- Phase 21's spec-less probe remains unresolved and nonblocking. No retail, physical hardware or owner-device acceptance is inferred. LibFuturo owns browser/host routes; Playstead owns player integration; twentysixhundo owns Atari 2600.
- The original Phase 27 PR 77 one-push observation cap is spent; it authorizes no further update or retry. The historical source-authorization claim on `2160cfd` remains unverified. Subsequent PR 77 merge and v0.17.0 release evidence do not reopen that scope; see the [v10.0 records](milestones/v10.0-phases/27-headless-developer-trace/).
- v11.0 shipped as stable v0.18.0. PR #84 merged; final main CI [44627149615](https://github.com/szTheory/muhtari/actions/runs/44627149615) and Release [44627149696](https://github.com/szTheory/muhtari/actions/runs/44627149696) passed, with all 20 assets and the latest-install check. No owner-device or real-host run was required or claimed.
- v12.0 shipped as stable v0.18.1. PR #85 merged as `3686819b`; release PR #86 merged as `a051a3b3`. Main CI [44726104022](https://github.com/szTheory/muhtari/actions/runs/44726104022), Release [44726103946](https://github.com/szTheory/muhtari/actions/runs/44726103946) and its latest-install check passed. The [v12.0 audit](milestones/v12.0-MILESTONE-AUDIT.md) retains the evidence and four non-blocking follow-ups; no owner-device or real-host run was required or claimed.
- v13.0 measured Windows ARM64 independent-base cost at about 25–27 minutes and isolated publisher fault controls as the largest case. Phase 36 attributed the publisher control costs to rehearsal lifecycle and attestation. See the [v13.0 audit](milestones/v13.0-MILESTONE-AUDIT.md).

## Deferred Items
At v12.0 close, one pre-existing Phase 30 whitespace item was newly acknowledged; 51 earlier items remain suppressed with their original verdicts. Suppression expires if the artifact changes. At v11.0 close, no new items were acknowledged; at v10.0 close, two items were newly acknowledged; 50 earlier items remained suppressed. At v9.0 close, no new items were acknowledged. At v8.0 close, no new items were acknowledged; at v7.0 close, one debug-session item was newly acknowledged and 49 were carried forward. Its `unknown` verdict is preserved. Earlier disclosures from v3.0 and prior closes remain below.

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | 30/deferred-items.md: pre-existing trailing whitespace outside Phase 30 plan scope | acknowledged | 2026-11-20 | v12.0 |
| todos | 2026-11-17-define-extended-windows-output-path-support.md (presence-only) | acknowledged | 2026-11-17 | v10.0 |
| deferred_items | 27/deferred-items.md: - The optional GSD WINDOWS deviation append was rejected because the existing register's frontmatter counts disagree with its entries: frontmatter reports 17 open, 0 waived, 35 fixed, 52 total; entries count 16 open, 0 waived, 36 fixed, 52 total. Reconcile the shared register before the next append. No repair was attempted because the count mismatch predates and is outside this plan. | acknowledged | 2026-11-17 | v10.0 |
| debug_sessions | workspace-reconciliation-2026-11-13 | unknown | 2026-11-14 | v7.0 |
| debug_sessions | phase12-capture-live-proposal | executed-terminal-failure | 2026-11-10 | v3.0 |
| debug_sessions | phase12-diagnostics-live-proposal | executed-terminal-failure | 2026-11-10 | v3.0 |
| debug_sessions | phase12-held-capture-diagnosis | local-repair-and-approved-cap-amendment-verified-host-proof-pending | 2026-11-10 | v3.0 |
| debug_sessions | phase12-hosted-input-tracer-proposal | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-input-gap-next-scope | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-input-tracer-proposal | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-intel-budget-review | local-correction-verified-live-closed | 2026-11-10 | v3.0 |
| debug_sessions | phase12-live-proposal | terminal-failed-allowance-spent | 2026-11-10 | v3.0 |
| debug_sessions | phase12-openbios-observability-scope | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-packaged-input-tracer | investigating | 2026-11-10 | v3.0 |
| debug_sessions | phase12-portability-repair-proposal | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-publication-diagnostic-proposal | unknown | 2026-11-10 | v3.0 |
| debug_sessions | phase12-wasi-local-proposal | complete-local | 2026-11-10 | v3.0 |
| debug_sessions | phase14-title-pin-self-test | investigating | 2026-11-10 | v3.0 |
| debug_sessions | workspace-reconciliation-2026-11-10 | unknown | 2026-11-10 | v3.0 |
| seeds | SEED-261030-tt4 | dormant | 2026-11-10 | v3.0 |
| seeds | SEED-261030-zk3 | dormant | 2026-11-10 | v3.0 |
| uat_gaps | 12/12-UAT.md | partial | 2026-11-10 | v3.0 |
| verification_gaps | 12/12-VERIFICATION.md | gaps_found | 2026-11-10 | v3.0 |
| verification_gaps | 14/14-VERIFICATION.md | gaps_found | 2026-11-10 | v3.0 |
| deferred_items | 13/deferred-items.md: Windows ledger mismatch, unavailable rcheevos source, test-first evidence, docs budget | acknowledged | 2026-11-10 | v3.0 |
| deferred_items | 14/deferred-items.md: Windows ledger mismatch, lint notes, prior host failures and pending frontend proof | acknowledged | 2026-11-10 | v3.0 |
| todos | 2026-10-29-keep-the-phase-11-first-review-info-findings.md | presence-only | 2026-10-29 | v2.0 |
| seeds | SEED-009 | dormant | 2026-10-29 | v2.0 |
| seeds | SEED-010 | dormant | 2026-10-29 | v2.0 |
| seeds | SEED-011 | dormant | 2026-10-29 | v2.0 |
| seeds | SEED-012 | dormant | 2026-10-29 | v2.0 |
| seeds | SEED-013 | dormant | 2026-10-29 | v2.0 |
| seeds | SEED-014 | dormant | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Tooling seed: release-called Windows arm64 run39706506980/job119588102339 times out unchanged `built.openbios` at1.24s against1s, causing12 fixture-dependent tests not to run; the native workflow exits8 and produces no quality evidence. The native digest control is not the failure. Retain the timeout and missing-evidence rejection; retry the same commit and record both attempts rather than claiming a source repair. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Advisory WASM seed: release-called run39832530253 attempt2/job120020998725 loses a pinned-tool fetch with `curl` exit35, connection reset, before tests; its inventory step and rehearsal/install/cleanup skip. Called `CI required` and quality pass, authentic eight-artifact join passes, and direct current WASM passes. Overall Release remains failure. Preserve the advisory status and failed evidence; no further rerun or source edit is part of recovery acceptance. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Tooling seed: installed actionlint rejects the inherited `concurrency.queue: max` in release.yml, while GitHub accepts and executes that workflow. Focused schema validation suppresses only that unsupported syntax and the already known hosted runner labels. No workflow concurrency or safety control changes to satisfy the older validator. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Tooling seed reproduced during quality integration: both Windows native workflows fail the existing `policy.digest.controls` at `tests/policy/digest.cmake:52` with `digest valid preview failed: no such file or directory`, exit8. The new quality controls pass; required Windows observation/base artifacts cannot be produced. Evidence: https://github.com/szTheory/muhtari/actions/runs/39694430448/job/119548291959 and job119548291973. The digest source is unchanged by this plan. Preserve its control and route a scoped tooling repair; no product requirement is added. status: fixed by scoped debug; CI39699892851 Windows current609+6/base605+6 accepted, tests retained | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Intermittent tooling observation: run39697609787 x64 job119559093658 built trusted base65b360d successfully but its DLL-CRT consumer emitted no output. The identical unchanged base subsequently passes full605+6 on x64 and arm64 in runs39698420789/39699026057/39699892851. Reobserved in run39839399512 attempt1/job120036186384: current609+6 and inventories pass, then unchanged-base605 install.consumer emits no output and fails its required output regex after2.19s. One unchanged-head Windows job rerun succeeds in attempt2/job120039214618. No cause or source fix is claimed; failed-base rejection, timeouts and workloads remain. This is a seed, not a new requirement. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Tooling seed: full actionlint reports SC2017 and SC2059 in the unchanged RetroArch pixel negative-control shell. Schema/action validation with shellcheck disabled passes. No pipeline control is weakened to silence these inherited advisory diagnostics. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 05/deferred-items.md: Tooling seed: `tests/cmake/budgets.cmake` accepts `-DROOT=.` but its relative document glob observes only the README/header (two files). The registered `docs.budgets` test supplies the absolute source root and correctly rejects oversized documents; use an absolute root for direct checks. Reproduced with `cmake -DROOT=. -P tests/cmake/budgets.cmake` versus `cmake -DROOT="$PWD" -P tests/cmake/budgets.cmake`, exits 0/1 while the candidate testing page exceeded its unchanged budget. Out of scope for this plan; no production check was weakened or removed. status: open | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |
| deferred_items | 11/deferred-items.md: Found in plan 04  - `diag.bankset_tracer` and `diag.bankset` both write `build/ci/tests/diag/bankset/32n/` and carry no resource lock, so under `ctest -j` one can read the other's `pixels.png` half written (`bankset --bankset-png ... png: chunk longer than the file`). Seen once in `cmake --workflow --preset ci`; passes alone and on rerun. Not caused by plan 04; a fix is a `RESOURCE_LOCK` or a separate output directory in `tests/diag/tests.cmake`.  Resolved in the gap round: `diag.bankset` now writes `build/<preset>/tests/diag/bankset-matrix/` and `diag.bankset_tracer` keeps `build/<preset>/tests/diag/bankset/`, so the two tests share no output file. | acknowledged; historical disposition retained | 2026-10-29 | v2.0 |

## Session Continuity

Last session: 2026-12-17T02:50:38.695Z
Stopped at: Completed 59-01-PLAN.md
Resume file: None

## Operator Next Steps

- Continue v26.0 with /gsd-autonomous --from 59
