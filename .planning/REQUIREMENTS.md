# Requirements: v26.0 Title blocker search

**Defined:** 2026-12-16

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v26.0 Requirements

### Milestone tune-up

- [x] **TUNE-25**: A maintainer can trace the current maintenance decision
  to source-specific CI, Release and scheduled Nightly receipts, including
  queue, critical path, durations, cancellations and retained coverage.

### Title comparison

- [x] **TITLE-01**: A developer can see which locally held titles were chosen,
  identified by their pinned-list hashes and covering distinct board types,
  with a fixed scripted input for each. If no suitable set is held, the exact
  gap is recorded.
- [x] **TITLE-02**: A developer can reproduce each title's run on the runner and
  the released ProSystem reference in fresh processes, with any visible
  difference located by call.
- [x] **TITLE-03**: A developer can see the differences ranked by player impact
  and by whether a source independent of both emulators can decide the right
  behavior, with one case selected or none.

### Outcome

- [x] **TITLE-04**: A player gets a tested correction for the selected case,
  backed by the independent source and an owned regression. If no case
  qualifies, the core is unchanged and the missing evidence is recorded.
- [x] **TITLE-05**: A player can find what was verified, with its inputs and
  limits, in the compatibility docs. Pinned-list rows stay not evaluated, as
  the existing ledger rule requires. Required main CI and Release evaluation
  pass at delivery.

## Future requirements

- A Choplifter startup timing rule requires a hardware-backed observation
  and an owned diagnostic that separates the proposed rule from the current one.

## Out of scope

| Scope | Boundary |
| --- | --- |
| Universal compatibility | Results cover only the chosen titles, inputs and profiles. Untested rows stay unknown. |
| Commercial media | ROM, BIOS, movie, state and capture bytes stay local. |
| Reference source | The reference runs only as a released binary. Agreement with it alone does not justify a core change. |
| Interfaces | Public API, ABI, state formats, dependencies and the three deliverables are unchanged. Existing host and remote stops apply. |

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-25 | Phase 58 | Complete |
| TITLE-01 | Phase 58 | Complete |
| TITLE-02 | Phase 58 | Complete |
| TITLE-03 | Phase 58 | Complete |
| TITLE-04 | Phase 59 | Complete |
| TITLE-05 | Phase 59 | Complete |

Coverage: 6 of 6 v26.0 requirements mapped, none twice.
