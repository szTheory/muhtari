# CI turnaround disposition

Keep the existing CI and Release workflows. The [hosted baseline](../32-measured-ci-critical-path-attribution/32-BASELINE.md)
shows that the serial independent-base test pass dominates the longest native
job. Its publisher fault controls take roughly 13–14 minutes on all six
Windows ARM64 samples. The remediation target is the test harness if
measurements can isolate redundant work. No before/after speedup is claimed.

| Candidate | Disposition and evidence |
|---|---|
| Reduce repeated publisher harness setup | Highest-value lead. The observed unit is a single large CTest. The test source exercises distinct inventory, digest, bundle identity, GitHub response, rehearsal cleanup, attestation, package and install faults. It includes many simulated subprocess calls, but the logs lack per-class attribution. Keep the cases. Revisit after time measurements for the prepare, lifecycle/API, and attestation/install groups identify a repeatable cost and a same-fault comparison proves the change. |
| Parallelize the genuine base tests | The current Windows base explicitly runs serially to isolate contention with the copied-tool context, and validates the five original preset steps before running them. Candidate wall time is not an equivalent comparison. A runner-matched experiment would need to demonstrate equal actual coverage and reliable behavior under contention across repeated runs. |
| Move or reuse the base result | An independent job, cache or existing artifact would change the runner cost or break the same-run producer comparability until provenance and the exact base environment can be verified. Existing quality receipts bind both trees, pins, environment and run. More jobs or a cache do not isolate the measured publisher cost. |
| Skip publisher controls on Windows, shorten deadlines, or restructure the Release tail | The controls exercise required distinct failures. Reducing timeouts only changes failure behavior, and direct CI being green before Wasm32 ends does not make the reusable Release job ready to publish. Current traces include full release equality, reusable CI, attested publication and latest-install. |

The checked-in CI, Release and publisher behavior and native inventories
are identical to the reconciled upstream branch. The baseline already
contains real successful current/base test runs and stable equality, publish
and install receipts. A fresh exact-source delivery is tracked in the last
phase. No extra hosted dispatch was needed for the decision.

## Local preflight

- `act -l -W .github/workflows/ci.yml` exited 0 and listed the CI job graph.
  This quick check did not start a Docker job. It cannot measure Windows
  ARM64 or verify hosted credentials, artifact provenance or publication.
- `cmake --preset hygiene -B TEMP/hygiene-build`,
  `cmake --build TEMP/hygiene-build` and
  `ctest --test-dir TEMP/hygiene-build -L '^hygiene$' --no-tests=error --output-on-failure`
  exited 0. Those checks include the required-job graph, classifier and its
  faults, publisher-set controls and repository hygiene. They are local
  results. No hosted workflow or emulator runtime behavior is inferred.
- `git diff --exit-code origin/main -- .github CMakePresets.json tests scripts cmake tools`
  exited 0 after integrating the source-qualified upstream dependency update.
