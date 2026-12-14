# Requirements: muhtari

**Defined:** 2026-12-10
**Core Value:** 7800 games behave as they do on the console, identically on every platform, from a small MIT-licensed C library that any host can embed.

## v13.0 Requirements

Requirements for the CI turnaround milestone. Each maps to a roadmap phase. The
milestone improves CI feedback time, starting with measured Windows ARM64
critical-path attribution, without weakening any required gate.

### Measurement

- [x] **CIM-01**: Capture source-bound timing for the Windows ARM64 current-build and independent-base jobs from real CI and Release runs — queue time, critical path, job and step durations, and any cancelled work — with run URLs and exact source identities.
- [x] **CIM-02**: Attribute the independent-base comparison to its slowest stages or cases and classify each as reducible work or fixed cost, with evidence rather than assumption.
- [x] **CIM-03**: Establish a comparable baseline and a success metric (for example critical-path minutes across several runs) before any workflow change.

### Optimization

- [x] **CIO-01**: Implement at least one safe, evidence-backed reduction to the measured critical path, or record a documented no-change disposition when no safe reduction is supported.
- [x] **CIO-02**: Verify any change with before/after measurements across comparable runs rather than a single sample.
- [x] **CIO-03**: Use compatible local `act` or local-runner preflight where it shortens feedback, keeping its evidence distinct from hosted platform, permission, OIDC, artifact and release evidence.

### Guardrails

- [x] **CIG-01**: Preserve current and independent-base test inventories, fault controls, source identity, release equality, attestation and latest-install checks.
- [x] **CIG-02**: Make no timeout, cache, topology, parallelism, resource or membership change without comparable completed measurements, and reduce no required coverage.

### Documentation and delivery

- [x] **CID-01**: Update `docs/maintaining.md` and any tuning record with the measured method, findings and disposition.
- [ ] **CID-02**: Finish with a green `main` and the normal release and publication checks at the milestone delivery point.

## Future Requirements

Deferred. Not part of the v13.0 roadmap.

- **MAINT-01**: Compare the extracted `.info` payload with generated metadata (v12.0 follow-up).
- **MAINT-02**: Assert the libretro Atari 2600-refusal log (v12.0 follow-up).
- **MAINT-03**: Add a direct source-at-release-tag step to the C quickstart (v12.0 follow-up).
- **REPLAY-01**: Qualify one lawful fixture and an independent in-game outcome for a finite gameplay replay — the preferred follow-up milestone, gated on rights and an oracle.
- **CRAFT-01**: Repository-wide code-craft kaizen with bounded, module-sized fixes — ongoing, not this milestone.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Reducing or dropping required CI coverage, fault controls, release equality, attestation or latest-install checks | The milestone shortens feedback time; it must not weaken what CI proves |
| Timeout, cache, topology, parallelism or membership changes without comparable completed measurements | One sample cannot justify a structural change (project rule and v12.0 lesson) |
| New accuracy, hardware, GameDrive/BupChip or replay implementation | Behind named player need and lawful independent evidence; replay is the next milestone |
| Browser/player-host or UI work | Owned by LibFuturo and Playstead, not Muhtari |
| Brand, visual showcase and companion website | Future direction; conditional on purpose, content rights and upkeep |
| Unbounded repository-wide style rewrite | Code craft is continuous, bounded kaizen, not a one-pass sweep |

## Traceability

Which phases cover which requirements. Updated during roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| CIM-01 | Phase 32 | Complete |
| CIM-02 | Phase 32 | Complete |
| CIM-03 | Phase 32 | Complete |
| CIO-01 | Phase 33 | Complete |
| CIO-02 | Phase 33 | Complete |
| CIO-03 | Phase 33 | Complete |
| CIG-01 | Phase 33 | Complete |
| CIG-02 | Phase 33 | Complete |
| CID-01 | Phase 34 | Complete |
| CID-02 | Phase 34 | Pending |

**Coverage:**
- v13.0 requirements: 10 total
- Mapped to phases: 10
- Unmapped: 0

---
*Requirements defined: 2026-12-10*
*Last updated: 2026-12-10 after v13.0 milestone start*
