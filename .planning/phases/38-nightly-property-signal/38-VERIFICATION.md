---
phase: 38-nightly-property-signal
verified: 2026-12-15T00:00:00Z
status: passed
score: 3/3 must-haves verified
behavior_unverified: 0
---

# Phase 38: Nightly property signal Verification Report

**Goal:** A maintainer can trust the Nightly property result again.
**Re-verification:** No.

| # | Criterion | Status | Evidence (command, exit) |
|---|-----------|--------|--------------------------|
| 1 (NIGHT-01) | One hosted run, eight properties, 10,000 cases | VERIFIED | `gh run view 49471579094` (exit 0): run, `prop` job, "Every test ran" and `report` all `success`. Head SHA 410e9d7a is an ancestor of HEAD (`git merge-base --is-ancestor`, exit 0). `git diff --quiet origin/main -- tests/prop tests/prop.h` exit 0: cases, properties and fixtures unchanged. 38-HOSTED-RUN.md lists the URL, seed and eight times. |
| 2 (NIGHT-02) | Scale and cap are 2x the slowest time, run ID beside each | VERIFIED | Recomputed: scale = ceil(2 x 942.44 / 39) = 49. Job wall 05:30:50Z to 05:49:43Z = 1133 s, so cap = ceil(2 x 1133 / 60) = 38. `nightly.yml` has `MUHTARI_TIMEOUT_SCALE=49` and `timeout-minutes: 38`, each with run 49471579094 and "provisional". `cmake -DDIR=.github/workflows -P tests/cmake/timeouts.cmake` exit 0 (31 timeouts annotated). |
| 3 (NIGHT-03) | Failed or cancelled `prop` shows in the report and issue, and is not a required check | VERIFIED, with a stated limit | `report` has `needs: [..., prop]` and `if: always()`, and the issue logic requires every result to be `success`. `cmake -DROOT=$PWD -P tests/policy/nightly.cmake` exit 0 (it includes rejecting controls). `prop` is absent from `ci.yml` (grep exit 1). `.github/rulesets/main.json` requires only `CI required`, and no script or ruleset names `prop`. The 38-02 stub-gh simulation covers the failure and cancelled cases. |

**Limit on NIGHT-03.** No real failing hosted night was observed. Producing one would mean breaking main or the property tests. Only the policy controls and the stub-gh simulation back this claim. The `report` job's behaviour on a real failure is inferred from its code.

**Other notes.** Both bounds stay provisional because this is a single run, as recorded. The `report` job ended at 06:03Z only because it waited on the be-equality job, which is not a gap. `tests/inventory/ci.txt` and `wasm32.txt` differ from origin/main, as expected for the new policy test. Anti-pattern scan of `nightly.yml`: no TBD, FIXME or XXX.

## Gaps

None.
