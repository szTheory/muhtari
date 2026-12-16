---
phase: 45-automate-and-deliver-the-qualified-supergame-replay
status: passed
score: 3/3
delivery: passed
---

# Phase 45 local verification

- `cmake --workflow --preset ci` exited 0, including native tests,
  packaging, and release archive checks. The native JUnit inventory
  check exited 0.
- Fresh `cmake --preset wasm32 -B BUILD`, built with the local WASI
  SDK 28 Clang and its LLVM archive tools, and
  `ctest --test-dir BUILD -R '^runner\.supergame_motion_replay$'`
  exited 0. The initial local configure used the macOS archive tool
  and produced missing WASI symbols. Starting a fresh build with
  explicit LLVM archive tools corrected the local setup.
- The positive branch failed with the expected frame-hash diagnostic
  when its Right rows were replaced by neutral rows. A one-digit A78
  digest mutation exited 1 with SHA-256 drift. The existing manifest
  rebuild and its fault control still passed. The generated
  compatibility page passed freshness and document budget checks.

Checked both inventories, the fixture dependency, the exact generated
A78 and the movie's payload binding. The generated source and test
expectations match the independent action and omission observation.
Main CI passed all required checks and WASI. Release evaluation passed
on the same merge source. [Hosted delivery](45-DELIVERY.md)

A disposable A78 rebuilt without cartridge RAM had the same payload
hash and a probe reporting 0 bytes of RAM. The replay on that A78
exited 1 with the action frame-hash diagnostic. This exercises a
distinct board-profile fault with the same game code.
