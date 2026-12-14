# Phase 35 — Qualify one finite gameplay replay

**Gathered:** 2026-12-14
**Status:** Ready for planning

<domain>
## Phase Boundary

Give a runner user or maintainer a go/no-go for one finite Atari 7800
gameplay replay. The phase delivers a qualification record under the existing
asset policy and uses the normal documentation delivery checks.
</domain>

<decisions>
## Implementation Decisions

### Decided autonomously
- [Candidate] Q: "Which released build should be qualified?" → Selected: "BOMB MAN 7800 v1.0 TIA on Atari 7800" — the creator identifies the A78 build and the earlier owner-approved milestone review names it as the lead.
- [Scenario] Q: "Which outcome can one changed input isolate?" → Selected: "P1 places a first bomb on a previously empty tile in Foundry" — this isolates one action and avoids depending on a complete bot match.
- [Evidence] Q: "What establishes readiness?" → Selected: "A source-bound fixture grant and an exact-profile independent positive and omission pair" — these are the two required gates and each can be recorded independently.
- [Delivery] Q: "Where should the result live?" → Selected: "One phase qualification record, archived with its evidence" — future replay work can link to the decision without adding a runner feature or a package.
</decisions>

<code_context>
## Existing Code Insights

- The runner has `--probe`, `--info` and frame-indexed movies. The [movie contract](../../../../docs/runner.md#movies) defines the boot and controller semantics.
- Fixture admission follows the [asset policy](../../../../ASSET_POLICY.md) and [conformance guidance](../../../preparation/CONFORMANCE.md#7-admission-rules-for-third-party-fixtures).
- The [successor review](../../../research/next-milestone/2026-12-14-v13.0-successor-review.md) sets the single-candidate scope.
</code_context>

<specifics>
## Specific Ideas

Use an explicit NTSC, dual-button ProLine profile, neutral second port and a
bounded input sequence with one changed frame. Require an independently
reproducible starting point before attributing any result to the test pulse.
</specifics>

<deferred>
## Deferred Ideas

Replay implementation, fixture admission, public captures and any new
owner-device or outreach activity remain outside this phase.
</deferred>
