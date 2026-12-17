# Phase 59: Correct the qualified case and record the result - Context

**Gathered:** 2026-12-16
**Status:** Ready for planning

<domain>
## Phase Boundary

Phase 58 selected no case. The core is unchanged. Publish what was verified,
with its inputs, limits and missing evidence, in the compatibility docs, and
deliver with green main CI and Release evaluation.

</domain>

<decisions>
## Implementation Decisions

### Decided autonomously
- [Core] Q: "Is any core change made?" → Selected: "None; TITLE-04's no-case branch applies" — fixed by the Phase 58 result and the requirement.
- [Docs] Q: "Where does the result go?" → Selected: "A short subsection under Claims in the generated compatibility page (edit the generator and regenerate), linking one short guide page in docs/ that carries the input schedules and limits" — follows the existing replay pages and can be moved later.
- [Docs] Q: "What is claimed?" → Selected: "Five titles, fast boot, NTSC, fixed schedules, one reference pin: no difference that blocks play was observed in them, differences remain unexplained where no independent source exists. No pass, compatibility or console claim; ledger rows unchanged" — matches the ledger rule.
- [Docs] Q: "How is missing console evidence worded?" → Selected: "No console recording is on record for these screens; do not say none exists" — no search was made.

### Claude's Discretion
Page name and wording, kept short and user-facing.

</decisions>

<code_context>
## Existing Code Insights

- `tools/compat_doc.cmake` generates `docs/compatibility.md`; a test fails when it is stale.
- `docs/choplifter-rescue.md` and `docs/bomb-man-replay.md` are the pattern.
- Source record: `.planning/phases/58-tune-up-and-compare-titles/58-COMPARISON.md` and `58-VERIFICATION.md`. User docs carry no planning IDs.

</code_context>

<specifics>
## Specific Ideas

The verifier noted that in the F-18 runway interval the reference also omits
the window crosshair and moving objects; say so if that difference is listed.

</specifics>

<deferred>
## Deferred Ideas

Attributing the Ms. Pac-Man maze-drawing time (about 21 calls against 8) and
tracing the display-list budget for the drawn differences; both wait for an
independent source.

</deferred>
