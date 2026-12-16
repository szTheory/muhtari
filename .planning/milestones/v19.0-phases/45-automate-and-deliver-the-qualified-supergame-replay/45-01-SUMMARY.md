---
phase: 45-automate-and-deliver-the-qualified-supergame-replay
plan: "01"
status: complete
requirements-completed:
  - SGPLAY-03
  - SGPLAY-04
coverage:
  - id: motion-replay
    description: Native and WASI runner movies exercise the qualified move and omission.
    requirement: SGPLAY-03
    verification:
      kind: e2e
      ref: runner.supergame_motion_replay
      status: passed
    human_judgment: false
  - id: motion-delivery
    description: The exact merged tree passed main CI and Release evaluation.
    requirement: SGPLAY-04
    verification:
      kind: integration
      ref: 45-DELIVERY.md
      status: passed
    human_judgment: false
---

The pinned build toolchain assembles the first-party scene and checks the
complete A78 digest. The existing runner plays both movies and checks
before, held and released frames. The generated compatibility page
documents the exact case. Local checks and [hosted delivery](45-DELIVERY.md) passed.
