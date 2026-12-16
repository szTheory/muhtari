---
phase: 46-tune-up-and-measure-input-response
plan: 01
requirements-completed:
  - TUNE-19
  - INPUTLAT-01
  - INPUTLAT-02
coverage:
  - id: tune-up
    description: Review exact-source CI, release and available Nightly receipts
    requirement: TUNE-19
    verification:
      kind: other
      ref: 46-MEASUREMENTS.md
      status: passed
    human_judgment: false
  - id: guest-read
    description: Find the first INPT5 read that sees the diagnostic input
    requirement: INPUTLAT-01
    verification:
      kind: integration
      ref: 46-MEASUREMENTS.md
      status: passed
    human_judgment: false
  - id: visible-response
    description: Find the first output matching the qualified movement
    requirement: INPUTLAT-02
    verification:
      kind: integration
      ref: 46-MEASUREMENTS.md
      status: passed
    human_judgment: false
---

The first pressed read is in frame 3 at tick 240561. The first moved
SuperGame frame is output 20, following input row 20 in the same call.
[Commands and source evidence](46-MEASUREMENTS.md)
