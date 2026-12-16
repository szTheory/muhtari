---
phase: "44"
plan: "02"
requirements-completed:
  - SGPLAY-01
  - SGPLAY-02
coverage:
  - id: motion-fixture
    description: Built the owned scene and confirmed its exact NTSC SuperGame+RAM profile.
    requirement: SGPLAY-01
    verification:
      kind: integration
      ref: 44-MOTION-QUALIFICATION.md
      status: passed
    human_judgment: false
  - id: motion-input
    description: Repeated the Right and omission outcomes against released ProSystem.
    requirement: SGPLAY-02
    verification:
      kind: e2e
      ref: 44-MOTION-QUALIFICATION.md
      status: passed
    human_judgment: false
---

# First-party motion scene qualified

The approved replacement has a GO. P1 Right moves a square via a
cartridge-RAM position value. The square stays at its new position after
release. The neutral replay keeps it at the starting position. Two fresh
runs per branch reproduced the expected positions in released ProSystem
and the corresponding frame hashes in Muhtari. The original
doublebuffer NO-GO remains a valid result for that separate fixture.
