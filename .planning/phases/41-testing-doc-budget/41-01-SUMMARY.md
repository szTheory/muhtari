---
phase: 41-testing-doc-budget
plan: 01
subsystem: docs
tags: [docs, testing, nightly, budget]
requires: []
provides:
  - accurate nightly pull-request statement in docs/testing.md
  - 247 bytes of budget headroom in docs/testing.md
affects:
  - docs/testing.md
key-files:
  modified:
    - docs/testing.md
decisions:
  - "State 'every job but prop and the report' instead of 'the whole workflow', because nightly.yml skips those two jobs on pull requests"
metrics:
  tasks: 2
  completed: 2026-12-15
status: complete
requirements-completed:
  - DOCS-01
  - DOCS-02
actuals:
  tokens: 4000
  tasks: 2
  commits: 2
plan_head_before: c1aabe1
plan_head_after: 21bd1af591bdb5508454a6b537b4836b1add36cf
coverage:
  - id: DOCS-01
    description: The nightly paragraph says a pull request runs the workflow only when a trigger path changes, lists those paths, names the skipped jobs and says no issue is written
    requirement: DOCS-01
    verification:
      kind: other
      ref: Task 2 automated verify block in 41-01-PLAN.md (token, fence, link, trigger-path and sentence checks)
      status: passed
    human_judgment: false
  - id: DOCS-02
    description: docs/testing.md is at least 200 bytes under the 40,960-byte docs budget with no described behavior removed
    requirement: DOCS-02
    verification:
      kind: integration
      ref: docs.budgets
      status: passed
    human_judgment: false
---

# Phase 41 Plan 01: Testing doc budget Summary

The nightly paragraph in `docs/testing.md` now states what a pull request does with the nightly workflow, and the page has 247 bytes of budget headroom.

## Byte counts

| Point | Bytes |
| ----- | ----- |
| Start of phase (c596360) | 40951 |
| After Task 1 (09f9549) | 40642 |
| After Task 2 (21bd1af) | 40713 |

Ceiling 40760; budget 40960; headroom 247.

## Commands and exit statuses

- Task 1 verify block (token, fence and link comparisons, eight phrase checks, size, budgets): exit 0.
- Task 2 verify block: exit 0. It ran, in order:
  - `cmake -DROOT=. -P tests/cmake/budgets.cmake`: exit 0 (26 files within budget).
  - `cmake -DROOT="$PWD" -P tests/cmake/claims_wording.cmake`: exit 0 (16 files).
  - `ctest --test-dir build/ci -R '^(docs\.budgets|docs\.budgets\.controls|policy\.claims_wording)$' --output-on-failure`: exit 0, 3 of 3 passed.
- The full `cmake --workflow --preset ci` was not rerun locally (one-file prose change); it runs in hosted CI at ship.

## nightly.yml fact check

Checked against `.github/workflows/nightly.yml` before writing the sentence. No difference from the plan's description.

- The `pull_request` trigger lists 13 `paths` entries: the workflow itself, `.github/workflows/be-equality.yml`, `CMakeLists.txt`, `CMakePresets.json`, `cmake/**`, `include/**`, `pins.txt`, `scripts/fetch-pin.sh`, `runner/**`, `src/**`, `libretro/**`, `tests/**`, `tools/**`.
- Exactly two jobs, `prop` and `report`, carry `github.event_name != 'pull_request'`. A pull request therefore runs `be-equality`, both bench jobs, `vectors-full` and `fuzz`.
- `issues: write` appears only in `report`, so a pull request writes no issue.

Wording note for DOCS-01: the requirement text says a pull request "runs the workflow". The doc now says it runs every job but `prop` and the report, which states the behavior more precisely. The old "runs the whole workflow" claim was false.

## Behavior preservation

Backticked tokens removed (only these two): `cmake --workflow --preset vectors-full` and `cmake --workflow --preset fuzz`. Both are covered by the lane table's "Each lane is one workflow preset: `cmake --workflow --preset <name>`" pattern, which the rewritten sentence also uses. Fenced-block lines and markdown link targets are unchanged (verified by comparison against c596360).

Task 1 clauses removed or shortened, each a repeat:

1. " (label `library` below)": the label table row names `library`.
2. " ASan keeps short runs.": the `asan` lane row says long runs drop from 600 to 60 frames.
3. " No image bytes are tracked.": the fixtures section lists every binary the repository may hold.
4. "; Linux also uses libFuzzer.": the `fuzz` lane row says libFuzzer runs on Linux with clang-21.
5. "does not count as the expected failure" shortened to "does not count": same meaning in context.
6. Second `maintaining.md#how-a-release-happens` link on the roll-up line: the `changes` row keeps the link.
7. "`CI required` accepts that skip only when the call passes `ref`": the roll-up paragraph states it.
8. "after the 2026-10-22 controls and nightly issue recovery" became "since 2026-10-22": the next sentence lists those arming requirements.
9. "Rerun the job from the run page" became "From the run page": same instruction.
10. "older than the presets need ... pinned CMake" became "too old for the presets ... pinned one": same meaning.

Task 2 also dropped "and opens the issue" from the property-failure sentence; the paragraph already says a failed night opens or comments on the issue.

## Deviations from Plan

None. Task 1 edits were applied with a scratch script (exact-string, unique-match asserted) instead of the Edit tool. The plan ledger file was not used; `commits:` was measured as `git rev-list --count c1aabe1..HEAD` = 2.

## Known Stubs

None.

## Self-Check: PASSED

- docs/testing.md exists, 40713 bytes.
- Commits 09f9549 and 21bd1af are on phase/41-testing-doc-budget.
