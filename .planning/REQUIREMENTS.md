# Requirements: muhtari

**Defined:** 2026-12-14
**Core Value:** 7800 games behave as they do on the console, identically on every platform, from a small MIT-licensed C library that any host can embed.

## v15.0 Requirements

### Profile the publisher controls

- [x] **PUBPROF-01**: A maintainer can run a focused local preflight that checks timing output for setup and each existing `policy.publish.controls` fault group, and confirms that the same passing and failing conditions still reach their original verdicts.
- [x] **PUBPROF-02**: A maintainer can attribute hosted Windows ARM64 time to setup and individual fault groups from completed runs of the instrumented harness in normal CI. Record the built source, candidate or independent-base role, run and attempt, runner/toolchain and relevant cache conditions. Record whole-test timings for pre-instrumentation source with a clear note that its group timings are unavailable.
- [x] **PUBPROF-03**: A maintainer can compare a repeated hosted baseline with known differences in source and environment, distinguish queue time from execution time, and identify which group costs are consistent enough to evaluate against a defined metric.

### Decide and deliver

- [x] **PUBPROF-04**: A maintainer can verify a narrow speedup using repeated comparable hosted before/after measurements and evidence that the same faults still produce the expected rejections. When there is no qualifying speedup, record the measured limits and what would warrant revisiting the decision.
- [x] **PUBPROF-05**: A maintainer can reproduce the profiling method and decision from the maintainer guide and source-bound receipts. Evidence covers current and independent-base test inventories, source binding, every required publisher fault control, release equality, attestation and latest-install checks.
- [x] **PUBPROF-06**: A maintainer can verify green `main` and the normal Release evaluation on the delivered source, with publication checks when the release workflow selects a package target. Review queue time, critical path, job durations and cancellations in the delivery runs.

## Future Requirements

- Integrate the qualified finite gameplay replay once permission covers the exact shared fixture.
- Reconsider broader CI tuning if comparable measurements isolate a specific change and establish its effect on coverage, time and cost.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Workflow topology, parallelism, deadlines, caches, runner capacity or test membership changes | Scope is the existing publisher harness and its measured groups. |
| New manual hosted dispatch or owner-device work | Use normal CI delivery and a focused local preflight. Existing Phase 12/14 stops still apply. |
| Emulator behavior, public API, ABI, state format or package contract changes | Profiling serves maintainers and the three existing deliverables. |
| Fixture admission, replay integration or permission outreach | The exact shared fixture still requires permission. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| PUBPROF-01 | Phase 36 | Verified |
| PUBPROF-02 | Phase 36 | Verified |
| PUBPROF-03 | Phase 36 | Verified |
| PUBPROF-04 | Phase 37 | Verified |
| PUBPROF-05 | Phase 37 | Verified |
| PUBPROF-06 | Phase 37 | Verified |

Coverage is six requirements, all mapped.
