---
phase: "51"
plan: "01"
requirements-completed:
  - RESET-02
  - RESET-03
  - RESET-04
coverage:
  - id: reset-and-omission
    description: One guarded write moves the square and omission leaves it in place.
    requirement: RESET-02
    verification:
      kind: integration
      ref: libretro.host.practice_reset
      status: passed
    human_judgment: false
  - id: undo-and-state
    description: Undo and both state loads restore the expected picture and byte.
    requirement: RESET-03
    verification:
      kind: integration
      ref: libretro.host.practice_reset
      status: passed
    human_judgment: false
  - id: reproduce-and-deliver
    description: The published recipe reproduces the scoped checks and the delivery has green main CI.
    requirement: RESET-04
    verification:
      kind: integration
      ref: 51-DELIVERY.md
      status: passed
    human_judgment: false
---

The native loaded-module test verifies the practice reset, wrong-image
refusal, undo and both save/load directions. The focused controls and full
local suite passed, including package checks. PR CI, Nightly and Release
rehearsal passed. Main CI, Wasm and Release evaluation passed on the reviewed
merge tree. [Local evidence](51-LOCAL.md) · [Delivery](51-DELIVERY.md)
