# Phase 39: First-use checks - Context

**Gathered:** 2026-12-15 (autonomous; all choices reversible)
**Research:** `.planning/research/v16.0/FIRST-USE.md` (reuse; do not re-research)

<domain>
## Phase Boundary
CHECK-01, CHECK-02, DOCS-01. No product behavior, API, ABI or package change.
</domain>

<decisions>
## Implementation Decisions
- D-01: Compare the ZIP's `.info` SHA-256 with the build's inside `tests/cmake/archive_contents.cmake`, with a new expect-fail self test and both inventory files updated.
- D-02: Assert the exact 2600 refusal log line in `tests/libretro/host.c` `card()`; no new test name. Prove fault detection once by mutating the adapter and restoring it.
- D-03: Quickstart reads `Version:` from the package's `muhtari.pc` and clones tag `v<version>`; POSIX and PowerShell forms; no version literal. Run the POSIX steps once against the latest release and record the exit status.
- D-04: `docs/testing.md` must stay within budget.
</decisions>
