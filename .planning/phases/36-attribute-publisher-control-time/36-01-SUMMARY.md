---
phase: 36-attribute-publisher-control-time
plan: "01"
status: complete
one-liner: "Timed the existing publisher controls. Two Windows ARM64 profiles put about 93% of the case in rehearsal lifecycle and attestation."
requirements-completed:
  - PUBPROF-01
  - PUBPROF-02
  - PUBPROF-03
coverage:
  - id: PUBPROF-01
    description: "Complete local profile with preserved positive and rejection verdicts"
    requirement: PUBPROF-01
    verification:
      kind: integration
      ref: "36-PROFILE.md local preflight, failed-fixture and frozen-clock controls"
      status: pass
    human_judgment: false
  - id: PUBPROF-02
    description: "Source-bound Windows ARM64 publisher profiles from normal CI"
    requirement: PUBPROF-02
    verification:
      kind: integration
      ref: "36-PROFILE.md direct and Release-called CI jobs and quality artifacts"
      status: pass
    human_judgment: false
  - id: PUBPROF-03
    description: "Repeated baseline with role, variance, clocks and future comparison metric"
    requirement: PUBPROF-03
    verification:
      kind: other
      ref: "36-PROFILE.md Windows ARM64 baseline"
      status: pass
    human_judgment: false
completed: 2026-12-15T01:58:59Z
---

# Phase 36 plan summary

Instrumented group boundaries in the existing control harness. The native
quality step recorded the built source and role, the CTest whole-test time
and the collected groups. Local verification and both Windows ARM64
profiles are recorded in [the profile](36-PROFILE.md).

**Tasks:** 2
