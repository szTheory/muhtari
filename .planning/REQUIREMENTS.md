# Requirements: v19.0 SuperGame gameplay qualification

**Defined:** 2026-12-15

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v19.0 Requirements

### Milestone tune-up

- [x] **TUNE-18**: Review source-specific delivery receipts and the next
  scheduled Nightly property result when available. Identify the quality
  issue that most affects this scope and record a narrow maintenance
  decision with evidence. Preserve current coverage and bounds unless
  comparable completed measurements justify changing them. A pending
  schedule does not block gameplay qualification.

### SuperGame gameplay

- [x] **SGPLAY-01**: Verify the selected SuperGame+RAM A78 and payload
  identities, the NTSC SuperGame+RAM profile, and fixture terms covering the
  intended local and CI use. Record any missing evidence.
- [x] **SGPLAY-02**: Compare one bounded player action and its input-omission
  control against a released independent reference on the same fixture.
  Record the reproducible observation and a go decision, or record the
  reason qualification stopped and what would reopen it.
- [x] **SGPLAY-03**: After a go, add the paired replay through the existing
  runner movie path to native CI and the Wasm test inventory. Verify that
  omitted input produces the expected control and fails the positive check.
- [ ] **SGPLAY-04**: After a go, document the exact observed outcome and
  verify delivery through required main CI and Release evaluation. Claims
  are limited to the exact sample, profile and action. If qualification
  stops, keep SGPLAY-03 and SGPLAY-04 pending and record the disposition.

## Future requirements

- Qualify other gameplay only with an appropriate fixture and an independent
  outcome. The rolling product roadmap carries the evidence and triggers for
  input responsiveness, host cheat interoperability, and reliability work.

## Out of scope

| Work | Boundary |
| --- | --- |
| Other cartridge and gameplay claims | One action and one exact SuperGame+RAM fixture are selected. |
| ROM redistribution and public captures | Keep the generated ROM and captures in disposable output. |
| Core behavior, API, ABI, state, or package changes | Reuse the current movie format and interfaces. |
| Live host or device runs, outreach, and sibling integration | Existing authorization and qualification boundaries apply. |
| Cheat support and latency tuning | Future candidate scopes belong in the rolling roadmap. |

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-18 | Phase 44 | Verified |
| SGPLAY-01 | Phase 44 | Verified |
| SGPLAY-02 | Phase 44 | Verified, GO for the approved SuperGame Motion fixture |
| SGPLAY-03 | Phase 45 | Verified locally |
| SGPLAY-04 | Phase 45 | Pending |
