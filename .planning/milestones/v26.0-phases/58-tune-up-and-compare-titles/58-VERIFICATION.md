---
phase: 58-tune-up-and-compare-titles
verified: 2026-12-17T02:40:03Z
status: passed
score: 4/4 must-haves verified
covered_files:
  - ".planning/PRODUCT-ROADMAP.md"
  - ".planning/phases/58-tune-up-and-compare-titles/58-01-PLAN.md"
  - ".planning/phases/58-tune-up-and-compare-titles/58-01-SUMMARY.md"
  - ".planning/phases/58-tune-up-and-compare-titles/58-COMPARISON.md"
covered_digest: "v4:sha256:8db5feba364965c0b243bc0e864ada4de4a8b4878bca3e4922c4cae867fdd1b6"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 58: Tune-up and compare titles Verification Report

**Phase Goal:** A developer can see how the chosen titles behave on the runner and the reference, and which one difference, if any, qualifies for correction.
**Status:** passed
**Re-verification:** No, initial verification

## Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | Maintenance decision traceable to CI, Release and Nightly receipts | VERIFIED | `gh run view` on runs 49948966883, 49923081856, 49948966863, 49717229759 (exit 0): conclusions, attempt 1, lanes, job durations and Windows ARM64 step times (17m49s, 28m13s) match the record. All seven Windows ARM64 history figures match. 68-minute job limit confirmed in `ci.yml`. |
| 2 | Five titles with pinned hashes, boards, fixed schedules and the Activision gap | VERIFIED | Hashes and boards match `tests/compat/ledger.csv`; the schedule tables match the schedule files used; gap recorded. |
| 3 | Each run reproducible in fresh processes, differences located by call | VERIFIED | In a copy of the work directory, all five titles were rerun on both engines (all commands exit 0). Repeat pairs are identical and identical to the original captures. `compare.py` reproduced offsets -2, -10, -1, 0, 0 and first differing calls 7, 11, 263, 420, 301. |
| 4 | Differences ranked, ending in one selected case or none with the reason | VERIFIED | One `Selected case: none.` line; every row has impact, source and qualification. See the judgement below. |

**Score:** 4/4 truths verified (0 present, behavior-unverified)

## Spot-checks of the differences

| Claim | Check | Result |
| --- | --- | --- |
| Ms. Pac-Man starts 13 calls later on the runner | Viewed runner 75 / reference 73 and later pairs | Confirmed. Runner is still drawing dots while the reference shows `READY!`. Scores 540 and 240 at the end. |
| Commando dashed line on the reference only | Viewed runner 905 / reference 895 | Confirmed. Yellow dashes overlap the menu text on the reference; the runner text is clean. |
| F-18 reference drops the runway | Viewed calls 1250 to 1425 | Confirmed, returns by 1425. |
| Impossible Mission black room load | Viewed runner 310 / reference 309 | Confirmed; final pictures match. |
| `CTRL = $60` on F-18 call 301 and Impossible Mission call 308 | `muhtari-run --trace ... --trace-range 0x3C:0x3C` (exit 0) | Both write 96 to `$3C`. MARIA notes section 3 says DMA off shows `BACKGRND`. |

## Does "Selected case: none" follow?

Yes. A case qualifies only with a source independent of both emulators showing the runner is wrong. The only two rows with such a source support the runner. No other row has an expected value on record, so promoting any of them would rest on reference agreement, which the rule forbids.

No under-ranking changes the selection. Alien Brigade's 4-versus-5-call fade also delays play by 13 calls and moves later positions, yet is classed cosmetic while the Ms. Pac-Man delay is "changes the outcome". Its ammunition and lives match at the end, so the class is defensible, and it has no source either way.

## Requirements Coverage

| Requirement | Status | Evidence |
| --- | --- | --- |
| TUNE-25 | SATISFIED | Truth 1 |
| TITLE-01 | SATISFIED | Truth 2 |
| TITLE-02 | SATISFIED | Truth 3 |
| TITLE-03 | SATISFIED | Truth 4 |

No orphaned requirements. `sh scripts/hygiene.sh --tree` exits 0, the working tree was clean before this report, and no file outside `.planning/` belongs to the phase's own work.

## Observations (not blocking)

| Item | Severity | Detail |
| --- | --- | --- |
| "No console recording gives the expected call counts" | Warning | The record states no search for real-console footage. Read it as "none on record", not as "none exists". Phase 59 should word the missing evidence that way. |
| Ranks 2, 5 and 9 were not traced | Warning | The record itself says a traced display list and DMA budget checked against the Software Guide could decide them. That work is local and was not done. |
| Size of the Ms. Pac-Man gap | Info | Maze drawing takes about 21 calls on the runner against 8 on the reference. This is the strongest candidate for later attribution. |
| F-18 description is narrow | Info | Between about 1254 and 1425 the reference also omits the window crosshair and moving objects, not only the runway. Still cosmetic, with the runner drawing more. |
| Reproduction tooling is disposable | Info | `run.py`, `host.py` and `compare.py` live only in session scratch, as CONTEXT decided. Once it is cleared, a rerun means rewriting them from the record. The exact-call figures also need the `fine` captures regenerated; `compare.py` on the leftover directory prints `first_differing_call: null`. |
| ROADMAP progress table | Info | Still shows phase 58 as `0/TBD, In Progress`. |

## Human Verification Required

None.

---

_Verifier: Claude (gsd-verifier)_
