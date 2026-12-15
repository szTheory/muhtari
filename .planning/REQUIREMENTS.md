# Requirements: muhtari v17.0 Digest minutes and testing-doc budget

**Defined:** 2026-12-15
**Core Value:** 7800 games behave as on the console, identically across platforms, from a small MIT-licensed C library hosts can embed.

## v1 Requirements

### Digest

- [x] **DIGEST-01**: A maintainer reading the monthly digest sees runner minutes and minutes per merged PR whenever any job in the window has timestamps; a cancelled or timestamp-less job no longer turns the month into "unavailable".
- [x] **DIGEST-02**: The digest states how many jobs it left out of the minutes total for lacking timestamps, and still says "unavailable" when no job has any.
- [x] **DIGEST-03**: A digest test fails if one timestamp-less job again blanks the minutes line, and still passes the all-timestamps and no-timestamps cases.

### Testing docs

- [x] **DOCS-01**: `docs/testing.md` says accurately what a pull request does with the nightly workflow (it runs the workflow, writes no issue, only when a trigger-listed file changes).
- [x] **DOCS-02**: `docs/testing.md` stays within its document budget with at least 200 bytes of headroom, and the budget check still passes.

## Future Requirements

- Finite gameplay replay fixture, once permission covers the exact ROM.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Changing the 38-minute nightly cap | Waits for the first scheduled Nightlies; reopen only on a complete run past half a bound |
| New digest metrics or reports | This milestone fixes one blank line, not the report's scope |
| Counting cancelled-job time as estimated minutes | Invented numbers; the digest reports only measured time |
| Rewriting other docs for size | Targeted to the one file at its limit |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| DIGEST-01 | Phase 40 | Complete |
| DIGEST-02 | Phase 40 | Complete |
| DIGEST-03 | Phase 40 | Complete |
| DOCS-01 | Phase 41 | Complete |
| DOCS-02 | Phase 41 | Complete |

**Coverage:**
- v1 requirements: 5 total
- Mapped to phases: 5
- Unmapped: 0 ✓

---
*Requirements defined: 2026-12-15*
