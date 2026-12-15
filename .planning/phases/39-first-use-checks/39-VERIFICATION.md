---
phase: 39-first-use-checks
verified: 2026-12-15T06:00:00Z
status: passed
score: 3/3 must-haves verified
covered_files:
  - .planning/phases/39-first-use-checks/39-01-PLAN.md
  - .planning/phases/39-first-use-checks/39-01-SUMMARY.md
  - docs/embedding-quickstart.md
  - tests/cmake/archive_contents.cmake
  - tests/libretro/host.c
  - tests/release/tests.cmake
covered_digest: "v4:sha256:c8082880f35a319518c70c71fddd541914a77a3f61aac1a09b593f357c002949"
behavior_unverified: 0
---

# Phase 39: First-use checks Verification Report

**Goal:** Release and consumer checks catch the recorded first-use faults, and the quickstart gets matching source.
**Re-verification:** No

## Criteria

| # | Criterion | Status | Evidence |
|---|-----------|--------|----------|
| 1 | Release check fails on a differing zipped `.info`, passes on the real archive (CHECK-01) | VERIFIED | `archive_contents.cmake` hashes `info/muhtari_libretro.info` in the libretro zip against the build's and fails by name. `ctest --preset ci-release -R '^release\.archive_contents'` exit 0 (3 tests): the real-archive test passes, and the new `release.archive_contents.self_test.info` expects code 1 with the regex `info/muhtari_libretro.info differs from the build's` on a zip whose only fault is that file. The test is listed in `tests/inventory/ci.txt` and `wasm32.txt`. |
| 2 | Consumer test fails when the core stops logging its Atari 2600 refusal (CHECK-02) | VERIFIED | `tests/libretro/host.c` asserts the exact line `muhtari: content refused: unsupported: Atari 2600\n` for a 2600 image, with no pixel format set, and that the junk-bytes refusal does not mention it. `libretro/libretro.c:1289` is the logging site. `ctest --preset ci -R '^libretro\.host\.(xrgb8888\|rgb565)$'` exit 0. The SUMMARY records a red run (exit 8) with the log removed and green after restoring it. I did not repeat the mutation. |
| 3 | The quickstart gives matching example source on POSIX shell and PowerShell (DOCS-01) | VERIFIED | `docs/embedding-quickstart.md` has a new "Get the matching example source" step. It reads `Version:` from `library/lib/pkgconfig/muhtari.pc` (`cmake/muhtari.pc.in` sets it from `PROJECT_VERSION`), then clones `v$version` with `--depth 1` and copies the two files. Tags use the `vX.Y.Z` form (`git tag` shows v0.7.0 to v0.9.0). Both the sh block and the PowerShell block are present and consistent. Browsing links are noted as showing `main`. The `docs.budgets` tests pass (exit 0). |

## Other checks

- `git diff origin/main --name-only -- libretro host` is empty and `git status` is clean for both. Neither is modified.
- The changed files are `tests/cmake/archive_contents.cmake`, `tests/release/tests.cmake`, the inventories, `docs/testing.md`, `tests/libretro/host.c` and `docs/embedding-quickstart.md`. There are no stubs, debt markers or personal paths.
- `ctest --preset ci -R '^libretro\.host\.(xrgb8888|rgb565)$|^docs\.budgets'` ran 4 tests, all passed, exit 0.

## Not run

- The PowerShell block was reviewed only, not run. I found no error in it: `Select-String` with a capture group, `Matches[0].Groups[1].Value`, `New-Item` and `Copy-Item` with an array source are all valid.
- The release regex in the ctest command needs `--preset ci-release`. The `ci` preset excludes release tests by design.

## Gaps

None.
