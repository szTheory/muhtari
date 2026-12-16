---
phase: "49"
status: passed
local_checks: passed
delivery: pending
---

# Phase 49 pre-merge verification

The runner was built with `cmake --preset ci -B BUILD` and
`cmake --build BUILD --parallel 4 --target muhtari-run` on arm64 macOS.
`python3 replay.py branches` exited 0. The two fresh processes per
branch agreed on captured hashes and whole-run audio. Both branches
matched at call 279. Inspected frame 310 showed P1 right of the
starting tile, which held a bomb in the action run and was empty in
the omission run. Full-run call-315 frame and PCM digests match the
[Phase 35 observations](../../milestones/v14.0-phases/35-qualify-one-finite-gameplay-replay/35-QUALIFICATION.md).

`python3 replay.py continuation` exited 0. Each branch saved at call 280
and resumed in a new process with movie rows 281–315. Resumed calls 1–35
matched uninterrupted calls 281–315 on every frame hash. Both ending
state hashes matched the corresponding uninterrupted run. The action
and omission ended with distinct frames and states, which exercises the
branch comparison.

The [public recipe](../../../docs/bomb-man-replay.md) was extracted
verbatim and run with `sh` in a clean scratch directory against the
pinned local image. Both final-hash comparisons exited 0.
`ctest --test-dir BUILD -R '^policy\.compat_doc' --output-on-failure`
exited 0 for freshness and its fault controls. The hosted acceptance
gate is recorded after merge.
