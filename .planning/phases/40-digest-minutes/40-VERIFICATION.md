---
phase: 40-digest-minutes
verified: 2026-12-15T12:00:00Z
status: passed
score: 4/4 must-haves verified
covered_files:
  - .planning/phases/40-digest-minutes/40-01-PLAN.md
  - .planning/phases/40-digest-minutes/40-01-SUMMARY.md
  - docs/maintaining.md
  - scripts/digest.sh
  - tests/policy/digest.cmake
covered_digest: "v4:sha256:04121cceceb7da1239b030d929d844d2c8c51f256b1183ad32003eb061d6e527"
behavior_unverified: 0
---

# Phase 40: Digest minutes Verification Report

**Goal:** A maintainer reading the monthly digest gets runner minutes and minutes per merged PR from the jobs that have timestamps, with the excluded count shown.
**Re-verification:** No

## Criteria

| # | Criterion | Status | Evidence |
|---|-----------|--------|----------|
| 1 | A fixture with one cancelled, timestamp-less job still prints a minutes total and per-PR figure (DIGEST-01) | VERIFIED | `scripts/digest.sh` now builds `$timed` (jobs with both timestamps) and sums only those, so `unavailable` appears only when `$timed` is empty. The `partial` fake-gh case in `tests/policy/digest.cmake` (cancelled attempt 1 with `completed_at` null, a 90 s timed attempt 2, one merged PR) asserts `Runner minutes: 1.5 (`, `Minutes per merged PR: 1.5.` and `Observed longest job: 90 seconds`. `ctest --test-dir build/ci -R '^policy\.digest\.controls$'` exit 0, 1 test passed. |
| 2 | The same output names how many jobs were left out for lacking timestamps (DIGEST-02) | VERIFIED | The monthly block always prints `Jobs left out of the minutes total (no timestamps): N.`, where N counts jobs with no seconds and conclusion other than skipped. The test asserts N=1 for `partial`, 2 for `none`, and 0 for the default, cancelled and control cases. `docs/maintaining.md` states the boundary: a job with no start time is outside the window selection and is not counted. |
| 3 | A fixture with no timestamped jobs still prints "unavailable" (DIGEST-02) | VERIFIED | The `none` case asserts `Runner minutes: unavailable`, `Minutes per merged PR: unavailable` and `Observed longest job: unavailable`, and that `null seconds` never appears. The longest-job guard moved from `$jobs|length==0` to `$timed|length==0`, which also removes the old bare-null output. |
| 4 | The digest policy test fails against the old behavior and passes against the new, in `cmake --workflow --preset ci` (DIGEST-03) | VERIFIED | I ran the new `tests/policy/digest.cmake` against a scratch copy of the tree with `origin/main`'s `scripts/digest.sh`: exit 1, `digest assertion: default report must state left-out 0`. Against the branch script it exits 0. The test is `policy.digest.controls`, listed at `tests/inventory/ci.txt:591` with label `policy`, so the CI preset runs it. I did not run the full workflow preset. |

## Other checks

- `cmake -DROOT=. -P tests/cmake/budgets.cmake` printed `budgets: 26 files within budget`, exit 0, so the longer `docs/maintaining.md` sentence is within budget.
- The existing cancelled and control cases still expect `Runner minutes: 2`, so the old all-timestamps arithmetic is unchanged.
- The diff touches only `scripts/digest.sh`, `tests/policy/digest.cmake` and `docs/maintaining.md` besides planning files. Evidence collection, the publisher privilege checks and the workflow are unchanged, and the test's workflow-contract assertions still pass.
- No stubs or debt markers in the changed lines.

## Not run

- The full `cmake --workflow --preset ci`. The named test was run alone through ctest against the existing `build/ci` tree.

## Gaps

None.
