# Publisher control profile

## Local preflight

In a fresh physical temporary directory on macOS ARM64, run the two harnesses
with separate work directories:

```sh
git show a9ff941197a260d76e0eaa16ab041d231679804c:tests/policy/publish.cmake > "$scratch/base.cmake"
cmake "-DROOT=$PWD" "-DWORK=$scratch/baseline" -P "$scratch/base.cmake" > "$scratch/base.log" 2>&1
cmake "-DROOT=$PWD" "-DWORK=$scratch/candidate" -P tests/policy/publish.cmake > "$scratch/candidate.log" 2>&1
diff -u "$scratch/base.log" "$scratch/candidate.log"
cat "$scratch/candidate/profile-ms.txt"
```

Both CMake calls and the verdict-transcript diff exited 0 using CMake 4.4.3.
The ten regular groups appeared exactly once in execution order with integer
millisecond durations. Their local sum was 73.094 s. The optional real SDK
archive checks ran only when a production ZIP was explicitly supplied.
The baseline command first failed its existing physical path check under the
macOS `/tmp` alias. Repeating from `/private/tmp` qualified the preflight.

A second invocation started with a stale profile and passed
`-DPRODUCTION_ARCHIVE` naming an absent file and `-DEXPECTED_SHA=fixture-sha`.
It exited 1 at the existing missing-archive assertion and left no completed
profile. This exercises both the original rejection and stale profile removal.

### Native workflow and observation controls

The default parallel `cmake --workflow --preset ci` built successfully and
ran the complete selection. It exited 8 after `fuzz.regress.run` and
`prop.instances_isolated` exceeded their deadlines; the publisher controls
passed. CTest's timeout cleanup also reported that the sandbox denied
`/bin/ps`. The serial focused rerun passed both tests and their fixture
dependencies (exit 0), consistent with the earlier scheduling finding in
[LESSONS](../../../LESSONS.md).

On the instrumentation commit, `ctest --preset ci --parallel 1` exited 0
(453.14 s). `cmake --build --preset ci --target package` and
`ctest --preset ci-release --parallel 1` exited 0. The existing
`quality_evidence.cmake` against that build and its complete JUnit reports
exited 0. It printed the checked-out SHA, candidate role, 83.6843 s CTest
duration and all ten groups. Their sum was 83.660 s. The same collector with
the group receipt temporarily absent retained 83.6843 s and reported the
groups as unavailable (exit 0). A separate publisher invocation with
`SOURCE_DATE_EPOCH=100` kept the original verdict transcript and marked all
ten group timings unavailable (exit 0).

The instrumentation commit is `8f474e328b0f59ade1f9bf5e1ed9006b2efa2b1a`.
The pull request's head and merge tree agreed on the fixture, publisher,
quality collector, relevant workflow, presets and inventory.

## Windows ARM64 baseline

The two job profiles below are from first attempts for PR #95. Use the job
logs and `quality-windows-arm64` artifacts, as described in the
[maintainer guide](../../../../docs/maintaining.md#measuring-windows-arm64-feedback).
`gh run view`, the completed-job log download and `gh run download` exited 0.
The reported role and source match each artifact's test observations and the
trusted base receipt. CTest names matched between candidate and base and across
the two jobs for all 736 normal and eight release cases. All four streams
passed on each job. The standard native case excludes the separately exercised
real SDK archive group on Linux.

| Run and job | Role | Built source | CTest elapsed (s) |
|---|---|---|---:|
| [Direct CI](https://github.com/szTheory/muhtari/actions/runs/49436114878/job/152173459586) | Candidate, PR merge checkout | `d70c19c8bb669046b6433ff5fcb09ed4dfbc18a9` | 949.152 |
| [Direct CI](https://github.com/szTheory/muhtari/actions/runs/49436114878/job/152173459586) | Independent base, serial | `a9ff941197a260d76e0eaa16ab041d231679804c` | 858.756 |
| [Release rehearsal CI](https://github.com/szTheory/muhtari/actions/runs/49436114835/job/152173536244) | Candidate, explicit PR head checkout | `bf0eeb436e175ff36719c294788fb4d87daffd1e` | 906.006 |
| [Release rehearsal CI](https://github.com/szTheory/muhtari/actions/runs/49436114835/job/152173536244) | Independent base, serial | `a9ff941197a260d76e0eaa16ab041d231679804c` | 796.083 |

The candidate PR head and synthetic merge checkout agree on publisher
fixture, publisher shell script, quality producer, bundle code, native
inventory, CI workflow, presets and pins. Direct CI and reusable CI share
`ci-msvc`, the `windows-11-arm` label and the actual
`windows-11-vs2026-arm64` image `20261207.238.1`, CMake 4.5.1 and
MSVC 19.52.37029.0. Their quality environments agree, including both
fixture signatures. The workflows fetch pins on new runner workspaces,
with no shared Actions cache for these builds. The independent-base
worktree receives the candidate's pins directory, which includes the
Wasmtime compilation cache populated during candidate work. Keep the
candidate and serial base as distinct cohorts. The reusable invocation and
different unique runner instances limit precision even under equal image
and tool settings.

| Group | Direct CI candidate (s) | Rehearsal candidate (s) |
|---|---:|---:|
| Setup | 0.182 | 0.142 |
| Missing portable ZIP | 3.753 | 3.682 |
| Valid preparation | 19.358 | 18.005 |
| Strict notice rejection | 0.160 | 0.142 |
| Malformed inputs | 32.948 | 30.684 |
| Rehearsal lifecycle | 605.968 | 582.097 |
| Attestation and version checks | 276.134 | 261.128 |
| Workflow lookups and permissions | 2.678 | 2.561 |
| Stable target | 7.904 | 7.516 |
| Dispatch gates | <0.001 | <0.001 |
| Profile sum | 949.085 | 905.957 |
| CTest whole test | 949.152 | 906.006 |

Both pre-instrumentation base builds reported groups unavailable. The
candidate group sum trails CTest by 67 and 49 milliseconds, respectively.
The top two groups account for 92.9% and 93.1% of the candidate test.
The whole-test candidate spread was 43.146 s. The larger groups differ by
23.871 s for rehearsal and 15.006 s for attestation. Base whole-test
variation was 62.673 s on the same revision. This is a repeatable ordering
and a scale estimate from two samples, with limited precision on individual
costs and no causal before/after comparison.

Workflow creation and start timestamps were equal at one-second precision
for both runs. ARM64 started 9 s after creation for direct CI and 19 s
after creation for reusable CI. Those delays include predecessor and dispatch
time. The ARM64 jobs took 2,666 and 2,533 s. The candidate build/test/package
steps took 1,022 and 977 s, and the quality/independent-base steps took
1,599 and 1,517 s. The serial base normal CTest time was 1,544.49 and
1,464.55 s. Comparing candidate and serial-base results as if they used the
same scheduling would confound any performance claim.

A speedup evaluation should repeat the same role on each side, align image,
compiler, pins, fixtures and scheduling, and examine both the targeted
group and the CTest whole-test time. Require the after range to fall below
the before range for whole-test time and confirm the changed group's cost
actually fell. Review the downstream CI path and unchanged fault verdicts
before attributing any user-visible improvement.

### Workflow completion

Both PR runs completed successfully and the existing required CI audit
`cmake -DINPUT=RUN_JSON -DEXPECTED_SHA=FULL_PR_HEAD -P tools/check_ci_run.cmake`
exited 0. There were no failures or cancellations in either run.

In direct CI, Windows ARM64 was the last native build at 2,675 s after
creation. RetroArch started at 2,967 s, completed in 41 s, and the required
gate finished at 3,013 s. Wasm32 completed before that gate. The long gap
after native fan-in was outside the test measurement.

In the Release run, independent equality took 1,387 s and finished first.
The called Windows ARM64 build finished at 2,552 s. Wasm32 finished at
2,712 s and the existing rehearsal then ran in 404 s. The macOS installer
waited 486 s after rehearsal completion and ran for 7 s. Cleanup passed
at 3,624 s after run creation. These runner waits varied across jobs, while
the publisher runtime persisted. The observations support profiling the
harness and keeping the current workflow structure and deadlines.

## Additional delivery observations

The [instrumentation push to main](https://github.com/szTheory/muhtari/actions/runs/49445026165/job/152203962310)
on `230caded85c5610e6030988da8d87351b5bb50b7` used the same image,
CMake, compiler and fixture identities as the two baseline samples. It ran
in `southcentralus`; both PR samples reported `northcentralus`.
Its candidate took 628.590 s, with 401.137 s in rehearsal lifecycle and
182.239 s in attestation (92.8% together). The same pre-instrumentation
serial base also ran faster, at 565.254 s, with unavailable group data.
The 37 ms residual between group sum and CTest corroborates the profile.
Keep this push/region observation outside the two-PR variation range.
It confirms the group ordering and shows that large elapsed changes occur
without a harness speedup. The data do not determine which host condition
caused the difference.

The [Phase 37 PR build](https://github.com/szTheory/muhtari/actions/runs/49445263091/job/152204719595)
used the same image and tools in `westus3`. The candidate PR merge checkout
`f2ef42c4fbafe9fef36a6c104e8a49fce2d52528` took 940.781 s.
The instrumented serial base `230caded85c5610e6030988da8d87351b5bb50b7`
took 857.921 s. Both roles produced all groups and the same native CTest
inventory as Phase 36. Rehearsal lifecycle and attestation accounted for
872.864 s (92.8%) for the candidate and 805.495 s (93.9%) for the serial
base. This repeat supplies group observations for the serial base. The
measurements support the same decision to retain the current harness.

The [delivered main build](https://github.com/szTheory/muhtari/actions/runs/49452054573/job/152227742746)
used that image and toolchain in `canadacentral`. The published candidate
`3dffeff345b3d20ac5685891a3959eaf96db1ddb` took 849.538 s with 787.231 s
in the two leading groups (92.7%). The same instrumented serial base took
773.033 s with 726.769 s in those groups (94.0%). Both roles retained the
complete native and release selections.
