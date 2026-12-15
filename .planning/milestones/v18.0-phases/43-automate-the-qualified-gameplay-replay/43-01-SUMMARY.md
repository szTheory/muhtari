---
phase: 43-automate-the-qualified-gameplay-replay
plan: "01"
status: complete
one_liner: Native and Wasm CI check the qualified projectile replay and its input omission.
requirements-completed:
  - GAME-03
  - GAME-04
coverage:
  - id: GAME-03
    description: The CI runner exercises the confirmed projectile and its input-omission control
    requirement: GAME-03
    verification:
      kind: e2e
      ref: runner.smasteroids_replay
      status: pass
    human_judgment: false
  - id: GAME-04
    description: The generated compatibility page records the exact workload and scope
    requirement: GAME-04
    verification:
      kind: integration
      ref: 43-DELIVERY.md
      status: pass
    human_judgment: false
---

The normal runner suite uses the pinned built sample and checks two
version 1 movies. The same pre-input and release hashes bracket two
distinct frame-27 outcomes. The generated compatibility page records
the independently observed action and its scope.

Main CI and Release evaluation passed on the merged source.
[Hosted delivery](43-DELIVERY.md)
