# v21.0 hosted delivery

[PR #109](https://github.com/szTheory/muhtari/pull/109) merged at
`67932bba8bd153e397b74525bf663302da64aaa6`. The tree equals the reviewed
PR head `f5e3c9e326023af331fbe0f9de023249301de521`, confirmed with
`git rev-parse HEAD^{tree}` and the matching GitHub commit tree.

| Gate | Exact source | Receipt |
| --- | --- | --- |
| Required PR CI and Wasm | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49704719228) |
| PR-triggered Nightly | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49704719430) |
| Required main CI and Wasm | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49710990856) |
| Release evaluation | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49710990865) |

`gh run view RUN --json attempt,createdAt,headSha,status,conclusion,jobs,url`
and `cmake -DINPUT=RECEIPT -DEXPECTED_SHA=SHA -P tools/check_ci_run.cmake`
exited 0 for required PR and main CI. Release evaluation passed in 26 seconds from
workflow creation and selected no publication target.

## Queue and required path

PR native jobs started 37–40 seconds after workflow creation while the
superseded run was cancelled. The current run cancelled no jobs. Windows
ARM64 took 43m03s, with 16m19s for build/test/package and 26m04s for
independent-base quality observations. RetroArch started 10s after
Windows ARM64 finished and ran for 36s. The required result passed after
44m30s. Advisory Wasm finished after 45m55s. The PR-triggered Nightly
took 19m44s with cross-platform equality as the critical path and no
cancellations. Its scheduled property job was skipped by design.

The first PR head's CI was superseded after the guide's TIA wording
correction. Its cancellation occurred about a minute after workflow
creation. Its separate PR Nightly completed on the old head. These are
historical results only. [Superseded CI](https://github.com/szTheory/muhtari/actions/runs/49704636532) ·
[Superseded PR Nightly](https://github.com/szTheory/muhtari/actions/runs/49704636539)

On main, native jobs started 10–13 seconds after workflow creation.
Windows ARM64 took 43m13s, with 16m25s for build/test/package and
26m08s for independent-base quality observations. RetroArch began 8s
after Windows ARM64 completed, ran 44s, and was the last prerequisite
for the required result. The aggregate passed after 44m20s. Advisory Wasm finished after 46m44s.
No required-path cancellations occurred. PR and main repeat the large
independent-base cost and show short RetroArch waits, consistent with
keeping the existing gates pending evidence of equivalent cheaper work.
