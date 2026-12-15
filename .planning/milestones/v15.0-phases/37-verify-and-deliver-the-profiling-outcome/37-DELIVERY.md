# Phase 37 delivery

## Pull requests and source identity

The profiling instrumentation merged through [PR #95](https://github.com/szTheory/muhtari/pull/95)
as `230caded85c5610e6030988da8d87351b5bb50b7`. Its
[main CI](https://github.com/szTheory/muhtari/actions/runs/49445026165)
passed and the [Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49445026316)
found no new package target. The isolated Release rehearsal on the PR's
exact head used the required release equality, verified the signed checksums
and all archive downloads, passed the README installer and cleaned up its
temporary release and tag. The existing Linux production publisher controls
ran with the SDK archive. [Release rehearsal](https://github.com/szTheory/muhtari/actions/runs/49436114835)

The maintainer guide and documented decision merged through
[PR #96](https://github.com/szTheory/muhtari/pull/96) as
`3dffeff345b3d20ac5685891a3959eaf96db1ddb`. Its exact-head
[PR CI](https://github.com/szTheory/muhtari/actions/runs/49445263091)
passed. The changed files are planning records and a maintainer guide.
They do not select a Release rehearsal under the existing path filter.
The underlying release inputs are those tested by PR #95 and normal main CI.

The Windows ARM64 job logs and quality artifacts for the profiling PRs and
instrumentation push confirm matching candidate and independent-base
inventories, source binding and the existing publisher verdicts. The release
CTest selections were identical for each compared build. The
[Phase 36 profile](../36-attribute-publisher-control-time/36-PROFILE.md)
contains those observations, including the measured serial instrumented base.

## Existing stable package

The published [v0.18.1](https://github.com/szTheory/muhtari/releases/tag/v0.18.1)
has its own [stable Release receipt](https://github.com/szTheory/muhtari/actions/runs/44726103946).
Its exact-source CI, independent equality, publish and latest-install
jobs passed. Fresh read-only checks for this milestone also passed:

- `gh release view --json tagName,isPrerelease,isDraft,assets` confirmed v0.18.1
  as the latest stable package and the expected 20 assets.
- `gh release download v0.18.1 --dir TEMP/latest-release` and
  `GITHUB_REPOSITORY=szTheory/muhtari SOURCE_REF=refs/heads/main sh scripts/publish.sh verify v0.18.1 TEMP/latest-release`
  exited 0. The existing signer, ref, checksum, independent download, and
  changed-byte negative checks all held. The verifier cache and work tree were
  isolated in the task's temporary directory.
- `cmake -DREADME=README.md -DBASE_URL=https://github.com/szTheory/muhtari/releases/latest/download/ -DHOME_DIR=TEMP/latest-install -P tests/cmake/install_line.cmake`
  exited 0. The README installer placed the Apple Silicon core and metadata in
  the disposable tree.

## Normal delivery checks

The document budget check, published-source diff consistency check and
`git diff --check` exited 0. The current/base publisher fixture and
workflow controls kept their original coverage and verdicts. The same
`tools/check_ci_run.cmake` exact-head audit passed for the profiling PR's
direct and called CI, the instrumentation merge, and the Phase 37 PR.

The exact delivered source passed [main CI](https://github.com/szTheory/muhtari/actions/runs/49452054573) and
[Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49452054583) on attempt 1 and
1, respectively. The exact-source CI audit exited 0.
Release selected no new package. Its publish and latest-install jobs were
skipped for this source, and the package checks above cover the actual stable
release.

### Queue, critical path and job time

| Run | Workflow start delay (s) | Last native build ends (s from creation) | Required CI gate ends (s) | Wasm32 ends (s) |
|---|---:|---:|---:|---:|
| [Instrumentation main](https://github.com/szTheory/muhtari/actions/runs/49445026165) | 0 | 1,851 | 2,116 | 2,104 |
| [Phase 37 PR](https://github.com/szTheory/muhtari/actions/runs/49445263091) | 0 | 2,656 | 2,703 | 2,876 |
| [Phase 37 main](https://github.com/szTheory/muhtari/actions/runs/49452054573) | 0 | 2,460 | 2,497 | 2,727 |

Windows ARM64 was the last native build in the first two runs. In Phase 37
main, `build (windows-arm64)` finished last. Windows ARM64 took
2,449 s, including 918 s
for candidate build/test/package and 1,491 s
for quality and the independent base. RetroArch started 3 s after
the native fan-in and took 30 s. The last finished contributing
job before the required gate was `retroarch`. The exact-source
Release job chain finished target evaluation at
21 s after creation with a 0 s
workflow start delay.

No reviewed job in these runs failed or was cancelled. Runner availability
varied and some jobs were skipped by the existing workflow conditions.
These observations preserve distinct start delay and execution clocks.
They do not support a cache, parallelism, capacity, timeout or workflow
topology change. The publisher attribution and measured limits are recorded in
[the disposition](37-DISPOSITION.md).
