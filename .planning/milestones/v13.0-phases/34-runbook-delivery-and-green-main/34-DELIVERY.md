# v13.0 documentation delivery

[PR #91](https://github.com/szTheory/muhtari/pull/91) passed required CI and
squash-merged on 2026-12-14. The advertised PR head
`24b169cdc7900269e1da5dac8fe566fa82cb4160` and GitHub's tested merge `b204fc284b7acf7c08a3b724adfda9235a866ada`
differ as expected. The tested merge tree matched the reviewed head and the
delivered squash `059912fdcfa2b050b9cb7ce8198f602372306e53`. Both ARM64 quality artifacts
record the expected measured checkout, distinct run URL, and real preceding
`main` `0194e3b8eb6e6a15f718477619209aed34b40b24` as the independent base. Their current
and base environments match within each run.

## Hosted delivery timing

Times are seconds. Active and final run metadata were inspected. Both completed
CI runs and the docs Release evaluation have no failed or cancelled jobs.
This is delivery verification, with different events and a newer runner image
than the historical cohort.

| Run | Workflow start delay | ARM64 starts | ARM64 job | Candidate | Independent base | RetroArch finishes | CI required finishes | Wasm32 finishes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| [49368939288](https://github.com/szTheory/muhtari/actions/runs/49368939288) | 0 | 66 | 2662 | 1021 | 1587 | 2785 | 2790 | 2876 |
| [49378503365](https://github.com/szTheory/muhtari/actions/runs/49378503365) | 0 | 12 | 2729 | 1045 | 1638 | 3092 | 3097 | 3203 |

The last native job was `build (windows-arm64)` on the PR
and `build (macos-x64)` on main. Separate the time to
required CI from the Wasm32 report. During main CI both macOS jobs awaited
runner assignment for longer than their historical starts. Delay before
runner assignment is separate from Windows ARM64 test cost.

- build (macos-arm64) waited 2138 s between its creation and recorded start, then ran 423 s. [Job](https://github.com/szTheory/muhtari/actions/runs/49378503365/job/151970481300)
- build (macos-x64) waited 1980 s between its creation and recorded start, then ran 1055 s. [Job](https://github.com/szTheory/muhtari/actions/runs/49378503365/job/151970481366)

The queue observations do not identify a build optimization. The Phase 33
disposition stands.

[Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49378503353) completed on the delivered source.
Release-please and release-target succeeded in 24 seconds
from run creation. Publication-related jobs skipped because the documentation
squash commit produced no release target. No new package was expected.

## Existing latest stable package

The immutable [v0.18.1 tag](https://github.com/szTheory/muhtari/releases/tag/v0.18.1)
points to `a051a3b3e3da1464c92d1e8084465411cb1f228d`. Its [stable Release run](https://github.com/szTheory/muhtari/actions/runs/44726103946)
passed exact-source full CI, independent release equality, published asset
verification and the hosted latest-install job. Release evaluation for the new
documentation source and the prior stable publisher run are separate receipts.

Fresh delivery checks:

- `gh release view --json tagName,isPrerelease,isDraft,assets` exited 0 and confirmed
  v0.18.1 as latest with 19 nonempty ZIPs and the checksum file.
- `gh release download v0.18.1 --dir TEMP/latest-release` and
  `GITHUB_REPOSITORY=szTheory/muhtari SOURCE_REF=refs/heads/main sh scripts/publish.sh verify v0.18.1 TEMP/latest-release`
  exited 0. All published ZIPs and their downloaded bytes matched the checksum
  file and verified against the required signer workflow and main ref. Altered
  archive controls failed verification. The initial attempt returned 1 while
  initializing the Sigstore verifier. Redirecting the CLI cache into task
  scratch resolved that local error.
- `cmake -DREADME=README.md -DBASE_URL=https://github.com/szTheory/muhtari/releases/latest/download/ -DHOME_DIR=TEMP/latest-install -P tests/cmake/install_line.cmake` exited 0.
  The exact README installer placed the Apple Silicon core and info under the
  task's isolated directory. No host application or device was involved.
- `cmake -DINPUT=RUN_JSON -DEXPECTED_SHA=FULL_SHA -P tools/check_ci_run.cmake`
  exited 0 for PR CI and the exact-source main run.
- `gh pr list --label 'autorelease: pending' --state open` returned no entries.

The pre-existing [scheduled Nightly failure](https://github.com/szTheory/muhtari/actions/runs/49212360257)
on the previous main source reported an Ubuntu package-index file-size mismatch
before the ARM64 bench could start. That run is outside the delivery receipts
and remains recorded as failed.
