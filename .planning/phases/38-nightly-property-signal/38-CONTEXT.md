# Phase 38: Nightly property signal - Context

**Gathered:** 2026-12-15 (autonomous; all choices reversible)
**Research:** `.planning/research/v16.0/NIGHTLY.md` (reuse; do not re-research)

<domain>
## Phase Boundary
Make the Nightly `prop` job complete and report its failures (NIGHT-01..03).
No change to cases, properties, fixtures or the required merge check.
</domain>

<decisions>
## Implementation Decisions
- D-01: Measuring bounds first: `timeout-minutes: 45`, `MUHTARI_TIMEOUT_SCALE=60`, comments marked `provisional`. Keep one job and `-j 4`.
- D-02: Push the branch and dispatch `gh workflow run nightly.yml --ref milestone/v16.0-nightly-signal` once. Owner authorized this run on 2026-12-15. A failed run is investigated before any second dispatch.
- D-03: Calibrate only from a complete result: scale = ceil(2 x slowest test seconds / 39), cap = ceil(2 x job wall minutes). Run ID beside each. One run is not a cohort, so keep `provisional`.
- D-04: After calibration add `prop` to `report.needs` and drop `continue-on-error`. `prop` stays out of `CI required`. This replaces the ten-successes rule; record it in SEED-010, the workflow comment and `docs/testing.md`.
- D-05: `docs/testing.md` is 48 bytes under its budget: edits there must not grow it.
- D-06: The timeout checks pinned in `tests/cmake/timeouts.cmake` and `tests/policy/nightly.cmake` must still pass unchanged.
</decisions>

<deferred>
## Deferred Ideas
Matrix split, fewer cases, digest runner-minutes gap.
</deferred>
