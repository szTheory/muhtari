---
phase: "52"
plan: "01"
requirements-completed:
  - TUNE-22
  - CICOST-01
coverage:
  - id: delivery-baseline
    description: Recent main CI, Release rehearsal/evaluation and scheduled Nightly timings
    requirement: TUNE-22
    verification:
      kind: other
      ref: 52-ATTRIBUTION.md
      status: passed
    human_judgment: false
  - id: serial-base-attribution
    description: Named publisher groups attributed across two comparable direct main jobs
    requirement: CICOST-01
    verification:
      kind: other
      ref: 52-ATTRIBUTION.md
      status: passed
    human_judgment: false
---

Windows ARM64 leads native CI. A varying later macOS start delay also affects
required CI and Release rehearsal. Publisher lifecycle and attestation
consume about 49% of the Windows quality/independent-base step. Preserve
the current checks and the calibrated Nightly. The next useful observation
for a publisher change is a per-case timed operation within a leading group.

[Receipts, method and limits](52-ATTRIBUTION.md)
