# Phase 35 documentation delivery

[PR #93](https://github.com/szTheory/muhtari/pull/93) passed the planning-only
PR checks and squash-merged. The main source `1f53bae64be349e56fa25210280850b48f79c5c8` has the same Git
tree as the reviewed head `bfb2edb42f531b323f0e1d35b6a132c4fa761764`. Its full CI workflow and
Release evaluation both passed. Release-target found no package to publish.
The latest stable release remains [v0.18.1](https://github.com/szTheory/muhtari/releases/tag/v0.18.1).
The Wasm32 advisory job passed.

## CI and Release review

Times are seconds. Gate finish and last finish are measured from run
creation. The table includes active observations and completed run receipts.

| Run | Start delay | Longest completed job | Gate finish | Last finish | Cancelled |
|---|---:|---|---:|---:|---:|
| [Phase PR CI](https://github.com/szTheory/muhtari/actions/runs/49410636043) | 0s | hygiene (124s) | 131s | 131s | 0 |
| [Merged main CI](https://github.com/szTheory/muhtari/actions/runs/49411053662) | 0s | build (windows-arm64) (1858s) | 1904s | 2100s | 0 |
| [Merged Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49411053940) | 0s | release-please (14s) | 23s | 23s | 0 |

Windows ARM64 started after 9s on main. It spent 696s
in candidate build, test and package and 1127s in the independent-base
step. The run adds a whole-job measurement. It has no case-group breakdown
or comparison that would justify a cache, timeout or workflow change.

## Commands and outcomes

- `gh run view RUN --json attempt,createdAt,startedAt,status,conclusion,headSha,url,jobs` exited 0 on the three runs above.
- `cmake -DINPUT=RUN_JSON -DEXPECTED_SHA=FULL_SHA -P tools/check_ci_run.cmake` exited 0 for the PR and the exact main run.
- `gh api repos/szTheory/muhtari/git/commits/MERGE --jq .tree.sha` and `git rev-parse HEAD^{tree}` exited 0 and reported the same reviewed tree.
- The matching Release receipt records successful release-please and release-target jobs, with release CI, equality, publish and latest-install skipped because there was no package target.
