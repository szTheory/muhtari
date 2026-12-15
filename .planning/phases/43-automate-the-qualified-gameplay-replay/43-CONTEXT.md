# Phase 43: Automate the qualified gameplay replay - Context

**Gathered:** 2026-12-15
**Status:** Ready for planning

<domain>
## Phase Boundary

Automate the qualified 30-call projectile replay in the existing runner CI suite and document the result.
</domain>

<decisions>
## Implementation Decisions

### Decided autonomously

- Generate the version 1 movies in the CMake test, using the existing checked fixture and runner.
- Pin the observed positive and omission hashes at frame 27. Check the matching frames before input and after release.
- Register one portable case with both branches. Use the current profiles and inventories.
- Describe the exact evidence in the compatibility guide and preserve its existing ledger tiers.
</decisions>

<code_context>
## Existing Code Insights

- `tests/built/tests.cmake` provides the digest-checked `built_smasteroids` fixture.
- `tests/runner/tests.cmake` passes the target runner and emulator to portable CMake tests.
- CI checks native and Wasm inventories against their declared test membership.
</code_context>

<specifics>
## Specific Ideas

[Phase 42 qualification](../42-tune-up-and-gameplay-replay-qualification/42-QUALIFICATION.md) carries the independent outcome, exact inputs and expected runner frames.
</specifics>

<deferred>
## Deferred Ideas

Other gameplay actions, profiles and asset publication stay outside this phase.
</deferred>
