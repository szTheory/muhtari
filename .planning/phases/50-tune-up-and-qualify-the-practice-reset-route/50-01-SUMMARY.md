---
phase: "50"
plan: "01"
requirements-completed:
  - TUNE-21
  - RESET-01
coverage:
  - id: maintenance-receipts
    description: Review exact-source CI, Release and calibrated scheduled Nightly.
    requirement: TUNE-21
    verification:
      kind: other
      ref: 50-QUALIFICATION.md
      status: passed
    human_judgment: false
  - id: cartridge-ram-route
    description: Observe the exact first-party scene and its writable descriptor in the loaded module.
    requirement: RESET-01
    verification:
      kind: integration
      ref: 50-QUALIFICATION.md
      status: passed
    human_judgment: false
---

The first-party scene and current libretro module qualified for the offline
practice reset. P1 Right moves the rendered square and the descriptor byte
from 32 to 96, where both stay after release. The maintenance review supports
keeping the current gates. See [qualification](50-QUALIFICATION.md).
