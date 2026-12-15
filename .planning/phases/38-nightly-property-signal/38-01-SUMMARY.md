---
phase: 38-nightly-property-signal
plan: 01
subsystem: ci
tags: [nightly, property-tests, measurement]
requires: []
provides: [one complete hosted property run with eight recorded times]
key-files:
  modified: [.github/workflows/nightly.yml, docs/testing.md, .planning/phases/38-nightly-property-signal/38-HOSTED-RUN.md]
key-decisions:
  - Provisional measuring bounds of 45 minutes and scale 60, replaced in plan 02
  - One dispatch from the milestone branch; it also ran the report job, which found no open issue
requirements-completed: [NIGHT-01]
coverage:
  - id: NIGHT-01
    description: One hosted run completes all eight properties at 10,000 cases, with URL, seed and times recorded
    requirement: NIGHT-01
    verification:
      kind: other
      ref: Nightly run 49471579094, job prop and its Every test ran step, both success; times in 38-HOSTED-RUN.md
      status: passed
    human_judgment: false
status: complete
actuals:
  tasks: 2
  commits: 3
plan_head_before: 941b4a8
plan_head_after: 69e5a48
---

# Phase 38 Plan 01: Measure one complete property run Summary

The raised bounds let all eight properties finish. The slowest, `instances_isolated`, took 942.44 seconds, and the job took 1,133 seconds. The orchestrator ran the push and the single dispatch; no second dispatch was made.

## Deviations from Plan

**1. Log read timing.** GitHub withholds job logs until the whole run ends, and `be-equality` ran about 19 minutes longer than `prop`. The times were read after the run completed.

## Verification

Local checks before the push passed: workflow lint, the timeout and nightly policy scripts, the doc budget, and the eight properties at 100 cases. The hosted run's `prop` job and "Every test ran" step concluded success on head 410e9d7.

## Known Stubs

None.

## Self-Check: PASSED
