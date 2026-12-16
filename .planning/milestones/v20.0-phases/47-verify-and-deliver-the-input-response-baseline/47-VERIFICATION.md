---
phase: 47-verify-and-deliver-the-input-response-baseline
status: passed
local_checks: passed
delivery: passed
---

# Phase 47 verification

| Observation | Action and repeat | Omission | Delayed submission |
| --- | --- | --- | --- |
| Owned diagnostic | Frame 3, tick 240561 | No pressed read | Frame 4, tick 357749 |
| SuperGame Motion | First moved output 20 | No movement | First moved output 21 |

The exact native and WASI runs of
`ctest --test-dir BUILD -V -R '^runner\.(input_response|supergame_motion_replay)$'`
exited 0 and agreed on all four branches. The native preset build and
`ctest --preset ci --test-dir BUILD --output-junit BUILD/junit.xml -j 4`
exited 0. The matching `check_junit.cmake` command with `-DEXCLUDE=release`
confirmed every expected native non-release test ran. The first inventory
invocation supplied the wrong option name, so it tried to require the
separately run package tests. The corrected command checked the original
JUnit receipt without rerunning the suite.

`cpack --config BUILD/CPackConfig.cmake -B BUILD -G ZIP` and
`ctest --preset ci-release --test-dir BUILD --output-junit BUILD/junit-release.xml`
exited 0. The package inventory check confirmed the expected release tests ran.

The test scripts reject the disposable omitted pressing, wrong tick, and
late movement controls. The generated [compatibility guide](../../../../docs/compatibility.md#input-response-baseline)
documents reproduction and evidence limits. Both effects occur on the
submission call. There is no evidence warranting a timing change or a
separately scoped timing investigation.

Main CI and Release evaluation passed on the merged tree.
[Hosted delivery and timing evidence](47-DELIVERY.md)

| Requirement | Plan | Status | Evidence |
| --- | --- | --- | --- |
| INPUTLAT-03 | 47-01 | Passed | Native and WASI repeat, neutral and delayed controls |
| INPUTLAT-04 | 47-01 | Passed | [Reproduction guide](../../../../docs/compatibility.md#input-response-baseline) and [merged tree receipts](47-DELIVERY.md) |
