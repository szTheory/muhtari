# Phase 42: Tune-up and gameplay replay qualification - Context

**Gathered:** 2026-12-15
**Status:** Ready for planning

<domain>
## Phase Boundary

Qualify one finite player action on the existing generated smasteroids fixture and review the delivery baseline.
</domain>

<decisions>
## Implementation Decisions

### Decided autonomously
- [Fixture] Q: "Which sample route qualifies?" → Selected: "Reuse the pinned build under ASSET_POLICY.md section 3" — the existing fixture, source and artifact rules apply.
- [Action] Q: "Which player action is independently observable?" → Selected: "Hold P1 fire briefly and observe the projectile above the ship" — one button change isolates the event and a local experiment can falsify it.
- [Reference] Q: "How should the action be corroborated?" → Selected: "Released ProSystem core in a disposable offline frontend" — the phase 35 method gives fresh inputs and video without a host app.
- [Tune-up] Q: "When should CI change?" → Selected: "Only with measured evidence for a concrete narrow adjustment" — the prior timing work and current receipts define the comparison.
</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets

- `built.smasteroids` checks the exact output digest and provides `built_smasteroids`.
- The compatibility ledger identifies a linear NTSC profile. The runner accepts version 1 input movies.
- Phase 35 supplies the reference protocol and the distinction between an independent outcome and a runner hash.
</code_context>

<specifics>
## Specific Ideas

Use fresh runs and equal startup input. Compare the event and omission at the same call within each emulator.
</specifics>

<deferred>
## Deferred Ideas

Automated CI replay is Phase 43 and depends on the qualification decision.
</deferred>
