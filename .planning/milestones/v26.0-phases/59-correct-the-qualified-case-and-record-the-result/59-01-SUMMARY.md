---
phase: 59-correct-the-qualified-case-and-record-the-result
plan: "01"
subsystem: docs
tags:
  - compatibility
  - prosystem-reference
requires:
  - phase: 58-tune-up-and-compare-titles
    provides: "Five-title comparison record with no selected case"
provides:
  - "docs/title-comparison.md with inputs, differences, missing evidence and limits"
  - "Five-title comparison subsection in the generated compatibility page"
affects:
  - "v26.0 delivery"
actuals:
  tokens: 1900
  tasks: 2
  commits: 1
commits: 1
plan_head_before: 4ede8fa975be413dc9c0211aad19685cb785e3f6
plan_head_after: a6f5b8c8353b3e10b8d04e454ded367c9dbf2735
key-files:
  created:
    - docs/title-comparison.md
  modified:
    - tools/compat_doc.cmake
    - docs/compatibility.md
key-decisions:
  - "Selected case none: no correction and no new regression; core and ledger unchanged."
  - "TITLE-05 stays pending in REQUIREMENTS.md until main CI and Release are evaluated at delivery."
requirements-completed:
  - TITLE-04
  - TITLE-05
coverage:
  - id: D1
    description: "No case qualified, so the core and ledger are unchanged and the missing evidence is recorded"
    requirement: TITLE-04
    verification:
      - kind: other
        ref: "git diff --quiet origin/main -- src include runner libretro tests/compat/ledger.csv (exit 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Comparison guide whose hashes and schedule rows match the source record"
    requirement: TITLE-05
    verification:
      - kind: other
        ref: "python3 -I comparison of SHA-1, SHA-256, title pairing and all five schedule tables against 58-COMPARISON.md (all match)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Compatibility page links the guide and is fresh"
    requirement: TITLE-05
    verification:
      - kind: integration
        ref: "ctest --test-dir build/ci -R compat_doc_fresh and docs.budgets (4 of 4, exit 0)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Full local gate passes"
    requirement: TITLE-05
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci (exit 0)"
        status: pass
    human_judgment: false
duration: 4min
completed: 2026-12-16
status: complete
---

# Phase 59 Plan 01: Record the comparison result Summary

**Selected case: none. The five-title comparison is published with its inputs, limits and missing evidence, and the core and ledger are unchanged.**

## Performance

- Duration: about 4 minutes
- Completed: 2026-12-16
- Tasks: 2
- Repository files changed: 3

## Accomplishments

- `docs/title-comparison.md` records the inputs, the five schedules, 13 observed differences, the missing evidence by group and the limits.
- `docs/compatibility.md` has a short subsection under Claims linking it. It was regenerated from `tools/compat_doc.cmake`; no table row changed.

## Task Commits

1. Task 1, publish the comparison: `a6f5b8c8` (docs)
2. Task 2, run the gate and record the outcome: no repository change; recorded in this summary.

The tracer gate was re-run after the commit and passed.

## Commands

| Command | Exit |
| --- | --- |
| `cmake -DLEDGER=... -DOUT=docs/compatibility.md -P tools/compat_doc.cmake` | 0 |
| `cmake --preset ci && ctest --test-dir build/ci --no-tests=error -R ...` (task 1 verify) | 0 |
| `sh scripts/hygiene.sh --tree` | 0 |
| `cmake --workflow --preset ci` (741 tests, then 9 release tests) | 0 |
| `git diff --quiet origin/main -- src include runner libretro tests/compat/ledger.csv` | 0 |

## Delivery: pending

TITLE-05 also requires main CI and Release evaluation. That is **not yet
established**; nothing was pushed. The orchestrator confirms it after
execution. `requirements-completed` above copies the plan's list; the
TITLE-05 checkbox in REQUIREMENTS.md is left unchecked until then.

`.planning/PRODUCT-ROADMAP.md` already records the no-case outcome and was
not edited.

## Deviations from Plan

None in the repository changes. The TITLE-05 checkbox is deferred as described above.

## Known Stubs

None.

## Self-Check: PASSED

`docs/title-comparison.md` exists and commit `a6f5b8c8` is on the branch.
