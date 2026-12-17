# Rescue diagnosis delivery

[PR #118](https://github.com/szTheory/muhtari/pull/118) squash-merged
`c04a9776de72fe2ad322862f8f572ca4c3bfb8ab` as
`0e761d424b25cde7c9f1bdc55a49cc8429cd8710` with identical tree IDs
(`git rev-parse` on both, exit 0). Emulation source and the
compatibility ledger are unchanged.

| Run | Result and timing |
| --- | --- |
| [PR CI](https://github.com/szTheory/muhtari/actions/runs/49914755166) | Passed in 43m04s. Windows ARM64 was the longest job at 31m13s. |
| [Main CI](https://github.com/szTheory/muhtari/actions/runs/49923081856) | Passed in 51m08s. Windows ARM64 took 46m48s. The macOS build jobs started 22 to 29 minutes after the run was created; Wasm and RetroArch followed Windows ARM64. |
| [Main Release](https://github.com/szTheory/muhtari/actions/runs/49923081979) | Passed in 32s. Release evaluation ran; package work was skipped. |

`gh run view RUN --json jobs` exited 0 and showed no failed or cancelled
job in these runs.

## Efficiency

Windows ARM64 is still the critical path. Its duration on the same tree
differed by about 15 minutes between the PR and main runs, so one pair
does not support a change to timeouts, caches, topology or coverage.
