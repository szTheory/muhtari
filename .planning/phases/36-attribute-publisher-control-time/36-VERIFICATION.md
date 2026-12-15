---
phase: 36-attribute-publisher-control-time
verified: 2026-12-15T01:58:59Z
status: passed
behavior_unverified: 0
---

# Phase 36 verification

| Requirement | Status | Evidence |
|---|---|---|
| PUBPROF-01 | SATISFIED | The focused baseline and instrumented harness produced identical verdict transcripts. A failing archive case cleared the stale profile, and the fixed clock kept the verdicts and marked timings unavailable. |
| PUBPROF-02 | SATISFIED | Both successful Windows ARM64 jobs bind the instrumented source and its real older base to the respective quality artifact. The old source has only whole-test time. |
| PUBPROF-03 | SATISFIED | Equivalent candidate harnesses agree on group ordering. The profile records environment, distinct scheduling and the observed variation with a future comparison method. |

[Source-bound measurements and commands](36-PROFILE.md)
