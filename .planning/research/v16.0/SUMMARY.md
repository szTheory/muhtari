# v16.0 research summary (2026-12-15)

Sources: [NIGHTLY.md](NIGHTLY.md), [FIRST-USE.md](FIRST-USE.md) and an
adversarial pass over the scope.

- The last successful `prop` job was 2026-10-28
  ([40632036138](https://github.com/szTheory/muhtari/actions/runs/40632036138)).
  Every scheduled run since 2026-10-29 was cancelled at the job cap.
- Raising only the cap cannot work: the 390-second per-test timeout fires first.
  Raise both for one provisional measuring run, then set both from that run
  (DEC.47). This is an explicit, scoped change to SEED-010's deferral.
- Keep one job: the JUnit inventory check expects all eight properties in one
  report, and `policy.nightly.controls` pins the job name and its condition.
- After calibration, the Nightly report must include `prop`. The job stays out
  of the required merge check.
- A branch dispatch runs `prop`; it also runs `report`, which may write the
  Nightly issue.
- The three first-use gaps are test or documentation changes with no API, ABI,
  state or emulation effect. `docs/testing.md` is within 48 bytes of its budget.
- Deferred: monthly runner minutes show as unavailable in the digest. Cause not
  established.
- Unverified: whether `needs.<job>.result` reports success for a failed
  `continue-on-error` job. Removing that key avoids the question.
