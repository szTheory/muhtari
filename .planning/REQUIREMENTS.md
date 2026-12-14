# Requirements: muhtari

**Defined:** 2026-12-14
**Core Value:** Atari 7800 games behave as they do on the console, identically across platforms, from a small MIT-licensed C library that any host can embed.

## v14.0 Requirements

### Gameplay replay qualification

- [x] **REPLAY-01**: Record one exact Atari 7800 candidate fixture and its provenance. Identify the binary revision and digest where available, the intended use, and the evidence that establishes or leaves open permission for that use under the repository asset policy.
- [x] **REPLAY-02**: Specify a finite replay with one starting state, region, cartridge and controller profile, input sequence, frame limit and observable in-game outcome. Record any missing fact that prevents reproducing the scenario.
- [x] **REPLAY-03**: Establish the expected gameplay result from a reference independent of Muhtari and show how a changed or omitted input distinguishes success from boot, attract mode or passive progression. Record the gap if the reference or control cannot be established. Use Muhtari frame and audio hashes as repeatability evidence only.
- [ ] **REPLAY-04**: Deliver an auditable go/no-go record. A go requires both fixture permission for the intended use and independent, discriminating outcome evidence for the exact scenario. A no-go records the missing evidence and the condition for reconsidering the candidate. Verify the normal delivery checks on `main` at closeout.

## Future scope

- Implement and automate the qualified replay after a go and a subsequent scope decision.
- Profile the Windows ARM64 publisher fault harness by case group if CI turnaround is prioritized again.

## Out of Scope

| Work | Boundary |
|---|---|
| Replay feature or recurring CI acceptance test | This milestone delivers a readiness decision. Bounded qualification may use the existing runner and lawful references. |
| ROM inclusion or public gameplay capture | Qualification records rights for the intended use. Repository fixture admission and media publication require their own applicable evidence and authorization. |
| API, ABI, state-format or emulation changes | Use the existing runner movie format and a supported profile. |
| Host/device runs, external outreach and sibling work | Preserve existing host and remote stops. Any live/device or contact action requiring new authority is outside this scope. |
| New package version or CI optimization | Normal documentation delivery and its checks are in scope. |

## Traceability

| Requirement | Phase | Status |
|---|---|---|
| REPLAY-01 | Phase 35 | Verified |
| REPLAY-02 | Phase 35 | Verified |
| REPLAY-03 | Phase 35 | Verified |
| REPLAY-04 | Phase 35 | Local decision verified; main delivery pending |

**Coverage:** All four requirements map to Phase 35.

---
*Last updated: 2026-12-14 after roadmap creation*
