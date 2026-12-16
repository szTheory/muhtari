# Local practice reset checks

The native test loads the module via libretro callbacks. The image identity
check covers the header and payload before it starts the session. The
different first-party A78 is refused before any video or map callback.
Both accepted sessions observe the position byte and all pixels of the
rendered square independently.

P1 Right latches 96. Neutral runs without a write leave the square at 96.
One write of 32 moves it to the start position and the next neutral call
keeps it there. Restoring the captured original byte moves it back. Loading
the 32 state from 96 and the 96 state from 32 reproduces each position without
a host write. The two sessions use fresh content and bounded input.

## Receipts

All scratch work is outside the checkout. `BUILD` is the disposable native
build directory. Local checks have no hosted run URL.

| Command | Exit |
| --- | --- |
| `cmake --preset ci -B BUILD` and `cmake --build BUILD --parallel 6` | 0 each |
| `cmake -DROOT="$PWD" -P tests/cmake/budgets.cmake` | 0 |
| `ctest --test-dir BUILD --output-on-failure -R '^(libretro.host.(practice_reset\|souper\|state)\|runner.supergame_motion_replay)$'` | 0 |
| `cpack --config BUILD/CPackConfig.cmake -B BUILD -G ZIP` | 0 |

Each scratch control was compiled with `cc -std=c17 -Wall -Wextra -Werror`
and the existing host objects and libraries. The executable was invoked as
`CONTROL <built-module> practice_reset <generated-A78> <different-A78>`.
Omitting the host write and skipping the left-state load both exited 1
and failed the independent pixel assertion. Marking the selected descriptor
read-only exited 1 and reached the writable cartridge-RAM diagnostic.
Invoking the built host with the different A78 in both slots exited 1 at
the positive slot's identity assertion. The passing CTest invocation proves
the positive slot and the different-image refusal work together.

The first all-label CTest attempt used a long path through macOS `/tmp`.
`policy.publish.controls` rejected the lexical work path during physical
containment validation, and CMake wrapped the expected `differs from`
diagnostic across two lines in `title.pin.order.self_test`. The task-owned
CTest process was stopped after those failures (exit 143). A fresh build
under a short physical `/private/tmp` directory passed a focused run of
both controls and the new practice-reset case (exit 0). The source and
test limits were identical for both attempts.

The complete native and package checks then passed from the short physical
build directory.

| Command | Exit |
| --- | --- |
| `ctest --preset ci --test-dir BUILD -j 4 --output-junit NATIVE_XML` | 0 |
| `cmake -DJUNIT=NATIVE_XML -DINVENTORY=tests/inventory/ci.txt -DEXCLUDE=release -P tests/cmake/check_junit.cmake` | 0 |
| `cpack --config BUILD/CPackConfig.cmake -B BUILD -G ZIP` | 0 |
| `ctest --preset ci-release --test-dir BUILD --output-junit RELEASE_XML` | 0 |
| `cmake -DJUNIT=RELEASE_XML -DINVENTORY=tests/inventory/ci.txt -DLABELS=release -P tests/cmake/check_junit.cmake` | 0 |

Independent review found the reproduction needed the exact image digest
and recipe source links. The libretro guide now publishes the digest and
links both first-party source files. It scopes the result to the test host.
