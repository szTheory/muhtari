# Practice-reset delivery

[PR #111](https://github.com/szTheory/muhtari/pull/111) squash-merged reviewed
head `8d8c545c8d0257ff117c1963a224f5b30f7e50b5` as
`3a9b46d4f60d9a641391b21e39125719bf0b4823`. Git's tree IDs matched (exit 0).

| Gate | Source | Result |
| --- | --- | --- |
| CI including Wasm and standard RetroArch smoke | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49726423954) |
| Nightly regression and equality | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49726423976) |
| Release rehearsal | PR head | [Passed](https://github.com/szTheory/muhtari/actions/runs/49726424186) |
| Full main CI including Wasm | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49733439377) |
| Release evaluation | Merge commit | [Passed](https://github.com/szTheory/muhtari/actions/runs/49733439570) |

The PR's Windows ARM64 lane started 11 seconds after run creation and ran
42m48s, including 25m39s for quality observations and independent base.
Wasm started two seconds after the build lane ended and took 3m19s.
The standard RetroArch smoke job waited about 6m29s after the build lane
and then ran for 46 seconds. This put the macOS runner queue on the end
of the PR critical path. The required aggregate completed at 50m20s.
No PR CI jobs were canceled. This is one hosted queue observation and
supplies no evidence for changing coverage, workflow structure or limits.

PR Release rehearsal completed in 60m27s. Its Windows ARM64 comparison took
25m10s. The rehearsal job took 6m15s, then the install-line job waited about
7m15s and passed in 11 seconds. No work was canceled. Main Release evaluation
passed in 25 seconds and skipped publication. Stable v0.18.1 remains latest.

Main CI completed in 51m32s. Windows ARM64 started 15 seconds after run
creation and ran 41m40s, including 24m57s for the independent-base step.
Wasm started three seconds after that lane and passed in 3m24s. The standard
RetroArch smoke job waited about 8m46s for a hosted macOS runner after the
Windows lane and then passed in 45 seconds. The required aggregate passed
two seconds after the smoke job. No jobs were canceled. The comparisons and
runner queues repeat the measured cost centers and offer no supported change
to a required gate in this milestone. `gh run watch --exit-status` and the
run/job receipt queries exited 0.

PR Nightly spent 22m33s on big-endian equality. Its scheduled-only
property and report jobs were skipped by design. The successful calibrated
scheduled run is recorded in the [maintenance baseline](../50-tune-up-and-qualify-the-practice-reset-route/50-QUALIFICATION.md).
These CI jobs are ordinary existing checks. The practice-reset result is
qualified through the native test host.
