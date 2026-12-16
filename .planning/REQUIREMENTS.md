# Requirements: v20.0 Input-response baseline

**Defined:** 2026-12-15

**Core value:** Atari 7800 games behave as they do on the console, identically
across platforms, from a small MIT-licensed C library hosts can embed.

## v20.0 Requirements

### Milestone tune-up

- [x] **TUNE-19**: Review exact-source delivery, CI timing and the most relevant
  quality risk. Record the narrow maintenance decision and its evidence.
  Review the calibrated scheduled Nightly when a result exists. Preserve
  required coverage and bounds unless comparable completed runs justify a change.

### Input-response baseline

- [x] **INPUTLAT-01**: With an owned NTSC diagnostic and a known input
  submission point, identify the emulated frame and tick of the first guest
  read that observes the input. Record fixture identity, boot path, frame and
  tick origin, and how the read is identified.
- [x] **INPUTLAT-02**: For the qualified NTSC SuperGame Motion replay, identify
  the first output frame that shows the selected movement. Use the known
  visual effect and keep input submission and output frame numbering explicit.
- [x] **INPUTLAT-03**: Repeat both measurements with identical results and
  compare their portable observations in native and Wasm. Neutral input
  must omit the selected effect. A delayed input must shift its observation
  as predicted so the check can detect a frame-numbering error.
- [ ] **INPUTLAT-04**: Document how to reproduce and interpret these two
  measurements. Attribute observations to the measured boundary and record
  whether evidence justifies a separately scoped timing investigation. Keep
  the independently qualified movement outcome distinct from Muhtari's new
  timing observations. Verify delivery on green main CI and Release evaluation.

## Future requirements

- Investigate a reproducible avoidable core delay when an independent
  reference supports the discrepancy. Qualify a host-managed RAM cheat when
  a concrete practice use and host mapping route are identified.

## Out of scope

Core timing or public interface changes, run-ahead, live host/device testing,
host scheduling and presentation, controller-to-display claims, and broader
game or hardware compatibility claims require separate evidence and scope.

## Traceability

| Requirement | Phase | Status |
| --- | --- | --- |
| TUNE-19 | Phase 46 | Complete |
| INPUTLAT-01 | Phase 46 | Complete |
| INPUTLAT-02 | Phase 46 | Complete |
| INPUTLAT-03 | Phase 47 | Complete |
| INPUTLAT-04 | Phase 47 | Awaiting main delivery |
