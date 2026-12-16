# Windows ARM64 CI cost decision delivery

[PR #113](https://github.com/szTheory/muhtari/pull/113) squash-merged
`4c61e717917b5ca58d8cfb8cd55484584bf88ad8` as `9eee8519f96cea59bebe02d34f0d0275e2854596`. The reviewed head and
merge have identical Git tree IDs. The diff consists of the planning
records and the owner instruction in AGENTS.md, with full CI selected
by the existing classifier.

| Gate | Source | Result |
| --- | --- | --- |
| Required PR CI | Reviewed PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49846950007) |
| Required main CI | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49853714713) |
| Release evaluation | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49853714799) |

PR CI started 0 s after creation with 0
cancelled jobs. Windows ARM64 began 12 s after creation and ran 30m08s. The candidate build/test/package step took 11m10s. The comparison took 18m19s. RetroArch began 2s after Windows and ran 35s. Wasm ran 3m22s. Required CI finished at +31m02s.

Main CI started 0 s after creation with 0
cancelled jobs. Windows ARM64 began 18 s after creation and ran 31m45s. The candidate build/test/package step took 11m49s. The comparison took 19m06s. RetroArch began 3s after Windows and ran 34s. Wasm ran 3m33s. Required CI finished at +32m45s.

Main Release started 0 s after creation with
0 cancelled jobs. Release Please and target evaluation
completed at +25s. Package work skipped. The Release evaluation
is source acceptance for the delivery and does not add a release-mode
performance sample. The PR and main CI paths remain separate cohorts.
The observed costs provide no equivalent reduction in required work.

The receipt queries (`gh run view --json`), tree comparison and
`cmake -DINPUT=RUN_JSON -DEXPECTED_SHA=MERGE_SHA -P tools/check_ci_run.cmake`
for main exited 0. The Release receipt matched the merge SHA and both
evaluation jobs passed.

The same CMake audit on the PR receipt exited 1 because GitHub reported
`changes` as `in_progress` with a success conclusion and a completion time.
The attempt and individual job APIs returned the same pair, with all job
steps complete. The [required aggregate](https://github.com/szTheory/muhtari/actions/runs/49846950007/job/153619520238)
completed successfully and `gh pr checks 113 --required --json` exited 0.
The PR receipt is retained as reported. The exact-source main audit supplies
the formal CI acceptance for this delivery.
