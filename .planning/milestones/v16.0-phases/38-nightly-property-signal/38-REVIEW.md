---
phase: 38-nightly-property-signal
reviewed: 2026-12-15T00:00:00Z
depth: standard
files_reviewed: 4
files_reviewed_list:
  - .github/workflows/nightly.yml
  - tests/policy/nightly.cmake
  - docs/testing.md
  - docs/emulation-tests.md
findings:
  critical: 0
  warning: 2
  info: 2
  total: 4
status: issues_found
---

# Phase 38: Code Review Report

**Depth:** standard. **Status:** issues_found

## Summary

Workflow logic is sound. On pull_request, `prop` is skipped and `report` is excluded by its own `if`, so a PR run cannot fail on a skipped prop. On schedule and dispatch, `prop` always runs. The jq check `all(.result == "success")` treats `skipped` and `cancelled` as failure, which is the safe direction. Arithmetic checks out: 2 x 942.44 / 39 = 48.3, so scale 49 and 1,911 s per test. 2 x 1133 s = 37.8 min, so a 38 min cap. Prop tests have a base timeout of 39 (Windows-only exception does not apply here).

## Warnings

### WR-01: Policy `needs` check can pass without `report` needing `prop`

**File:** `tests/policy/nightly.cmake:37`
**Issue:** The regex `needs: \[[^]\n]*prop\]` is not scoped to the `report` job. It matches any job whose `needs:` list ends in `prop` (or `...prop]`, including a name like `myprop`). A future job that needs prop would satisfy the check while `report` drops it. The `, prop]` control only proves the current text.
**Fix:** Extract the `\n  report:\n(...)` block as is done for `prop`, then match `needs: \[[^]\n]*[ \[]prop[],]` inside it.

### WR-02: docs/testing.md says a PR runs "the whole workflow"

**File:** `docs/testing.md:316`
**Issue:** After this phase a PR skips `prop` and `report`. The sentence "A pull request runs the whole workflow, writing no issue" is now false. The paragraph's other changes are fine, but line 316 is also far over the doc's wrap width. "Bounds: 2x one run, provisional" does not say which run or measurement.
**Fix:** Write "runs every job but `prop` and `report`", and re-wrap the paragraph.

## Info

### IN-01: Policy does not pin the report's decision logic

**File:** `tests/policy/nightly.cmake:33-58`
**Issue:** Nothing checks that `report` keeps `if: always()` or the `all(.result == "success")` test. Weakening either would leave the policy green.
**Fix:** Optional. Assert both strings inside the report block.

### IN-02: Job cap has only 2x headroom from a single run

**File:** `.github/workflows/nightly.yml:185`
**Issue:** The 38 min cap and scale 49 come from one sample (n=1), and the workflow marks both provisional. A slow runner day could time out `prop`. That now opens a nightly issue, so this produces noise but not a hidden failure.
**Fix:** Recalibrate after several nights, as the seed says.

## Disposition

- WR-01: fixed. The policy now reads `needs` from the report job's block only. A fault copy with `needs: [prop]` on another job is rejected (exit 1); the real workflow passes.
- WR-02: not changed. `prop` has never run on pull requests, so the sentence was already inexact before this milestone, and `docs/testing.md` has under 10 bytes of budget.
- IN-01, IN-02: accepted. The 38-minute cap stays provisional on one run, as recorded.
