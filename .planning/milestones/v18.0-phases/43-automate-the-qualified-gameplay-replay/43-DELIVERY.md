# v18.0 hosted delivery

[PR #103](https://github.com/szTheory/muhtari/pull/103) merged at
`083a5bb3bb8d53b6e85d9c39aa679db8e21827e6`. The merged tree matched the
verified PR head `acfe12f17150a124cbad554da9d793d3193d0176`.

| Gate | Exact source | Receipt |
| --- | --- | --- |
| Required PR CI and complete workflow | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49638705410) |
| PR-triggered Nightly jobs | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49638705385) |
| Required main CI and complete workflow | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49650742615) |
| Main Release evaluation | Merge commit | [Passed, no release target](https://github.com/szTheory/muhtari/actions/runs/49650742790) |

For both CI runs, `gh run view RUN --json attempt,createdAt,startedAt,headSha,jobs,url,status,conclusion`
and `cmake -DINPUT=RECEIPT -DEXPECTED_SHA=SHA -P tools/check_ci_run.cmake`
exited 0. Wasm finished successfully on both sources. No release PR was
opened. [v0.18.1](https://github.com/szTheory/muhtari/releases/tag/v0.18.1)
remains the latest stable package.

## Queue and critical path

- PR CI started within seconds and reached required success in 60m12s.
  The macOS runners took 30m18s and 34m33s to start. RetroArch started
  9m35s after the last native build finished and ran for 40s. Windows
  ARM64 ran 45m51s, the longest individual job. Wasm took 3m18s and
  completed before the required check.
- Main CI reached required success in 45m38s. The macOS native jobs
  started in 7m40s and 10m09s. Windows ARM64 controlled the required
  path at 44m42s. RetroArch started 8s after it finished and took 33s.
  Wasm took 3m18s and finished after the required aggregate.
- The Release evaluation took 26s. Both CI runs had no cancelled jobs.
  The differing queues and triggers do not isolate a workflow change.
  Retain current coverage and bounds. Native local CI already gave
  fast feedback for the CMake and documentation changes.
- No new scheduled Nightly arrived during delivery. The PR-triggered
  pass is scoped to that event. See [Phase 42](../42-tune-up-and-gameplay-replay-qualification/42-QUALIFICATION.md#delivery-baseline)
  for the earlier scheduled cancellation and distinct manual pass.
