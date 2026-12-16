# Phase 52 context

The maintainer needs a breakdown of the recurring Windows ARM64 serial
independent-base comparison. Use completed main CI, the most recent Release
rehearsal/evaluation and calibrated scheduled Nightly. Compare named test
groups across runs with matching role, toolchain, region and fixtures.
Account for revision and inventory differences explicitly.

Reuse v15 publisher group timing and v17 digest work. Consider retaining the
workflow, simplifying a measured group with equivalent verdicts, and changing
scheduling. Only a repeated and comparable improvement with the same checks
can justify either change. Use existing jobs and receipts. Preserve current
release, remote and live-test limits.
