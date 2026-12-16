# v20.0 hosted delivery

[PR #107](https://github.com/szTheory/muhtari/pull/107) merged at
`daf9d149133c0fb3c237946f9a27372c0fc5f9f6`. The merge tree equals the
tree of reviewed PR head `fa7bce60a2c8adeb9e8512ffed5498e92e042240`.
`git rev-parse HEAD^{tree}` and `gh api repos/szTheory/muhtari/commits/SHA --jq .commit.tree.sha`
established that match before switching to the closeout branch.

| Gate | Source | Receipt |
| --- | --- | --- |
| Required PR CI and Wasm | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49684945833) |
| PR-triggered Nightly | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49684945883) |
| Required main CI and Wasm | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49694011044) |
| Release evaluation | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49694011277) |

`gh run view RUN --json attempt,createdAt,startedAt,headSha,jobs,url,status,conclusion`
exited 0. With that JSON, `cmake -DINPUT=RECEIPT -DEXPECTED_SHA=SHA -P tools/check_ci_run.cmake`
exited 0 for PR and main CI. Both WASI inventory steps passed. Release evaluation
took 18 seconds and did not select a publication target.

## Queue and critical path

The initial PR jobs started after 2 seconds. Windows ARM64 was the last
native job at 45m36s, with 17m08s building, testing and packaging the
candidate and 27m42s in independent-base observations. Wasm then
took 2m48s. The RetroArch smoke job waited 12m11s for its runner, then
executed in 41s. Required CI passed 58m45s after workflow creation.
No jobs were cancelled. The PR Nightly finished in 15m59s, with
cross-platform equality dominating. Its scheduled property job was
skipped by design; the first calibrated scheduled receipt is pending.

The PR wait adds one observed hosted queue outlier to prior normally
short RetroArch queues. Preserve the archive requirement and existing
coverage. Revisit early smoke scheduling if comparable runs show
recurring required-path savings. The Windows independent-base
observations remain the largest measured step.

On main, the Windows ARM64 job took 43m22s, including
26m19s for independent-base
observations. The macOS ARM64 and x64 jobs started 7m31s
and 6m32s after workflow creation and finished before
the last native job. Wasm took 2m25s. RetroArch queued for
2m17s and ran for 0m31s. The final downstream
build consumer was `retroarch`. Main CI required passed in 46m27s.
Main CI cancelled no jobs.
