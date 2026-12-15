---
phase: 43-automate-the-qualified-gameplay-replay
status: passed
score: 3/3
---

# Phase 43 verification

The implementation and documentation passed local verification. Main CI
and Release evaluation passed on the exact merged source.
[Hosted delivery](43-DELIVERY.md)

| Check | Evidence |
| --- | --- |
| GAME-03 replay and omission | The CI preset registers `runner.smasteroids_replay` with `built_smasteroids`. Both movies passed. A scratch mutation replacing the positive fire rows with neutral exited 1 with the omission digest in the positive assertion. |
| Movie and scope | Inputs and hashes match the [qualification](../42-tune-up-and-gameplay-replay-qualification/42-QUALIFICATION.md). The generated [compatibility evidence](../../../../docs/compatibility.md#gameplay-replay) names the exact generated sample, profile, finite workload and corroborated action. |
| Review corrections | Both branches passed a temporary wrapper converting the real runner output to CRLF. The freshness check and stale-page control passed after moving the copy into its generator. The CRLF mock is local evidence. Native Windows execution is covered by hosted CI. |

The first run of `cmake --workflow --preset ci` exited 8 on
`policy.compat_doc_fresh` because the initial compatibility edit bypassed
the generator. The corrections retained the existing checks.

The corrected snapshot passed `cmake --workflow --preset ci` and
`cmake -DJUNIT=build/ci/junit.xml -DINVENTORY=tests/inventory/ci.txt -DEXCLUDE=release -P tests/cmake/check_junit.cmake`,
both exit 0. The replay also passed under the existing local Wasm runner
with wasmtime. The hosted Wasm lane builds its own exact-source runner.
