# Phase 40: Digest minutes - Context

**Gathered:** 2026-12-15 (autonomous; all choices reversible, no external consumer)
**Research:** none dispatched. Requirements fix the behavior; no angle could change scope.

<domain>
## Phase Boundary
DIGEST-01, DIGEST-02, DIGEST-03. Only the monthly-report jq in `scripts/digest.sh` and `tests/policy/digest.cmake`, plus the matching sentence in `docs/maintaining.md` if it describes the old rule. No workflow, permission or publisher change.
</domain>

<decisions>
## Implementation Decisions
- D-01: A job is timed when both `started_at` and `completed_at` exist. Minutes = sum over timed jobs only. A job that is untimed and not `skipped` is "left out"; skipped jobs add nothing and are not counted (current behavior).
- D-02: Always print `Jobs left out of the minutes total (no timestamps): N.` in the monthly block, including `0`, so the line is stable and greppable.
- D-03: Minutes and per-PR figures are `unavailable` only when no job is timed (or, for per-PR, no PR merged). Keep the existing parenthetical wording for the no-sample case.
- D-04: Test: add a `partial` case to the fake `gh` (attempt 1 job cancelled with null `started_at`/`completed_at`... a timestamp-less job in the window must still be selected, so give it `started_at` only and null `completed_at`), asserting minutes and per-PR print and the left-out count is 1; add a `none` case where every job lacks `completed_at`, asserting `unavailable`. Prove fault detection by running the new test against the old script once.
</decisions>

<code_context>
Old rule: `any($jobs[]; .seconds==null and .conclusion!="skipped")` blanks both lines (`scripts/digest.sh`, monthly jq). Existing `cancelled`/`control` cases keep timestamps and expect `Runner minutes: 2`; they must still pass.
</code_context>

<specifics>
Window selection keeps `.started_at >= $start`, so a timestamp-less job in the fixture needs `started_at` set and `completed_at` null.
</specifics>

<deferred>
None.
</deferred>
