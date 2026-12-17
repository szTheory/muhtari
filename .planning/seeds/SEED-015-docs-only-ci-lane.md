---
id: SEED-015
status: dormant
planted: 2026-12-16
planted_during: v26.0 delivery CI review
trigger_when: next milestone tune-up, or the next docs-only pull request that waits on the native matrix
scope: small
audit_acknowledged:
  milestone: v26.0
  at: 2026-12-16
  status: dormant
---

# Faster CI signal: docs-only lane and base-run reuse

A pull request whose only non-planning changes were two docs pages and the
prose inside `tools/compat_doc.cmake` ran the whole native matrix and four
pull-request Nightly jobs
([CI](https://github.com/szTheory/muhtari/actions/runs/49963823067),
[Nightly](https://github.com/szTheory/muhtari/actions/runs/49963823129)).
The last full main run took 51 minutes
([49923081856](https://github.com/szTheory/muhtari/actions/runs/49923081856)).
`scripts/classify-changes.sh` treats only `.planning/` as light.

Candidates, smallest first:

- Run `policy.compat_doc_fresh` and `docs.budgets` in the hygiene job too, so a
  stale or oversized page fails in about 90 seconds. Today they are registered
  for the `ci` preset and are not in `tests/inventory/hygiene.txt`.
- Narrow the `tools/**` path filter in `nightly.yml`, so a change to the doc
  generator does not start big-endian, bench, fuzz and vector jobs.
- Classify `docs/**`-only changes as light once the hygiene job covers every
  check that reads those files. List those checks first; some tests read docs
  (for example `install_line.cmake` reads the README).

Larger candidate, for changes that do build: each native job builds and tests
the candidate, then does the same for the base commit with tests run one at a
time. In run 49963823067 the two steps took 190/189 s (Linux x64), 87/84 s
(Linux ARM64), 190/198 s (macOS ARM64) and 326/294 s (macOS x64), so the base
is about half of each job. The push run on `main` for that base commit has
already produced the same lane's observations. Reusing them could remove the
second build, if the comparison stays independent of the candidate: take them
only from a successful `main` push run for the exact base SHA, keep the
environment string match in `tests/cmake/quality_evidence.cmake`, and build the
base as today when the artifact is missing, expired or differs. Runner image
drift will force the fallback some of the time, so measure the hit rate from
past runs before changing anything. This is a different proposal from the
scheduling changes the v23.0 decision looked at.

No tests were found to be redundant in this review. The Windows ARM64
independent-base cost already has a recorded decision to keep it until a
per-case measurement exists (v23.0); do not reopen it from job totals.
