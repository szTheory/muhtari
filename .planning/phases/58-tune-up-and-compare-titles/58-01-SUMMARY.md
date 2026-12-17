---
phase: 58-tune-up-and-compare-titles
plan: "01"
subsystem: testing
tags:
  - compatibility
  - prosystem-reference
  - maria-timing
  - ci-receipts
requires:
  - phase: 54-tune-up-and-qualify-the-reference-rescue
    provides: "Reference pin, button mapping and maintenance baseline"
provides:
  - "Five-title comparison of muhtari-run and the released ProSystem reference"
  - "Ranked difference table with no selected case"
  - "Maintenance receipts with a no-change CI decision"
affects:
  - "phase 59"
actuals:
  tokens: 5200
  tasks: 3
  commits: 4
commits: 4
plan_head_before: 8d2250d601546b4df090ce021f898477e6fa421b
plan_head_after: 2460f44681350afc00f82a50dff90eb7efdc8672
key-files:
  created:
    - .planning/phases/58-tune-up-and-compare-titles/58-COMPARISON.md
  modified:
    - .planning/PRODUCT-ROADMAP.md
key-decisions:
  - "Selected case is none: no observed difference has an independent source showing the runner is wrong."
  - "No CI change: the longer main run is Windows ARM64 job time with no isolated removable cost."
requirements-completed:
  - TUNE-25
  - TITLE-01
  - TITLE-02
  - TITLE-03
coverage:
  - id: D1
    description: "Maintenance decision traceable to CI, Release and scheduled Nightly receipts"
    requirement: TUNE-25
    verification:
      - kind: other
        ref: "gh run view on runs 49948966883, 49923081856, 49948966863 and 49717229759 (exit 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Five pinned titles with hashes, boards, fixed schedules and the Activision gap"
    requirement: TITLE-01
    verification:
      - kind: other
        ref: "each ledger sha1_raw and the word Activision found in 58-COMPARISON.md; muhtari-run --probe (exit 0)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Repeatable runs on both engines with differences located by call"
    requirement: TITLE-02
    verification:
      - kind: e2e
        ref: "diff -r of runner-1 and runner-2, ref-1 and ref-2, then python3 -I compare.py for five titles (exit 0)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Ranked differences ending in no selected case"
    requirement: TITLE-03
    verification:
      - kind: other
        ref: "one Selected case line in 58-COMPARISON.md; sh scripts/hygiene.sh --tree (exit 0)"
        status: pass
    human_judgment: false
duration: 40min
completed: 2026-12-16
status: complete
---

# Phase 58 Plan 01: Tune-up and compare titles Summary

**Five titles across five board types ran on muhtari-run and the released ProSystem reference. None was blocked, no difference blocks play, and no case qualifies for a core correction.**

## Performance

- **Duration:** about 40 min
- **Started:** 2026-12-17T01:50:32Z
- **Completed:** 2026-12-17T02:30:00Z
- **Tasks:** 3
- **Files modified:** 2 (record and product roadmap)

## Accomplishments

- Ms. Pac-Man starts play 13 calls later on the runner than on the reference; this is the largest difference.
- Where a hardware document applies (black screen with MARIA DMA off), it supports the runner.
- CI stays unchanged. The 51-minute main run is Windows ARM64 job time, not run queue or a rerun.

## Task Commits

1. **Task 1: Ms. Pac-Man end to end** - `5fa4313a` (docs)
2. **Task 2: the other four titles** - `7ac124f7` (docs)
3. **Task 3: maintenance, ranking and roadmap** - `e16268c9` (docs), with a small tidy-up in `2460f446`

The tracer gate after Task 1 had an automated check only; it passed and the other titles followed.

## Files Created/Modified

- `.planning/phases/58-tune-up-and-compare-titles/58-COMPARISON.md` - reference pin, receipts, schedules, results, ranking, limits
- `.planning/PRODUCT-ROADMAP.md` - v26.0 outcome and one history row

## Decisions Made

See key-decisions. The Choplifter startup-timing question stays the strongest alternative on the roadmap.

## Deviations from Plan

**1. [Rule 3 - Blocking] F-18 Hornet was not in the configured ROM folder**
- **Found during:** Task 2
- **Fix:** Read a second local copy elsewhere under the Downloads folder, read-only, after its headerless SHA-1 matched the ledger. No path is recorded in the repository.

**2. [Rule 1 - Bug] The reference's difficulty switches default to A and do not latch**
- **Found during:** Task 1
- **Fix:** The host holds L and R on every call; a throwaway cart read `SWCHB` as `0x3F` on both engines.

**3. [Method] The reference captures every call, not every 5th**
- **Reason:** A call offset from -10 to 10 cannot be tested against 5-call samples.

**4. [Method] The constant offset comes from samples before the first input**
- **Reason:** Long static screens match at every offset, so a whole-run vote chose a meaningless value.

**Total deviations:** 4 (one input location, one reference setting, two method). No product file changed.

## Issues Encountered

- Commando has no constant offset in range: its text and title run at a different pace, so k = -10 is the range edge. The record says so.
- Per-difference calls marked "about" come from visible progression, not from the exact-call search, which covers each title's first difference.

## Known Stubs

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Phase 59 has no selected case: the core stays unchanged, and it should record the missing evidence and publish the bounded result in the compatibility docs. The temporary scripts and captures are in the session scratch directory and are not committed.

---
*Phase: 58-tune-up-and-compare-titles*
*Completed: 2026-12-16*

## Self-Check: PASSED
