# Startup baseline and maintenance decision

## Startup

The macOS arm64 Release build used Muhtari source `32bce51f`.
`git diff 5df05367 HEAD -- src runner libretro include CMakeLists.txt`
showed no runtime changes from the earlier comparison. Fresh CMake
configure and build of `muhtari-run` exited 0.
`shasum -a 256` and `muhtari-run --probe` exited 0 and matched the
[published replay](../../../../docs/choplifter-rescue.md) for the 32 KiB
payload. The probe selected hash metadata, linear NTSC, two ProLine
ports and zero RAM or expansion sound and devices.

The public ZIP and extracted dylib matched both v24.0 SHA-256 pins.
`curl`, `unzip` and digest checks exited 0. The headless frontend
confirmed ProSystem `1.3e 8a88014`, NTSC and the default 16-bit video
option. It used an explicit A78 v3 linear header, RetroPad on each
port, empty system/save directories and B for physical Left. Both
routes used neutral P2 and console input and B/B difficulty, with
Muhtari fast boot and the reference's default boot.

`bash run.sh baseline` exited 0. Its two fresh processes per engine and
branch used 174 calls, dumped every call from 166 to 174, and compared
same-case images byte for byte with `diff -qr`. Neutral input held the
title screen through call 174 in both engines.

| Single tap on call 160 | ProSystem | Muhtari |
| --- | ---: | ---: |
| First playfield terrain | 168 | 170 |
| First helicopter and post office | 169 | 171 |

Muhtari shows a blank playfield at 168–169. At 170 the terrain and HUD
appear against the prior dark background. Both landmarks give a
two-call offset. The visual comparison does not establish that game
state, input polling or DMA align at that offset.

## Maintenance

`gh run view RUN --json createdAt,startedAt,headSha,conclusion,url,jobs`
exited 0. No jobs were cancelled in the receipts below.

| Run | Queue and critical path |
| --- | --- |
| [Latest main CI](https://github.com/szTheory/muhtari/actions/runs/49910980692) | Run queue 0s; hygiene started at +2s and took 97s, changes took 13s; required gate finished at +104s. |
| [Latest main Release](https://github.com/szTheory/muhtari/actions/runs/49910980831) | Run queue 0s; Release Please started at +14s and took 13s, release target took 4s and finished at +33s; package work skipped. |
| [Latest scheduled Nightly](https://github.com/szTheory/muhtari/actions/runs/49717229759) | Run queue 0s; equality took 31m24s, calibrated properties 19m47s; report finished at +31m36s. |
| [Latest full green main CI](https://github.com/szTheory/muhtari/actions/runs/49898859386) | Corrective Windows ARM64 took 44m02s, starting at +12s. The first attempt's Docker Hub 429 blocked Linux x64. The successful rerun began at +44m46s and reused green jobs; Linux x64 took 7m40s and the required gate finished at +54m01s from original creation. |

Use the existing docs-only path and local cheap checks. The full
cohort and isolated rerun agree with the previous publisher cost
decision. The registry failure and separate observed hosted runner
queues do not support dropping fault coverage or changing workflow
topology, caches or deadlines. CMake and the local runner exercise
the changed surface without a duplicate Docker preflight.
