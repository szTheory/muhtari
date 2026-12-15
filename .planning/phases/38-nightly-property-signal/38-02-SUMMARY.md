---
phase: 38-nightly-property-signal
plan: 02
subsystem: ci
tags: [nightly, property-tests, calibration]
requires: [38-01]
provides: [calibrated prop bounds, prop failures reported in the Nightly issue]
key-files:
  modified: [.github/workflows/nightly.yml, tests/policy/nightly.cmake, docs/testing.md, docs/emulation-tests.md, docs/hardware/bus.md, .planning/seeds/SEED-010-nightly-prop-calibration.md]
key-decisions:
  - Scale 49 and a 38-minute cap, twice one hosted run (49471579094), provisional
  - prop joins report.needs and loses its failure tolerance; still not a required merge check
requirements-completed: [NIGHT-02, NIGHT-03]
coverage:
  - id: NIGHT-02
    description: Per-test scale and job cap are twice the slowest measured time, run ID beside each
    requirement: NIGHT-02
    verification:
      kind: other
      ref: Task 1 automated check plus tests/cmake/timeouts.cmake
      status: passed
    human_judgment: false
  - id: NIGHT-03
    description: A failed or cancelled prop job reaches the Nightly report and rolling issue; prop is not a merge check
    requirement: NIGHT-03
    verification:
      kind: unit
      ref: tests/policy/nightly.cmake with two rejecting controls; stub-gh report simulation for failure and cancelled
      status: passed
    human_judgment: false
status: complete
actuals:
  tokens: 6000
  tasks: 3
  commits: 4
plan_head_before: 69e5a48ffd05d3bbfaeabb4e7a1418a3a1732bcb
plan_head_after: c2683c3d7103b2999b7ced064f2bdd1006ad7bba
---

# Phase 38 Plan 02: Calibrate and report nightly properties Summary

Scale 49 and a 38-minute cap now derive from the recorded hosted run, and a failed or cancelled property job fails the Nightly report and opens its issue.

## Deviations from Plan

**1. [Rule 3 - Blocking] docs/testing.md budget.** The first doc edit exceeded 40960 bytes (docs.budgets failed in the first full workflow run); wording was shortened in a follow-up commit and the workflow then passed.

## Verification

`cmake --workflow --preset ci` exits 0. The simulated report with prop failure and cancelled each printed the failure and created an issue. `tests/prop` is unchanged from origin/main. No dispatch or push happened.

## Known Stubs

None.

## Self-Check: PASSED
