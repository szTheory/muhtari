---
phase: 55
plan: "01"
status: complete
requirements-completed:
  - RESCUE-03
coverage:
  - id: runner-comparison
    description: Fresh action and omission runs establish the scoped disagreement and the short transition reproducer
    requirement: RESCUE-03
    verification:
      kind: e2e
      ref: 55-VERIFICATION.md
      status: passed
    human_judgment: false
  - id: guide-delivery
    description: Generated compatibility guide and replay recipe verified locally with hosted delivery pending
    requirement: RESCUE-04
    verification:
      kind: integration
      ref: 55-VERIFICATION.md
      status: pending
    human_judgment: false
---

Published-ready reproduction records where the headless runner diverges from
the independent rescue. Shipping owns the hosted part of RESCUE-04.
