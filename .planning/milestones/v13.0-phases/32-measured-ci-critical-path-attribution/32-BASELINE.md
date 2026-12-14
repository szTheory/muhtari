# Windows ARM64 feedback baseline

Measured on 2026-12-14 from GitHub-hosted job metadata, timestamped runner logs
and the `quality-windows-arm64` artifacts. All six rows are successful first
attempts with no cancelled jobs. The candidate and base metric SHAs and run
URLs agree with the run and its base receipt. The artifact environment matches
within each pair and across these samples (native MSVC 19.52.37029.0 ARM64 and
the same two fixture signatures). All four CTest streams per run passed, and
candidate/base test-name sets matched within each CI and release-test selection
(736 and 8 cases). Fixture signatures and case names still allow implementation
differences. Windows image revisions differ where shown. Treat pooled CI
numbers as a descriptive reference, and match image and workloads for causal comparisons.
The candidate CI workflow revision changes once in the cohort to enable a package
check for Ubuntu x64. It does not enable that check on Windows ARM64. The preset,
Windows independent-base producer and committed native inventory are identical
across the candidate sources. The two stable releases share the Release workflow
revision. The dependency-update source changes the App-token action in Release
and remains a direct-CI sample only.

| Cohort | Run / ARM64 job | Built source | Independent base | Windows image |
|---|---|---|---|---|
| Full main CI | [44606205865](https://github.com/szTheory/muhtari/actions/runs/44606205865) / [135850522549](https://github.com/szTheory/muhtari/actions/runs/44606205865/job/135850522549) | `ac4ee132449f82848da1db493c428f78d463d6cd` | `96be772eb7b9bfa130c55e210599f30f530b852c` | `20261112.217.1` |
| Full main CI | [44725660837](https://github.com/szTheory/muhtari/actions/runs/44725660837) / [136252358208](https://github.com/szTheory/muhtari/actions/runs/44725660837/job/136252358208) | `3686819bfea5a71e748df12aa65bf17ab87a9942` | `cd7ce9e792b452647e0d438ee6d188ff778c4641` | `20261115.219.1` |
| Full main CI | [44726104022](https://github.com/szTheory/muhtari/actions/runs/44726104022) / [136253841531](https://github.com/szTheory/muhtari/actions/runs/44726104022/job/136253841531) | `a051a3b3e3da1464c92d1e8084465411cb1f228d` | `3686819bfea5a71e748df12aa65bf17ab87a9942` | `20261112.217.1` |
| Full main CI | [46058725308](https://github.com/szTheory/muhtari/actions/runs/46058725308) / [140707546266](https://github.com/szTheory/muhtari/actions/runs/46058725308/job/140707546266) | `0194e3b8eb6e6a15f718477619209aed34b40b24` | `8cc303f36d1c43bb60496e1bd15f936171edbc17` | `20261123.225.2` |
| Stable Release | [44606205880](https://github.com/szTheory/muhtari/actions/runs/44606205880) / [135850772298](https://github.com/szTheory/muhtari/actions/runs/44606205880/job/135850772298) | `ac4ee132449f82848da1db493c428f78d463d6cd` | `96be772eb7b9bfa130c55e210599f30f530b852c` | `20261115.219.1` |
| Stable Release | [44726103946](https://github.com/szTheory/muhtari/actions/runs/44726103946) / [136253999201](https://github.com/szTheory/muhtari/actions/runs/44726103946/job/136253999201) | `a051a3b3e3da1464c92d1e8084465411cb1f228d` | `3686819bfea5a71e748df12aa65bf17ab87a9942` | `20261115.219.1` |

The stable Release parent source, immutable tag target, called ARM64 build and
candidate quality metric match in both cases. The [v0.18.0 tag](https://github.com/szTheory/muhtari/releases/tag/v0.18.0)
matches `ac4ee132449f82848da1db493c428f78d463d6cd` and the
[v0.18.1 tag](https://github.com/szTheory/muhtari/releases/tag/v0.18.1) matches
`a051a3b3e3da1464c92d1e8084465411cb1f228d`. The called job is part of the
parent attempt's jobs and uses the release target as its checkout ref.

## Job times and actual completion path

Times are elapsed seconds. Run start minus creation is the observable workflow
start delay at API precision. ARM start is relative to creation and includes
predecessor work and dispatch delay; it does not isolate runner queue time.
“Other” is job wall time minus the two named steps, including checkout, tool
setup, artifact uploads, cleanup and gaps. Each linked job exposes those step
timestamps and results.

| Run | Workflow start delay | ARM start | ARM job | Build, test, package | Quality observations and independent base | Other |
|---|---:|---:|---:|---:|---:|---:|
| 44606205865 | 0 | 10 | 2626 | 979 | 1596 | 51 |
| 44725660837 | 0 | 11 | 2583 | 981 | 1557 | 45 |
| 44726104022 | 0 | 9 | 2666 | 1010 | 1612 | 44 |
| 46058725308 | 0 | 10 | 2536 | 942 | 1551 | 43 |
| 44606205880 | 0 | 34 | 2547 | 967 | 1534 | 46 |
| 44726103946 | 0 | 29 | 2491 | 930 | 1518 | 43 |

| Run | ARM completes | RetroArch completes | CI required | Wasm32 ends | Publish ends | Latest install ends |
|---|---:|---:|---:|---:|---:|---:|
| 44606205865 | 2636 | 2675 | 2681 | 2910 | — | — |
| 44725660837 | 2594 | 2636 | 2642 | 2777 | — | — |
| 44726104022 | 2675 | 2711 | 2715 | 2905 | — | — |
| 46058725308 | 2546 | 2595 | 2600 | 2803 | — | — |
| 44606205880 | 2581 | 2613 | 2618 | 2759 | 3104 | 3113 |
| 44726103946 | 2520 | 2640 | 2646 | 2669 | 3053 | 3066 |

Windows ARM64 is the last native matrix leg in each run. It drives the path
through the build fan-in and RetroArch to `CI required`. Wasm32 depends on
the build and finishes later in all six runs. It is outside direct CI's
required verdict. Stable Release waits for the complete reusable CI and
independent release equality before publish. Equality finished at 1,694 s and
1,385 s respectively, before that CI branch. The Release paths therefore
continue from the ARM64 build through Wasm32, publication and latest-install.
See [CI dependencies](https://github.com/szTheory/muhtari/blob/a051a3b3e3da1464c92d1e8084465411cb1f228d/.github/workflows/ci.yml) and
[Release dependencies](https://github.com/szTheory/muhtari/blob/a051a3b3e3da1464c92d1e8084465411cb1f228d/.github/workflows/release.yml).

The [cancelled ancestor CI](https://github.com/szTheory/muhtari/actions/runs/44604618389)
on `96be772eb7b9bfa130c55e210599f30f530b852c` reported seven cancelled jobs.
Its ARM64 lane stopped after 682 s during the candidate build step and never
ran the independent-base step. Its aggregate failed. Keep it out of the
success cohort. The [latest dependency-update Release run](https://github.com/szTheory/muhtari/actions/runs/46058725406)
successfully resolved its release target in 17 s, with publish and latest-install
skipped. That run supplies no publishing latency. PRs have different event and
base semantics. For example, [PR #85 CI](https://github.com/szTheory/muhtari/actions/runs/44719377317)
reported head `2d2455a3bd002452295c72024abef5be59a546d5` and measured checked-out
merge `7b9b90146d7363bd7da936cadcaf0dd2e66991e8` against base
`cd7ce9e792b452647e0d438ee6d188ff778c4641`. It is outside both reference cohorts.

## Inside the Windows ARM64 steps

CTest totals and case durations below are reported seconds from the job log.
The independent base runs five original preset steps, with both CTest passes
serialized as required by the current Windows evidence path. These four large
cases belong to the base CI test pass. Release-consumer checks belong to the
separate base release-test pass.

| Run | Candidate CI tests | Base CI tests | Base release tests | Publisher controls | Digest controls | Lane equality controls | Quality controls |
|---|---:|---:|---:|---:|---:|---:|---:|
| 44606205865 | 926.41 | 1558.04 | 11.85 | 852.95 | 103.47 | 73.30 | 65.68 |
| 44725660837 | 907.33 | 1521.03 | 11.27 | 832.31 | 98.48 | 74.63 | 61.07 |
| 44726104022 | 938.76 | 1549.51 | 36.90 | 844.63 | 101.72 | 73.54 | 64.48 |
| 46058725308 | 876.35 | 1498.94 | 27.82 | 822.60 | 92.88 | 70.37 | 59.26 |
| 44606205880 | 918.03 | 1498.22 | 11.50 | 807.36 | 99.98 | 72.24 | 62.54 |
| 44726103946 | 866.33 | 1465.69 | 27.42 | 788.38 | 94.95 | 69.57 | 60.16 |

- Base CI testing accounts for about 96–98% of the independent-base step
  across the cohort. The preparation, independent checkout/configure/build,
  packaging, release tests and quality serialization are required under the
  current evidence contract. The combined remainder is about 31–62 s.
- Publisher controls alone take 788–853 s, about 54–55% of base CI test time.
  The script verifies separate failure and success paths for inventory and
  bundle identity, API and cleanup faults, publication, attestations and
  release installation. Its cases launch many subprocesses. The logs measure
  the CTest as a whole, so an individual assertion's or subprocess's cost
  remains unknown. Mandatory fault coverage is fixed. Harness overhead is a
  candidate for reduction once class-level timers show where it occurs and
  equivalent fault outcomes are demonstrated.
- Digest, lane-equality and quality controls are the next measured contributors.
  Their result and fault coverage is fixed. Repeated fixture/process overhead
  remains a hypothesis with no measured saving. CTest order or concurrency
  changes would alter the Windows contention isolation already used for the
  genuine base. The faster candidate CTest is a differently scheduled workload
  and supplies no equivalent serial-versus-parallel experiment.


The same cases in the candidate CTest runs took the following seconds. The
publisher case took longer under the candidate schedule in all six pairs,
while the candidate suite as a whole finished sooner. The difference is a
reason to test contention and per-case behavior alongside elapsed time if
scheduling changes are ever proposed.

| Run | Candidate publisher controls | Candidate digest controls | Candidate lane equality controls | Candidate quality controls |
|---|---:|---:|---:|---:|
| 44606205865 | 917.84 | 127.44 | 116.37 | 99.27 |
| 44725660837 | 899.37 | 129.19 | 116.88 | 102.44 |
| 44726104022 | 931.24 | 131.70 | 118.76 | 102.01 |
| 46058725308 | 868.77 | 127.05 | 117.66 | 100.26 |
| 44606205880 | 911.02 | 132.23 | 115.81 | 102.95 |
| 44726103946 | 858.28 | 125.50 | 112.61 | 98.54 |

## Comparison rule

For developer feedback, compare time from run creation to successful
`CI required` on completed full main CI runs. Reference median is **44m 22s**,
range **43m 20s–45m 15s** across four runs. The matched image `20261112.217.1` subset finished in 44m 41s and 45m 15s. Measure the ARM64 job and base CI
test as diagnostics. For stable publication, separately compare time from
release run creation to successful latest install. Reference median is
**51m 30s**, range **51m 06s–51m 53s**, from two exact-source stable releases.
Track equality, full reusable CI and publish completion to explain shifts.

A candidate reduction must repeatedly lower the relevant endpoint and the
attributed step on comparable completed runs against a matched baseline.
Group by trigger, runner image, toolchain, fixtures, inventories and scheduling;
compare repeated samples and the observed spread instead of treating a single
faster run as an effect. Retain cancellations and failures alongside successful
cohorts. An old image or an unmatched source can help prioritize profiling and
cannot establish an improvement.

## Evidence commands

- `gh run view RUN --json attempt,status,conclusion,headSha,url,jobs,createdAt,startedAt,updatedAt,event,workflowName`
  exited 0 for each run above and the excluded cancellation and non-publishing runs.
- `gh run download RUN --name quality-windows-arm64 --dir TEMP` exited 0 for
  each full sample. Compare metric SHAs and source URLs in both JSONs and
  `quality-base-sha.txt`. Read the environments and both inventories.
- `XDG_CACHE_HOME=TEMP/cache gh run view RUN --job JOB --log` exited 0 for all
  six ARM64 jobs after redirecting the cache to task-local scratch. Read image
  version, the four CTest blocks, named test results and total timestamps. The
  initial log reads could not write the default CLI cache and returned 1.
- `gh api repos/szTheory/muhtari/git/ref/tags/TAG` and `git rev-parse SOURCE:PATH` exited 0 for tag targets and candidate workflow, preset and inventory blobs.
- Timestamp, identity, stage-count and test-name checks on the downloaded
  inputs exited 0. No run was dispatched and no raw log was committed.
