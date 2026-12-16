---
phase: 47-verify-and-deliver-the-input-response-baseline
plan: 01
requirements-completed:
  - INPUTLAT-03
coverage:
  - id: guest-read-controls
    description: Verify the input read against repeat, neutral and delayed movies
    requirement: INPUTLAT-03
    verification:
      kind: integration
      ref: runner.input_response
      status: passed
    human_judgment: false
  - id: visible-response-controls
    description: Verify the first moved output and persistence with the same controls
    requirement: INPUTLAT-03
    verification:
      kind: integration
      ref: runner.supergame_motion_replay
      status: passed
    human_judgment: false
---

Native and WASI agree at the two emulation boundaries. The verification
report records the measured shifts and failed controls. The compatibility
guide explains the inputs, output frames and limits. INPUTLAT-04 remains
open until the merge commit receives green main CI and Release evaluation.
