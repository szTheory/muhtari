---
phase: 40-digest-minutes
plan: 01
subsystem: ci-digest
status: complete
tags: [digest, runner-minutes, policy-test]
requirements-completed:
  - DIGEST-01
  - DIGEST-02
  - DIGEST-03
coverage:
  - id: DIGEST-01
    description: A month with one never-finished job still prints runner minutes and minutes per merged PR from the timed jobs.
    requirement: DIGEST-01
    verification:
      kind: integration
      ref: policy.digest.controls
      status: passed
    human_judgment: false
  - id: DIGEST-02
    description: The monthly block always states how many non-skipped jobs were left out for lacking timestamps, 0 when none.
    requirement: DIGEST-02
    verification:
      kind: integration
      ref: policy.digest.controls
      status: passed
    human_judgment: false
  - id: DIGEST-03
    description: The policy test fails on the previous script and passes on the new one; a month with no timed job reads unavailable.
    requirement: DIGEST-03
    verification:
      kind: integration
      ref: policy.digest.controls
      status: passed
    human_judgment: false
key-files:
  modified:
    - tests/policy/digest.cmake
    - scripts/digest.sh
    - docs/maintaining.md
metrics:
  tasks: 3
  commits: 3
actuals:
  tasks: 3
  commits: 3
---

# Phase 40 Plan 01: Digest minutes Summary

The monthly digest now sums runner minutes from jobs with both timestamps, reports how many jobs it left out, and says unavailable only when no job is timed.

## Evidence (commands and exit statuses)

- Red, against the unchanged script: `cmake -DROOT="$PWD" -DWORK="$PWD/build/policy/digest_fixture_red" -P tests/policy/digest.cmake` exit 1, failing on "digest assertion: default report must state left-out 0".
- Green: the same command (work dir `digest_fixture_green`) after the script change, exit 0.
- Registered test: `ctest --test-dir build/ci -R '^policy\.digest\.controls$'` exit 0 (1 test passed).
- `cmake -DROOT="$PWD" -P tests/cmake/budgets.cmake` exit 0; `sh -n scripts/digest.sh` exit 0.
- The full `cmake --workflow --preset ci` was not rerun locally; it runs at ship (hosted CI). The change is a policy test, a report script and one doc paragraph.

## Behaviour notes

- Start-time boundary: the left-out count covers non-skipped jobs that started in the window but have no completion time. A job with no start time is outside the window selection and is neither summed nor counted; evidence collection was not widened.
- All-skipped-untimed edge: a month whose jobs are all skipped and untimed now reads unavailable where the old script printed 0 minutes.
- The observed longest job line now reads unavailable (never "null seconds") when no job is timed.

## Deviations from Plan

None - plan executed as written.

## Commits

- f5e58aa test(40-01): cover partial and untimed digest months
- e7d6929 fix(40-01): sum timed jobs in monthly digest and count left-out jobs
- 1736797 docs(40-01): state the timed-jobs rule for digest minutes

## Self-Check: PASSED
