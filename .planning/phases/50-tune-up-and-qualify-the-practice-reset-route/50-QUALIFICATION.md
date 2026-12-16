# SuperGame Motion route qualification

## Maintenance baseline

The v21.0 delivery CI completed in 46m45s. Windows ARM64 started 10s after
run creation and ran 43m13s, including about 26 minutes of independent-base
checks. Wasm started two seconds later and finished the run. No main jobs
were canceled. The archive's planning-only CI ran 2m23s, led by hygiene.
The corresponding Release evaluations passed without a publication target.
The first calibrated scheduled Nightly passed, with the property job in
19m47s under its 38-minute cap and the report after equality. No job was
canceled. Keep the existing required path, deadlines and fault checks.
The timing still identifies a cost center without isolating a redundant
operation. These are normal hosted receipts, with no manual dispatch.

[Delivery CI](https://github.com/szTheory/muhtari/actions/runs/49710990856) ·
[Delivery Release](https://github.com/szTheory/muhtari/actions/runs/49710990865) ·
[Archive CI](https://github.com/szTheory/muhtari/actions/runs/49718062347) ·
[Archive Release](https://github.com/szTheory/muhtari/actions/runs/49718062485) ·
[Nightly](https://github.com/szTheory/muhtari/actions/runs/49717229759)

## Fixture and loaded module

The pinned fixture build produced the MIT first-party SuperGame Motion A78,
SHA-256 `3ca708bbb9768e67ec8d00007845e16070fecfe16eaccae64f544f5f4301e773`.
The runner probe reported NTSC A78 v4, SuperGame, 131072 bytes of ROM and
16384 bytes of cartridge RAM, two ProLine controllers, and no cartridge
sound or attached devices. The test uses fast boot.

The current macOS arm64 libretro module published a single pointer-backed
descriptor covering CPU `$4000` with flags zero. The scratch host used the
existing contiguous descriptor resolver to read the position and captured
the XRGB8888 picture independently. Each picture was 320 × 242 with 64
nonblack pixels.

| Call | Input | Read at `$4000` | Nonblack bounds, inclusive |
| --- | --- | --- | --- |
| 19 | Neutral | 32 | (64,82)–(71,89) |
| 20 | P1 Right | 96 | (192,82)–(199,89) |
| 34 | Neutral after release | 96 | (192,82)–(199,89) |

This qualifies the current module's cartridge descriptor route for the
headless test host. The phase used reads only. The next phase exercises
writes and state callbacks. A frontend needs evidence for its own memory
route. See the prior [independent scene qualification](../../milestones/v19.0-phases/44-tune-up-and-supergame-gameplay-qualification/44-MOTION-QUALIFICATION.md).

## Local receipts

| Command or invocation | Exit |
| --- | --- |
| `cmake --preset ci -B <scratch>/native` and `cmake --build <scratch>/native --parallel 6` | 0 each |
| `ctest --test-dir <scratch>/native --output-on-failure -R '^(runner.supergame_motion_replay\|libretro.host.xrgb8888\|libretro.host.souper\|libretro.host.state)$'` | 0 |
| `muhtari-run --probe <generated-A78>` and `shasum -a 256 <generated-A78>` | 0 each |
| Scratch host derived from `tests/libretro/host.c`, built with `cc -std=c17 -Wall -Wextra -Werror` using the same host objects and libraries, then `motion-probe <built-module> motion_probe <generated-A78>` | 0 |
