---
phase: 39-first-use-checks
depth: standard
files_reviewed: 7
files_reviewed_list:
  - docs/embedding-quickstart.md
  - docs/testing.md
  - tests/cmake/archive_contents.cmake
  - tests/inventory/ci.txt
  - tests/inventory/wasm32.txt
  - tests/libretro/host.c
  - tests/release/tests.cmake
findings:
  critical: 0
  warning: 0
  info: 2
  total: 2
status: clean
---

# Phase 39: Code Review Report

Range reviewed: `528dd9e..HEAD` over tests, `docs/embedding-quickstart.md`, `docs/testing.md`.

## Summary

No blockers or warnings. Checks made:

- **Info fixture** (`tests/release/tests.cmake:42-66`): the zip holds LICENSE, the notices, the core and `info/`, so the member and notice checks (`archive_contents.cmake:56-65`) pass. The first failure is the `.info` comparison (`archive_contents.cmake:66-74`). `expect_fail.cmake` pins exit 1 plus the unique message, so the test cannot pass for another reason.
- **Real test**: the build's `.info` is at `${PROJECT_BINARY_DIR}/libretro/muhtari_libretro.info`, which is where `libretro/CMakeLists.txt:92-93` configures it.
- **Inventories**: the new name sorts correctly in `ci.txt` and `wasm32.txt` (`ci.txt:611`, `wasm32.txt:574`).
- **Libretro host**: the 2600 refusal check (`tests/libretro/host.c:683-688`) matches the format string at `libretro/libretro.c:1289`. The log buffer is reset before each load, so a stale line cannot satisfy it.
- **Quickstart**: the tag `v<version>` matches the existing tag scheme and the `muhtari.pc` `Version:` field.

## Info

### IN-01: Windows step relies on a version-less `.pc` line format

**File:** `docs/embedding-quickstart.md:~55`
**Issue:** `$line.Matches[0]` throws a null-index error if the `Version:` line is missing, for example from a wrong extraction root. The message does not point back to the extraction layout.
**Fix:** Optional. Add a one-line note that the `library` directory must contain `lib/pkgconfig/muhtari.pc`.

### IN-02: Fixture checks only the zip-versus-build mismatch

**File:** `tests/release/tests.cmake:42-66`
**Issue:** There is no fixture for a missing `.info` in the build directory. `file(SHA256)` would fail with a CMake error that does not name the cause. This is an unlikely fault, because the build always configures the file.
**Fix:** None needed.
