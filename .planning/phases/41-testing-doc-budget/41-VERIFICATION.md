---
phase: 41-testing-doc-budget
verified: 2026-12-15T13:00:00Z
status: passed
score: 3/3 must-haves verified
covered_files:
  - .planning/phases/41-testing-doc-budget/41-01-PLAN.md
  - .planning/phases/41-testing-doc-budget/41-01-SUMMARY.md
  - docs/testing.md
covered_digest: "v4:sha256:b594232fed28a4ebc7d9ea107dfc3df233f0df5f35f19407e1643c6a89852075"
behavior_unverified: 0
---

# Phase 41: Testing doc budget Verification Report

**Goal:** `docs/testing.md` describes the nightly pull-request behavior correctly and sits comfortably inside its budget.
**Re-verification:** No

## Criteria

| # | Criterion | Status | Evidence |
|---|-----------|--------|----------|
| 1 | The nightly paragraph says a pull request runs the workflow, writes no issue, and only when a trigger-listed file changes (DOCS-01) | VERIFIED | The paragraph now reads: a pull request runs the workflow only when it changes a file in the trigger's `paths`, runs every job but `prop` and the report, so it writes no issue. Checked against `.github/workflows/nightly.yml`: `prop` has `if: github.event_name != 'pull_request'` (line 183) and `report` has `if: always() && github.event_name != 'pull_request'` (line 213), so the other jobs (`be-equality`, `bench`, `bench-wasm32`, `vectors-full`, `fuzz`) run. The listed paths match the `pull_request.paths` block exactly: the workflow, `be-equality.yml`, `CMakeLists.txt`, `CMakePresets.json`, `pins.txt`, `scripts/fetch-pin.sh`, and `cmake/`, `include/`, `libretro/`, `runner/`, `src/`, `tests/`, `tools/`. This is more precise than the requirement's "runs the workflow", and it is accurate. |
| 2 | The file is at least 200 bytes under its budget and the budget check passes (DOCS-02) | VERIFIED | `wc -c docs/testing.md` is 40713; the budget in `tests/cmake/budgets.cmake` is 40960, so headroom is 247 bytes (at least 200). `cmake -DROOT=. -P tests/cmake/budgets.cmake` printed `budgets: 26 files within budget`, exit 0. |
| 3 | No behavior described in the file is removed; only wording is shortened | VERIFIED | Diffed against `c596360:docs/testing.md`. Comparing backticked tokens, only `cmake --workflow --preset fuzz` and `cmake --workflow --preset vectors-full` vanished, merged into `cmake --workflow --preset <name>`; both lanes remain named in the lane table. Added tokens are the expanded trigger paths. Removed phrases are restatements of content kept elsewhere: the libFuzzer note (lane table `fuzz` row, line 51), "ASan keeps short runs" (`asan` row, `MUHTARI_SHORT_RUNS`), the maintaining link on the roll-up (kept on the `changes` row, line 220), "No image bytes are tracked" (the repository rules), and "label `library` below". The `CI required` perf-skip rule is still stated in the roll-up paragraph. |

## Other checks

- `ctest --test-dir build/ci -R '^(docs\.|policy\.claims_wording)'` ran 6 tests (`docs.budgets`, `docs.budgets.controls`, `docs.api_names` and its self test, `policy.claims_wording` and its self test): 100% passed.
- The diff against `c596360` touches `docs/testing.md` and planning files only (plus the unrelated unstaged `.planning/config.json`).
- No debt markers in the changed lines.

## Not run

- The full `cmake --workflow --preset ci`; the named docs and policy tests were run alone through ctest against the existing `build/ci` tree.

## Gaps

None.
