---
phase: 38-nightly-property-signal
verified: 2026-12-15T00:00:00Z
status: passed
score: 3/3 must-haves verified
covered_files:
  - ".github/workflows/nightly.yml"
  - ".planning/phases/38-nightly-property-signal/38-01-PLAN.md"
  - ".planning/phases/38-nightly-property-signal/38-01-SUMMARY.md"
  - ".planning/phases/38-nightly-property-signal/38-02-PLAN.md"
  - ".planning/phases/38-nightly-property-signal/38-02-SUMMARY.md"
  - ".planning/phases/38-nightly-property-signal/38-HOSTED-RUN.md"
  - ".planning/seeds/SEED-010-nightly-prop-calibration.md"
  - "docs/emulation-tests.md"
  - "docs/hardware/bus.md"
  - "docs/testing.md"
  - "tests/policy/nightly.cmake"
covered_digest: "v4:sha256:cd2ab454662e8aba4899cb2a5c6fadacd36cfce104522044e315037d6ab38eee"
behavior_unverified: 0
---

# Phase 38: Nightly property signal Verification Report

**Phase Goal:** A maintainer can trust the Nightly property result again.
**Re-verification:** Yes. The earlier pass predates review fix e7bca05 (policy scoped to the report job) and the docs/testing.md rewording in 71c6192. A second pass follows 1f666a9, which changed `tests/policy/nightly.cmake` so the tolerated-failure control inserts `continue-on-error: true` into the `prop` job by regex instead of hard-coding the 38-minute cap. In a temp copy a `prop` job with `continue-on-error: true` is rejected (policy exits non-zero with the tolerate-failure message) and a cap of 40 is not rejected (exit 0). The in-repo policy exits 0. Criteria 1-4 evidence was rerun: scale 49, cap 38, `needs` includes `prop`, `prop` absent from `ci.yml`, `tests/prop` unchanged against origin/main.

| # | Criterion | Status | Evidence (command, exit) |
|---|-----------|--------|--------------------------|
| 1 (NIGHT-01) | One hosted run, eight properties, 10,000 cases | VERIFIED | 38-HOSTED-RUN.md records run 49471579094, seed, eight times, `prop_conclusion: success`. Head 410e9d7a is an ancestor of HEAD (`git merge-base --is-ancestor`, exit 0). `git diff --quiet origin/main -- tests/prop tests/prop.h` exit 0. `nightly.yml` sets `MUHTARI_PROP_CASES: 10000`. |
| 2 (NIGHT-02) | Scale and cap are 2x slowest, run ID beside each | VERIFIED | Run numbers match the workflow: scale = ceil(2 x 942.44 / 39) = 49 and `MUHTARI_TIMEOUT_SCALE=49`; cap = ceil(2 x 1133 / 60) = 38 and `timeout-minutes: 38`; each carries run 49471579094 and "provisional". `cmake -DDIR=$PWD/.github/workflows -P tests/cmake/timeouts.cmake` exit 0 (31 timeouts). |
| 3 (NIGHT-03) | Failed or cancelled `prop` shows in report and issue, not a required check | VERIFIED, with a stated limit | `report` has `needs: [..., prop]`, `if: always() && github.event_name != 'pull_request'`; the issue logic requires every need to be `success`. `cmake -DROOT=$PWD -P tests/policy/nightly.cmake` exit 0, now reading `needs` from the report block only (WR-01 fixed per 38-REVIEW.md Disposition). `prop` is absent from `ci.yml` and `.github/rulesets/main.json`. |

**Limit on NIGHT-03.** No real failing hosted night was observed. Only the policy controls and the stub-gh simulation back this; real-failure behaviour is inferred from code.

**Other checks.** `cmake -DROOT=$PWD -P tests/cmake/budgets.cmake` exit 0 (26 files within budget). docs/testing.md now says a property failure fails the nightly and opens the issue, with no merge waiting on it, which agrees with the workflow. 38-REVIEW.md: WR-02 left unchanged (pre-existing inexact sentence), IN-01 and IN-02 accepted; none blocks a criterion. Both bounds stay provisional on a single run. No TBD, FIXME or XXX in `nightly.yml`.

## Gaps

None.
