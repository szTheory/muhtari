---
phase: 39-first-use-checks
plan: 01
subsystem: testing
tags: [release-check, libretro, quickstart]
requires: []
provides:
  - Release check rejects a libretro ZIP whose .info differs from the build's
  - Host test guards the Atari 2600 refusal log
  - Quickstart fetches example source at the package's tag
affects: [release]
tech-stack:
  added: []
  patterns: []
key-files:
  created: []
  modified:
    - tests/cmake/archive_contents.cmake
    - tests/release/tests.cmake
    - tests/inventory/ci.txt
    - tests/inventory/wasm32.txt
    - tests/libretro/host.c
    - docs/testing.md
    - docs/embedding-quickstart.md
key-decisions:
  - The .info self test uses its own fixture root so only the .info differs
requirements-completed:
  - CHECK-01
  - CHECK-02
  - DOCS-01
coverage:
  - id: D1
    description: Zipped .info must match the build's, with a negative self test
    requirement: CHECK-01
    verification:
      - kind: integration
        ref: release.archive_contents and release.archive_contents.self_test.info
        status: pass
    human_judgment: false
  - id: D2
    description: Atari 2600 refusal logs the exact line and sets no pixel format
    requirement: CHECK-02
    verification:
      - kind: integration
        ref: libretro.host.xrgb8888 and libretro.host.rgb565
        status: pass
    human_judgment: false
  - id: D3
    description: Quickstart POSIX steps fetch matching source and build the example
    requirement: DOCS-01
    verification:
      - kind: other
        ref: one-time run of the documented sh blocks against the latest release, exit 0
        status: pass
    human_judgment: false
  - id: D4
    description: Quickstart PowerShell block, reviewed but not run
    requirement: DOCS-01
    verification:
      - kind: other
        ref: pwsh is not installed on this machine
        status: unknown
    human_judgment: false
actuals:
  tokens: 2458
  tasks: 3
  commits: 3
commits: 3
plan_head_before: 528dd9eaf0afc115e97aeecd3583e6bf0f3bb5c0
plan_head_after: 52d1e153adbd276ffaa1b4280bfb75d0d1ba1c82
duration: 6min
completed: 2026-12-15
status: complete
---

# Phase 39 Plan 01: First-use checks Summary

The release check now rejects a stale libretro `.info`, both host tests pin the Atari 2600 refusal log, and the
quickstart fetches example source at the downloaded package's tag.

## Task commits

1. Compare the zipped `.info` with the build's: `0ea0c67`
2. Assert the Atari 2600 refusal log: `836fab7`
3. Quickstart fetches matching source: `52d1e15`

## Verification

- Task 1: `cmake --preset ci`, build, `cpack --preset ci`, `ctest --preset ci-release -R '^release\.archive_contents'`
  exit 0 (3 tests). `docs/testing.md` is 40936 of 40960 bytes.
- Task 2 fault check: with the refusal format string in `libretro/libretro.c` changed to `content rejected`,
  `cmake --build --preset ci` then `ctest --preset ci -R '^libretro\.host\.(xrgb8888|rgb565)$'` exit 8 (both failed
  on the new assertion). After `git checkout -- libretro/libretro.c` and a rebuild, the same command exit 0.
- Task 3: the documented `sh` fetch block, CMake route and pkg-config block, run against release v0.18.1 on macOS
  arm64, exit 0; both printed `quickstart: one frame, 800 samples`. The PowerShell block was reviewed but not run.
- Docs, claims-wording and single-version-source tests: exit 0 (9 tests). The page holds no version literal.
- `cmake --workflow --preset ci`: first run exit 8, second run exit 0 (736 tests and 9 release tests).

## Issues encountered

The first full workflow run timed out in `input.lightgun`, `fuzz.regress.run` and `prop.instances_isolated`. The
host load average was about 70 on 18 cores, from other projects' builds. Run alone with `-j1`, the three passed
in 1.16 s, 2.97 s and 8.59 s against limits of 6 s, 14 s and 39 s. No limit or test was changed; the full workflow
rerun passed. Contention is the inferred cause.

## Deviations from Plan

None.

## Self-Check: PASSED

The seven modified files exist and the three task commits are ancestors of HEAD.
