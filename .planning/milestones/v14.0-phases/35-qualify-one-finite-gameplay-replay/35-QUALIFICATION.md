# BOMB MAN 7800 v1.0 TIA replay qualification

**Decision — No-go for a shared replay fixture.** The first P1 bomb placement
passed the independent omission control. Fixture reuse permission for the
exact tested bytes remains open. A maintainer can revisit this decision when
the permissions evidence below is available.

## Candidate and intended use

The candidate is `bombman7800-v1.0.a78`, the TIA-compatible Atari 7800
variant in the creator's v1.0 download (itch.io upload 20645663, published
2026-11-18, retrieved 2026-12-14). The release also includes a separate A78
whose header requests POKEY at `$0450`. The selected image used TIA
with no cartridge sound chip configured. [Creator release](https://loktar.itch.io/bombman7800)

| Measured file | SHA-256 |
|---|---|
| Creator ZIP | `dbd7b6f71ae9f35afbfae3160bb2c049153cc60d660fbbdb2d042cf9c920f236` |
| Selected A78 | `b84035c3528641dad2e57a0053d1bd837982828184f7af5fe9913f5890620133` |
| Headerless payload and packaged matching BIN | `4c7269b46a1b3c335c53a2657069ec385766d2ea3a40a5d8139379eee6adc295` |

`shasum -a 256`, `tail -c +129 A78 | cmp - BIN` and
`muhtari-run --probe A78` all exited 0. The probe identified an A78 v3
NTSC SuperGame cartridge with 128 KiB ROM, 16 KiB RAM, no declared
cartridge audio, save device or expansion, and two ProLine ports.
`muhtari-run --info` confirmed NTSC and expansion off for the run.
The whole A78 digest binds the tested header. The movie digest checks
the payload.

The intended future use is a pinned fixture for a shared maintainer
and CI regression replay. The creator's download page and the bundled
`README.txt` support emulator play. Neither supplies terms covering
the proposed fixture use. Public availability, including browser play,
establishes access. To reconsider, obtain a source-bound grant for the
exact payload and header covering the proposed
fixture distribution route, with attribution and CI handling compatible
with the repository's admission policy. A route that retains only a
pinned artifact in CI requires evidence for that specific route. Public
gameplay media would require its own applicable terms. The phase kept the
test bytes and captures in disposable local storage. [Asset policy](../../../../ASSET_POLICY.md#2-allowed-when-listed-in-testsromsmanifesttxt)

## Finite scenario

Start a fresh NTSC load with no BIOS file, restored state, persistent save
or expansion. Keep both ports configured for ProLine input and P2 neutral. In Muhtari
use `boot fast` and set both difficulty switches to B. In ProSystem
leave all console inputs neutral and use its fresh-load defaults.
The reference console switch bits were not probed. Frame numbers are
one-based emulator calls and apply within each host. Observe the title
at frame 80 in the reference, setup with one player, Normal bots, Foundry
and first to three wins after the first press, then the running round by
frame 245. Keep the default power-up settings.

| Frame calls, inclusive | P1 input |
|---|---|
| 90–94 | Left button, title to setup |
| 210–239 | Left button, start the match |
| 280 | Left button in the positive run, neutral in the omission run |
| 295–305 | Right direction, both runs |
| All other calls through 315 | Neutral |

A pass shows P1 begin in the upper-left playable tile, move right and
leave a bomb on that tile by frame 315 in the positive run. The omission
run has the same startup and rightward movement with an empty tile
at the corresponding observation. The tile and P1 movement distinguish
the event from autonomous bot action, title animation and passive progress.
The single-frame change is the only input difference.

For Muhtari, use the [version 1 movie format](../../../../docs/runner.md#movies).
The first line is `muhtari-movie 1`; then, in order, use `port1 proline`,
`port2 proline`, `region ntsc`, `boot fast` and `rom-sha256` followed
by the payload digest. Emit exactly 315 rows with a final newline and
no blank lines. Neutral is `|......|......|...BB|`; on held rows the
first field becomes `.....2` for the left button or `...R..` for
right. The first boot hand-off call is neutral. Invoke
`muhtari-run --info --frames 315 --movie MOVIE --hash-frame 315 --hash-audio A78`.
For local review, `--dump-frame N:FILE` captured 245, 279, 282 and 310.

## Independent evidence and control

The reference was the released arm64 macOS ProSystem libretro binary
reporting `1.3e 8a88014`, downloaded 2026-12-14. Archive SHA-256
`c0856bcd1dc75141f4dbd7dcfb5b2731b97e4818c1a8d61e99e50bfc78a11305`.
Dylib SHA-256
`607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
The nightly distribution URL is mutable. Require this digest for exact
binary repetition. An available later binary needs a fresh control.
[Libretro released binaries](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)

An offline Python `ctypes` frontend loaded the whole A78 via
`retro_load_game`, configured both ports as libretro joypads, and fed the
table to `retro_run` one call per frame. Both system and save directories
were empty. Core options used their defaults. The core reported NTSC.
On port 0, return 1 for joypad B (ID 0) at left-button frames or Right
(ID 7) at rightward frames. Return 0 for all other input samples, including
all port 1 samples. Save the video callback's RGB pixels after calls
245, 279, 280, 282, 290, 300, 310 and 315. No firmware bytes, external
host app or controller were used.

Each reference branch ran twice in a fresh process. The command
`python3 reference.py RUN --last 315 --press 90-94:0 --press 210-239:0 --press 295-305:7`
with `--press 280:0` in the positive branch and `--capture N` for
each listed frame exited 0. The matching `diff -qr` command for each
branch exited 0. Positive and omission matched at frame 279 by `cmp`.
At frame 315 the positive clip showed the bomb left of P1. The omission
clip showed the floor tile. The difference was confined to an 18 × 12
rectangle at (30, 56) in the 320-pixel-wide reference output.
The P1 sprite partially overlaps that rectangle. Visual inspection of
the enlarged crop identified the bomb and fuse on the vacated tile.
This proves the specified event on the reference profile. The creator's
general gameplay description alone would leave that result open.

Muhtari was built from the Phase 35 plan source `b9ee3c9` and run twice
per branch. Both branches showed the equivalent in-game event at the
frame 310 inspection. The repeated invocation output matched within each
branch. These frame and PCM hashes identify repeatability on this build.

| Run | Frame 315 SHA-256 | PCM SHA-256 |
|---|---|---|
| Positive | `820071b9d1757c327378e69e9166dea98f22c6d42455ec13f68a3ad9d8993171` | `ca290d2d0dc23681b4b33505e87d678f51684d96aca4b7899cd1afe8e4bb9f98` |
| Omission | `f32e649388e51e03908353e94178b6a8cf0c7f59bdd7584a95b9d3eace217286` | `94a0fddd4ce93d85b814bcf0696a93e0f7715f18085de25dba00a4cd22035026` |

## Revisit condition

Reopen when the exact asset has permission for a proposed repository or
CI fixture route that satisfies the asset policy. Recheck the profile
and omission result if the permitted bytes or independent reference
change. The observed match setup and event cover this finite script on
the named profiles. Bot behavior over a full match, other arenas, PAL,
POKEY, BIOS boot and hardware remain outside the result.
