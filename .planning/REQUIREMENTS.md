# Requirements: muhtari

**Defined:** 2026-12-15
**Core value:** Atari 7800 games behave as on the console, identically across
platforms, from a small MIT-licensed C library hosts can embed.

## v18.0 Requirements

### Milestone tune-up

- [x] **TUNE-17**: Record source-specific CI and Release receipts, the weakest relevant quality dimension, and any narrow evidence-supported maintenance adjustment. Review scheduled Nightly results as they arrive and preserve required coverage and existing bounds unless comparable measurements support a scoped change.

### Gameplay replay

- [x] **GAME-01**: Identify the exact generated 7800basic `smasteroids` fixture, its build pins, and evidence covering its intended use in the runner regression. Record any unresolved provenance or fixture-use gap.
- [x] **GAME-02**: Record a bounded movie for one player action, a discriminating expected result from an independent reference, and an input-omission control. Issue a go only when the exact fixture and independent outcome both qualify. A no-go records the missing evidence and the condition for reopening the decision.
- [ ] **GAME-03**: After a go, use the existing runner movie path and pinned sample build to reproduce the observable gameplay result in `cmake --workflow --preset ci`. Verify that omission of the relevant input yields the expected control result and cannot satisfy the positive assertion.
- [ ] **GAME-04**: Document the exact claim, fixture and limitations in the compatibility evidence and verify delivery through the required main CI and Release evaluation. A no-go leaves this requirement and GAME-03 pending.

## Future requirements

- Extend gameplay evidence to another cartridge profile when a fixture and an independent outcome qualify.
- Reconsider the v14.0 BOMB MAN 7800 replay when permission covers the exact fixture and use.

## Out of scope

| Work | Boundary |
| --- | --- |
| Broad compatibility claims | The evidence covers one action and one exact fixture. |
| ROM redistribution or public gameplay media | The built sample remains in build output. Any new publication route requires appropriate evidence and authority. |
| Core behavior, public API, ABI, state, or package changes | Reuse the existing interfaces and movie format. |
| Live host or device tests, outreach, and sibling integration | Existing authorization boundaries apply. |

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-17 | Phase 42 | Verified |
| GAME-01 | Phase 42 | Verified |
| GAME-02 | Phase 42 | Verified |
| GAME-03 | Phase 43 | Pending qualification |
| GAME-04 | Phase 43 | Pending qualification |

Each requirement maps to one phase.
