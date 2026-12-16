# Requirements: v21.0 Atari 7800 play-session qualification

**Defined:** 2026-12-15

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v21.0 Requirements

### Milestone tune-up

- [x] **TUNE-20**: Review exact-source delivery, CI timing and relevant
  quality risks. Record the maintenance decision and review the calibrated
  scheduled Nightly independently when it runs. Preserve required coverage
  and limits pending comparable evidence.

### Play session

- [x] **SESSION-01**: An integrator can identify the creator's standard
  BOMB MAN 7800 v1.0 A78 by hash and reproduce the tested board, boot,
  region, and control settings using a lawfully obtained local copy.
  Record the blocking prerequisite if the exact image or profile cannot
  be qualified.
- [x] **SESSION-02**: A developer can reproduce one bounded solo gameplay
  event beyond setup with a repeatable input sequence and a versioned
  independent reference observation. Record where qualification stops if
  a repeatable reference observation is unavailable.
- [x] **SESSION-03**: A developer can reproduce the qualified outcome
  through the runner on repeat and verify that an input omission control
  distinguishes the selected action. For a discrepancy, record the first
  observable divergence and smallest reproducible case.
- [x] **SESSION-04**: An integrator can compare uninterrupted play with
  runner snapshot save/load at a fixed call, including the observable
  suffix after reload. Record the concrete reason if continuation cannot
  be assessed for the selected sequence.
- [ ] **SESSION-05**: A player or integrator can find the reproducible
  result, commands and scope limits, or the exact blocker and evidence
  needed to resume. Verify required main CI and Release evaluation using
  the ordinary delivery route.

## Future requirements

- Add a small named title set once demand and this qualification method
  justify it. Keep practice reset as an independent candidate.

## Out of scope

Core behavior, public API/ABI, save-state contract and host changes need a
separate scope decision. This milestone covers one input sequence and the
selected profile. ROM and capture bytes stay out of the repository and
hosted CI for this qualification. Existing live host and remote stops apply.

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-20 | Phase 48 | Complete |
| SESSION-01 | Phase 48 | Complete |
| SESSION-02 | Phase 48 | Complete |
| SESSION-03 | Phase 49 | Complete |
| SESSION-04 | Phase 49 | Complete |
| SESSION-05 | Phase 49 | Awaiting main CI and Release |
