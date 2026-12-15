# Phase 41: Testing doc budget - Context

**Gathered:** 2026-12-15 (autonomous; wording only)

<domain>
## Phase Boundary
DOCS-01, DOCS-02. `docs/testing.md` only (40,951 of 40,960 bytes now).
</domain>

<decisions>
## Implementation Decisions
- D-01: Nightly paragraph (~line 316) says: a pull request runs the whole workflow, writes no issue, and only when it changes a file in the trigger's `paths`. Verify against `.github/workflows/nightly.yml` before writing.
- D-02: Reach at most 40,760 bytes by shortening wording elsewhere in the file; remove no described behavior. Prefer redundant phrasing near the nightly/prop text and other long paragraphs.
- D-03: Evidence: `cmake -DROOT=. -P tests/cmake/budgets.cmake` exit 0 and `wc -c docs/testing.md`.
</decisions>

<code_context>
Budget is 40,960 bytes per `docs/*.md` in `tests/cmake/budgets.cmake`; the budget is not changed.
</code_context>

<specifics>
None.
</specifics>

<deferred>
None.
</deferred>
