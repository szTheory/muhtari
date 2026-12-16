# SuperGame Motion qualification

**GO for the approved first-party SuperGame+RAM scene.** The owner
approved this fixture change on December 15. The pinned doublebuffer
demo's original [NO-GO](44-QUALIFICATION.md) still applies.

The [scene](../../../../tests/runner/supergame-motion.s) is MIT-licensed,
with the build tooling pinned to 7800basic 0.41 as in the first
qualification. The executable ROM is generated in disposable build
output. `cmake -DKEEP=… -P tests/diag/assemble.cmake` with the pinned
DASM, signer and header tool exited 0. `muhtari-run --probe ROM`, exit 0,
reported NTSC, 128 KiB SuperGame ROM, 16 KiB cartridge RAM, two ProLine
ports, no cartridge sound or attached devices, and A78 v4.

| Bytes | SHA-256 |
| --- | --- |
| Header and payload | `3ca708bbb9768e67ec8d00007845e16070fecfe16eaccae64f544f5f4301e773` |
| Payload | `10c7f3926e432424ce8f3af357c7aea9255f526bbd164f194ac0ccd7af27bf16` |

The scene keeps horizontal position at cartridge RAM address $4000.
P1 Right drives SWCHA bit 7 low and stores the destination in RAM.
The renderer reads that position during vertical blanking to place one
white square. The runner movie has 34 frames, fast boot, the payload
digest above, and neutral console/P2 inputs throughout. P1 holds Right
on frames 20–28 in the action branch. The omission branch is neutral.
The CI script generates the same rows.

The [published ProSystem macOS arm64 binary](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/prosystem_libretro.dylib.zip)
reported `1.3e 8a88014`. The downloaded archive and dylib SHA-256 were
identical to the hashes in the doublebuffer record. A disposable ctypes
frontend used the empty scratch directory for system and save files,
loaded the intact A78 into each fresh process and called `retro_run`
34 times. It checked that port 0, RetroPad device 1, index 0, ID 7
was polled on each call and returned the scheduled Right bit. It
inspected RGB565 rows without pitch padding. `python3 reference.py
right` and `python3 reference.py neutral` exited 0 twice each. `cmp`
exited 0 for each branch's repeats.

| Frame | Action square bounding x | Omission square bounding x |
| --- | --- | --- |
| 19 | 64–71 | 64–71 |
| 27 | 192–199 | 64–71 |
| 34 | 192–199 | 64–71 |

In ProSystem's 320 × 223 image each square covers y 71–78 and exactly
64 pixels. `muhtari-run --movie MOVIE --hash-frame 19 --hash-frame 27
--hash-frame 34 ROM` exited 0 twice per branch. Within the runner,
each branch reproduced its three hashes. Before input both branches
match. The action differs from omission at frames 27 and 34. The
runner hashes are pinned in the replay check. The evidence covers
this action in this fixture and profile.
