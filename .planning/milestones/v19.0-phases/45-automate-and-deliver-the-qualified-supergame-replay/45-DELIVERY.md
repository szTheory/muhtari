# v19.0 hosted delivery

[PR #105](https://github.com/szTheory/muhtari/pull/105) merged at
`e25ffbe819aea5751077cf15689cd5aa001d40ec`. The merged tree matched reviewed head
`09e1da3eacd5932e8384262df3b3e998f1b22a0d`.

| Gate | Exact source | Receipt |
| --- | --- | --- |
| PR required CI and Wasm | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49667525212) |
| PR-triggered Nightly | PR head | [Success](https://github.com/szTheory/muhtari/actions/runs/49667525252) |
| Main required CI and Wasm | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49675724248) |
| Release evaluation | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49675724577) |

`gh run view RUN --json attempt,createdAt,startedAt,headSha,jobs,url,status,conclusion`
and `cmake -DINPUT=RECEIPT -DEXPECTED_SHA=SHA -P tools/check_ci_run.cmake`
exited 0 for PR and main CI. The Release evaluation completed without
a release target. Stable v0.18.1 remains the latest published package.

## Queue and critical path

- PR CI reached required success in 44m48s. Intel macOS and ARM64
  macOS started 20s and 3s after classification. Windows ARM64 was
  the last native job at 43m51s. RetroArch started 8s later and ran for
  33s. Wasm took 3m18s.
- Main CI reached required success in 32m32s. Intel macOS and ARM64
  macOS started 11s and 3s after classification. Windows ARM64 again
  finished last at 31m36s. RetroArch started 3s later and ran for 36s.
  Wasm took 2m12s.
- No CI or Release jobs were cancelled. Release Please ran for 11s.
  The release target check took 4s.

The Windows ARM64 independent-base check controlled the path in both
runs. Its elapsed time fell from about 26 minutes to 19 minutes
without a workflow change. Earlier RetroArch scheduling could remove
only about 40 seconds from these required paths. Keep current
coverage and resource limits. Revisit the dependency when comparable
runs show enough recurring savings to justify it while preserving
source-bound archives and every required check.

The first calibrated scheduled property run remains pending. The PR-triggered Nightly passed and exercises its separate PR job set. [Latest scheduled Nightly](https://github.com/szTheory/muhtari/actions/runs/49462878335)
