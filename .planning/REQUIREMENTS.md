# Requirements: muhtari v16.0 Nightly signal and first-use checks

**Defined:** 2026-12-15
**Core Value:** 7800 games behave as on the console, identically across platforms, from a small MIT-licensed C library hosts can embed.

## v1 Requirements

### Nightly signal

- [x] **NIGHT-01**: A maintainer gets one complete hosted result for all eight properties at 10,000 cases each, with cases, properties and fixtures unchanged.
- [x] **NIGHT-02**: The property job's cap and per-test scale are set from complete hosted evidence, at twice the slowest measured time, with the run ID beside each.
- [x] **NIGHT-03**: A failed or cancelled property job shows in the Nightly report and its rolling issue, without becoming a required merge check.

### First use

- [x] **CHECK-01**: The release check fails when the `.info` file in the native libretro ZIP differs from the generated file.
- [x] **CHECK-02**: A consumer test fails when the libretro core stops logging its Atari 2600 refusal.
- [x] **DOCS-01**: A C host developer can fetch the example source at the tag matching the downloaded package by following the quickstart.

## Future Requirements

- Explain why the monthly digest reports runner minutes as unavailable.
- Finite gameplay replay fixture, once permission covers the exact ROM.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Fewer property cases or new properties | No complete cohort exists to justify it (SEED-010) |
| Splitting the property job | Would change the inventory check for no proven gain |
| Making `prop` a required check | A nightly result must not block merges |
| On-screen message for the 2600 refusal | New behavior; only the existing log is being checked |
| Emulation, API, ABI or state changes | No named defect |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| NIGHT-01 | Phase 38 | Complete |
| NIGHT-02 | Phase 38 | Complete |
| NIGHT-03 | Phase 38 | Complete |
| CHECK-01 | Phase 39 | Complete |
| CHECK-02 | Phase 39 | Complete |
| DOCS-01 | Phase 39 | Complete |

**Coverage:** 6 v1 requirements, 6 mapped, 0 unmapped.
