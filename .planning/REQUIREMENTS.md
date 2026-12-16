# Requirements: v24.0 Choplifter NTSC rescue qualification

**Defined:** 2026-12-16

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v24.0 Requirements

### Milestone tune-up

- [x] **TUNE-23**: A maintainer can identify the applicable CI, Release and
  scheduled Nightly evidence, and see the maintenance decision with its timing
  and coverage rationale.

### Rescue qualification

- [x] **RESCUE-01**: A developer can identify the exact lawful local Choplifter!
  (NTSC) image and reproduce the tested linear cartridge, region, boot and
  controller profile. If qualification stops at intake, record the missing
  prerequisite and the evidence needed to resume.
- [x] **RESCUE-02**: A developer can establish one observable hostage return to
  base in a pinned released reference binary. Repeat the action and matched
  omission in fresh processes. The omission must leave the rescue uncredited
  within the same bounded interval. Record the cause if the reference cannot
  qualify the outcome.
- [x] **RESCUE-03**: A developer can replay the qualified action and omission
  inputs on pinned Muhtari runner source in fresh processes and assess the same
  rescue outcome. Record the first observable divergence and smallest
  reproducible case when the outcomes differ. Record missing reference
  evidence as a blocker when comparison is unavailable.
- [ ] **RESCUE-04**: A player can find the bounded result, tested conditions
  and reproduction instructions, or the exact blocker, in the compatibility
  guide. Preserve generated ledger status and verify required main CI and
  Release evaluation at ordinary delivery.

## Future requirements

- A reproducible divergence can justify a separately scoped correction.
- Named frontend practice-reset qualification depends on a concrete integrator
  use case and evidence of that frontend's memory address route.

## Out of scope

| Scope | Boundary |
| --- | --- |
| Broader gameplay claims | One rescue on the pinned NTSC profile. PAL, full playthrough and snapshot continuation need their own evidence. |
| Runtime, API/ABI, save-state and package changes | Require a separate scope decision. |
| Fixture publication and hosted gameplay | ROMs, movies, snapshots, captures and raw logs stay local. Existing host and remote stops carry forward. |

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-23 | Phase 54 | Verified |
| RESCUE-01 | Phase 54 | Verified |
| RESCUE-02 | Phase 54 | Verified |
| RESCUE-03 | Phase 55 | Verified |
| RESCUE-04 | Phase 55 | Pending |
