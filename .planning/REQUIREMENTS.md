# Requirements: v22.0 Practice-reset qualification

**Defined:** 2026-12-16

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v22.0 Requirements

### Milestone tune-up

- [x] **TUNE-21**: Review recent exact-source CI, Release and the calibrated
  scheduled Nightly. Record the largest measured bottleneck and any supported
  maintenance action. Preserve required coverage, fault rejection and test
  limits unless comparable evidence supports a change.

### Practice reset

- [x] **RESET-01**: A host integrator can identify the exact generated
  first-party SuperGame Motion image and configuration, and verify that P1
  Right moves the square from 32 to 96. The integrator can identify CPU
  `$4000` as the writable cartridge-RAM position byte through the loaded
  libretro module's descriptor. Record the first blocking prerequisite if
  the existing route cannot be qualified.
- [x] **RESET-02**: On a qualified image, an offline host can write 32 once
  and observe the square return from 96 to 32. An omission control leaves
  the square at 96. The harness refuses a different image before writing.
- [x] **RESET-03**: On the qualified route, an offline host can undo the edit
  and observe the square at 96 again. Saving and loading the two positions
  reproduces their corresponding visible outcomes without reapplying the
  edit, and repetition produces the same results.
- [ ] **RESET-04**: An integrator can reproduce the qualified behavior with
  a built core and generated fixture, or find the first blocker and evidence
  needed to proceed. A qualified regression test runs through the ordinary
  CI workflow. Verify required main CI and Release evaluation at delivery.

## Future requirements

- Qualify a named frontend only when there is evidence for its address
  route and a consumer need for that workflow.
- Investigate Windows ARM64 independent-base CI when comparable runs
  isolate a specific cost that can be removed with equivalent checks.

## Out of scope

This scope uses one first-party image and the current libretro contract.
Changes to emulated behavior, memory surfaces, API, ABI or save-state formats
require separate scope. General cheat formats, cheat engines, frontend UI,
retail-game claims and live host or device checks remain deferred.

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-21 | Phase 50 | Complete |
| RESET-01 | Phase 50 | Complete |
| RESET-02 | Phase 51 | Complete |
| RESET-03 | Phase 51 | Complete |
| RESET-04 | Phase 51 | Hosted delivery pending |
