---
phase: 42-tune-up-and-gameplay-replay-qualification
plan: "01"
status: complete
one_liner: The pinned smasteroids replay passed independent projectile and omission qualification.
requirements-completed:
  - TUNE-17
  - GAME-01
  - GAME-02
coverage:
  - id: TUNE-17
    description: Recorded CI and Release timings and separate scheduled Nightly results
    requirement: TUNE-17
    verification:
      kind: other
      ref: 42-QUALIFICATION.md
      status: pass
    human_judgment: false
  - id: GAME-01
    description: Confirmed the pinned generated sample and its build-only use
    requirement: GAME-01
    verification:
      kind: integration
      ref: built.smasteroids
      status: pass
    human_judgment: false
  - id: GAME-02
    description: Observed the projectile with fire held and its absence with fire omitted
    requirement: GAME-02
    verification:
      kind: integration
      ref: 42-QUALIFICATION.md
      status: pass
    human_judgment: false
---

The 30-call smasteroids replay qualifies for Phase 43. Both emulators
reproduce a visible projectile on frame 27 and the omission has none.
The delivery baseline supports retaining existing CI and Nightly bounds.
See [qualification](42-QUALIFICATION.md) for repeat results and receipts.
