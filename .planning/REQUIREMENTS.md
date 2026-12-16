# Requirements: v25.0 Choplifter NTSC timing and landing diagnosis

**Defined:** 2026-12-16

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v25.0 Requirements

### Milestone tune-up

- [x] **TUNE-24**: A maintainer can trace the current maintenance decision
  to source-specific CI, Release and scheduled Nightly receipts, including
  queue, critical path, durations, cancellations and retained coverage.

### Replay diagnosis

- [x] **CHOP-01**: A developer can reestablish the short startup baseline on
  the pinned NTSC linear cartridge with fresh single-tap and neutral runs
  on the Muhtari runner and released ProSystem binary, or identify the exact
  prerequisite that blocks comparison.
- [x] **CHOP-02**: A developer can compare the original action and omission
  at startup, pickup and touchdown and use a bounded input alignment control
  to determine whether the later differences persist after startup alignment.
- [ ] **CHOP-03**: A player can find the diagnosis, its reproduction conditions
  and limits, or the precise missing evidence, in the compatibility guide.
  Preserve the ledger's boot predicate and verify required main CI and
  Release evaluation at delivery.

## Future requirements

- A core timing correction requires an independent hardware-backed invariant
  and a repeatable owned regression that discriminates the proposed rule from
  current behavior. Reconsider implementation scope when that evidence exists.
- Practice reset in a named frontend requires a concrete integrator use case
  and a verified cartridge-RAM access route.

## Out of scope

| Scope | Boundary |
| --- | --- |
| Gameplay qualification | Evidence is specific to the pinned NTSC profile and rescue route. PAL, other titles and full playthroughs require separate evidence. |
| Compatibility and host changes | Public API, ABI, save formats, dependencies and frontend behavior retain their existing contracts. Existing host and manual remote stops apply. |
| Commercial fixture publication | ROM, replay, state, capture and raw trace bytes stay local. |

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-24 | Phase 56 | Verified |
| CHOP-01 | Phase 56 | Verified |
| CHOP-02 | Phase 57 | Verified |
| CHOP-03 | Phase 57 | Guide verified; main delivery pending |
