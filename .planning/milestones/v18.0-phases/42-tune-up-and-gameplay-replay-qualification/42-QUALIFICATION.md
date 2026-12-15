# Smasteroids replay qualification

**Go for a build-only runner regression.** The exact pinned sample is eligible
under the existing fixture policy. Both emulators show the P1 projectile in
the positive run and an empty corresponding area in the omission run.

## Fixture and intended use

Use `built/smasteroids/smasteroids.bas.a78` from the existing
`built.smasteroids` fixture. The recipe uses the released 7800basic v0.41
Wasm archive (tag commit `03aebb85206f53046425c19a236f65ae80d9f498`),
its bundled assembler, and wasmtime 48.0.6. The archives are digest-pinned
in [pins.txt](../../../../pins.txt). The sample path is
`samples/smasteroids/smasteroids.bas`.
[Release](https://github.com/7800-devtools/7800basic/releases/tag/v0.41)

| File | SHA-256 |
| --- | --- |
| Generated A78 | `6a75c14fd8e759b64f1faf6c0449d15a6ac3e816aa53cb505fc81e24704d8aa0` |
| Generated payload | `ea064a0e2f00b0b2a0e45402277a2b8e812d413a19fa906d88b1af490536b717` |

A fresh CI-preset build of `muhtari-run`, `ctest -R '^built.smasteroids$'`
and `muhtari-run --probe A78` exited 0. The probe identified A78 v4,
48 KiB linear ROM, NTSC, two ProLine ports, no RAM or cartridge audio,
and no save device or expansion.

The sample sources have no stated license in the pinned package.
[Asset policy §3](../../../../ASSET_POLICY.md#3-built-in-ci-hashes-committed)
covers using the existing generated output locally and in CI. Keep the
sample and captures in disposable build output. Commit the movie description
and hashes. Shipment of the ROM or public captures requires applicable
permission. A hash or cartridge profile change requires requalification.

## Movie and independent observation

Use a fresh NTSC load with no firmware, saves or expansion. In Muhtari use
`boot fast`, two ProLine ports and both difficulty switches at B. In
ProSystem configure both ports as RetroPads with default switches and
empty system and save directories. Number calls from 1.

| Calls | Positive P1 | Omission P1 |
| --- | --- | --- |
| 1–19 | Neutral | Neutral |
| 20–28 | ProLine left fire (RetroPad B, ID 0) | Neutral |
| 29–30 | Neutral | Neutral |

P2 and console button inputs remain neutral. The movie uses version 1,
`port1 proline`, `port2 proline`, `region ntsc`, `boot fast` and the
payload digest in `rom-sha256`. Use `|......|......|...BB|` for neutral
and `|.....2|......|...BB|` for fire.

The [released ProSystem binary](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/prosystem_libretro.dylib.zip)
was arm64 macOS `1.3e 8a88014`. Downloaded archive SHA-256
`b0869b566b1487882a8e57e2929bec0ac4a117c5cc4af83414acefbe7f6f58a5`.
Dylib SHA-256 `607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.

An offline Python ctypes frontend called `retro_load_game` with the whole
A78 as memory, used `retro_run` once per row, and returned 1 from the input
callback only for port 0, device 1, index 0, ID 0 on the positive hold.
The video callback converted the negotiated format to RGB. Both branches
reported NTSC. Each branch ran twice in its own process with
`python3 reference.py BRANCH REPETITION`, exit 0. `cmp` found identical
captures across repeats of each branch and identical positive and omission
frames at calls 19 and 30.

At call 27 the projectile appears above the ship in the positive capture.
Visual comparison and pixel subtraction locate the only difference to an
8 × 5 rectangle at (168, 160) in the reference's 320 × 223 output. The
omission run has the same background in that rectangle with no projectile.
The 320 × 242 runner capture shows the same effect at (168, 171). Unrelated
scene differences between emulators do not enter the test.

Muhtari used `muhtari-run --info --movie MOVIE --hash-frame N --dump-frame N:PNG A78`
with hash and capture options for calls 19–30. It exited 0 twice per
branch, with byte-identical captures across repeats. These hashes bind
Muhtari's indexed frames to the independently observed event.

| Call | Positive | Omission |
| --- | --- | --- |
| 19 | `c09246048f61d72306530b39db615b40bbf054c37b41053863fa3bc8550953e9` | Same |
| 27 | `1ce588838a9e2cbda94639bfa51dbbedc87345416ada4aa90e65d40c1c2160e7` | `4bbe5e2a42c3372377f3ac7c62c1cb5a9f3a7d093a47453604da4e0f44b5aefe` |
| 30 | `237a3ae51a3525a9ae4c33922a71fcbaebb472a1e86d3d3b24864959c18604f6` | Same |

Reopen if the fixture, profile, movie or observed effect changes. This
scenario covers the named input and its visible effect. Other actions,
profiles, commercial titles and hardware need their own evidence.

## Delivery baseline

`gh run view ID --json jobs,status,conclusion` exited 0 for the following
source-specific observations on December 15.

- Main `0195f7fdeadc41449669cd79fac4a8f095329839` started CI jobs within
  11 seconds. Linux ARM64 and x64 finished in under six minutes and ASan
  took about 11 minutes. At intake macOS and Windows jobs were still active.
  The Release evaluation completed in 17 seconds with no release target.
  [CI](https://github.com/szTheory/muhtari/actions/runs/49633826233)
  [Release](https://github.com/szTheory/muhtari/actions/runs/49633826783)
- Prior main `86c6003a20cea88ed79220addfa74bdc7536d5c2` passed CI and
  Release evaluation. CI elapsed 99m23s, with macOS x64 starting 72m32s
  after creation and running 23m43s before dependent checks could finish.
  Windows ARM64 ran 45m22s, the longest individual job. Release evaluation
  finished in 16 seconds with no release target. The weakest dimension is
  feedback latency, specifically runner availability here and Windows
  ARM64 verification work in the matched historical cohort.
  [CI](https://github.com/szTheory/muhtari/actions/runs/49602603320)
  [Release](https://github.com/szTheory/muhtari/actions/runs/49602603482)
- Latest scheduled Nightly at review time was cancelled on `1c169e0`.
  Its prop job ran 9m15s before cancellation after two 390s CTest timeouts.
  Its successful report used the older advisory wiring, which could imply
  success despite that result. The newer `410e9d7` manual run passed
  with required prop in 18m53s. It supplies evidence only for that source
  and event. The prior scheduled run's Linux ARM64 benchmark failure
  remains in its own receipt. Preserve the current Nightly cap pending
  comparable scheduled results.
  [Schedule](https://github.com/szTheory/muhtari/actions/runs/49462878335)
  [Manual](https://github.com/szTheory/muhtari/actions/runs/49471579094)
  [Prior schedule](https://github.com/szTheory/muhtari/actions/runs/49212360257)

The planning-only push classifier already landed in `0195f7f` to avoid
competing heavy workflows at archive time. That source changes classifier
and test wiring, so its own run cannot measure the new light path.
The previous matched timing review and publisher controls profiling
support keeping the current coverage, workflow structure, caches and
timeouts. This phase makes no delivery-workflow adjustment.

The intake CI subsequently passed on the same source. The exact-source
audit exited 0. Required CI finished in 88m01s. macOS ARM64 started after
43m07s and macOS x64 after 50m18s. RetroArch ran for 39s after waiting
about 26 minutes beyond the last native build. No jobs were cancelled.
This adds a completed baseline for queue attribution.
[Baseline CI](https://github.com/szTheory/muhtari/actions/runs/49633826233)
