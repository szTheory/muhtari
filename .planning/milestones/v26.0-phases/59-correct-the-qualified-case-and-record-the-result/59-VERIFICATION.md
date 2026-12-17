---
phase: 59-correct-the-qualified-case-and-record-the-result
verified: 2026-12-17T03:50:41Z
status: passed
score: 3/3 applicable must-haves verified
covered_files:
  - ".planning/phases/59-correct-the-qualified-case-and-record-the-result/59-01-PLAN.md"
  - ".planning/phases/59-correct-the-qualified-case-and-record-the-result/59-01-SUMMARY.md"
  - "docs/compatibility.md"
  - "docs/title-comparison.md"
  - "tools/compat_doc.cmake"
covered_digest: "v4:sha256:cde2459598a849676618f6727bb7fae66e4c94e4ebad2a3f894137d522dd05e1"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 59: Correct the qualified case and record the result - Verification Report

**Phase Goal:** A player gets a tested correction for the selected case, or an accurate account of what was verified and what evidence is still missing.
**Status:** passed
**Re-verification:** Initial verification, refreshed after `8aff087b` added the comparison-method limits. That hunk was checked, and the doc tests and hygiene check were rerun; the earlier warning about missing limits is closed. Refreshed again after `f02092db` added the Activision-board limit on `milestone/v26.0-archive`, with the same two checks rerun.

## Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | Selected case gets a sourced correction and regression | Not applicable | 58-COMPARISON.md records `Selected case: none`. |
| 2 | No case: core unchanged, missing evidence recorded | VERIFIED | `git diff --quiet origin/main -- src include runner libretro tests/compat/ledger.csv` exit 0. The guide groups all differences without an independent source (1-5, 8-13) under what would decide them; 6 and 7 are explained by the Software Guide. |
| 3 | A player can find what was verified, with inputs and limits; pinned rows stay not evaluated | VERIFIED | Subsection under Claims links `title-comparison.md`. The five titles' NTSC rows still read `not evaluated`; no table row changed. Regenerating the page into a scratch file matches the committed one (`cmp` exit 0). |
| 4 | Required main CI and Release pass at delivery; commercial bytes stay local | Ship-time check | Pending by design (CLAUDE.md rule 6). The branch adds only text files; `scripts/hygiene.sh --tree` exit 0. |

**Score:** 3/3 counts truths 2, 3 and the plan's pinned-row truth (shown within row 3). Truth 4's delivery half is not counted.

## Claims against the source record

| Claim in the docs | Result |
| --- | --- |
| Five schedules | Table rows identical to 58-COMPARISON.md (`diff` exit 0). |
| SHA-1, ZIP and dylib SHA-256 | All present in the source record; title hashes match the ledger. |
| Runner source link to tree `0ca8fba6` | Commit is an ancestor of `origin/main`. No difference in core, runner, libretro or build files from the tested commit `8d2250d6`. |
| 13 differences, order and call numbers | Consistent with the ranking and per-title results. |
| F-18 crosshair and moving objects omitted by the reference | Supported by 58-VERIFICATION.md Observations. |
| DMA off, background colour, matches runner | Supported by the source record and the Phase 58 trace. |
| Console evidence | Worded "on record"; does not say none exists. |
| Limits: colours not compared, 223 rows against 242, constant startup offset that did not fit Commando | Matches the Reference and Commando sections of 58-COMPARISON.md (added in `8aff087b`). |
| Activision board not covered | Supported: the guide now uses the source's "matching a pinned row" qualification. |
| No pass, compatibility or console claim | Stated in the guide; the compatibility subsection claims none. |

No overclaim found. `docs/title-comparison.md` carries no planning IDs, phase numbers, `.planning` links or personal paths.

## Artifacts and links

| Item | Status |
| --- | --- |
| `docs/title-comparison.md` (164 lines, 6898 bytes) | VERIFIED |
| `tools/compat_doc.cmake` to `docs/compatibility.md` | WIRED |
| `docs/compatibility.md` to `title-comparison.md` | WIRED |

## Checks run

| Command | Result |
| --- | --- |
| `ctest --test-dir build/ci -R 'compat_doc\|budgets'` | 4 of 4 passed |
| `sh scripts/hygiene.sh --tree` | exit 0 |

The full `ci` workflow was not rerun; the executor's successful run is taken as reported by the orchestrator.

## Requirements Coverage

| Requirement | Status | Evidence |
| --- | --- | --- |
| TITLE-04 | SATISFIED | Truth 2 |
| TITLE-05 | Documentation satisfied; delivery pending | Truths 3 and 4. The checkbox is correctly still unchecked. |

## Observations (not blocking)

| Item | Severity | Detail |
| --- | --- | --- |
| Branch carries non-phase settings | Info | The diff against `origin/main` also changes `AGENTS.md` and `.planning/config.json` (runtime switch). They will ship in the same pull request. |
| ROADMAP progress row | Info | Phase 59 still shows `0/TBD, In Progress`. |

## Ship-time check

After merge, confirm that the required main CI run and the Release evaluation on the merged commit succeed, then mark TITLE-05 complete.

State at 2026-12-17T03:50:41Z:

| Item | State |
| --- | --- |
| PR 120 | Merged as `fe7c9473` |
| Release run 49970255829 on `fe7c9473` | success |
| Main CI run 49970255499 on `fe7c9473` | in progress |

TITLE-05 stays pending until the main CI run succeeds. The Activision line and its wording fix are not part of PR 120.

## Human Verification Required

None.

---

_Verifier: Claude (gsd-verifier)_
