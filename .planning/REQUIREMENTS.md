# Requirements: v23.0 Windows ARM64 CI cost attribution

**Defined:** 2026-12-16

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v23.0 Requirements

### Milestone tune-up

- [x] **TUNE-22**: A maintainer can identify the current CI and Release
  critical paths, runner wait, cancellations and calibrated Nightly status
  from their respective receipts. Record a focused maintenance disposition
  and the cheapest applicable preflight.

### Independent-base cost

- [x] **CICOST-01**: A maintainer can attribute one recurring part of the
  Windows ARM64 independent-base comparison to a named command or test
  group using at least two completed comparable samples. Keep candidate
  and serial base measurements separate. Record the first missing
  measurement if the existing receipts cannot support attribution.
- [x] **CICOST-02**: A maintainer can reproduce the decision to retain the
  check or adopt one narrow improvement. An improvement must show repeated
  comparable gains and preserve source identity, both inventories, artifact
  checks and representative fault rejection.
- [ ] **CICOST-03**: The delivered decision links the evidence and its
  limits. Verify required main CI and Release evaluation for the delivery.

## Future requirements

- Qualify one named frontend's practice-reset route when the integrator can
  supply a use case and exact address-route evidence.

## Out of scope

Emulator behavior, public interfaces, packages, host integration and live
testing are outside this maintenance scope. Workflow topology, caches,
deadlines, job membership and resource changes need comparable evidence and
a concrete equivalence case. Existing remote and host stops still apply.

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-22 | Phase 52 | Complete |
| CICOST-01 | Phase 52 | Complete |
| CICOST-02 | Phase 53 | Complete |
| CICOST-03 | Phase 53 | Pending main delivery |
