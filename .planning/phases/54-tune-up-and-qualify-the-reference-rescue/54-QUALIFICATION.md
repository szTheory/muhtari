# Reference qualification and maintenance decision

## Reference

The owner's local headerless payload is 32,768 bytes, SHA-1
`6df15e73494d0a498dd044753a27544214210b14` and SHA-256
`7a9d6f8b1c7e7c238bbf3db09dce047f36d78fa4299ffad3feb0b1b606c647e3`.
`wc -c`, `shasum` and a fresh Release build's `muhtari-run --probe`
exited 0. The probe selected hash metadata, a linear NTSC cartridge and
two ProLine ports, with no expansion devices or cartridge RAM or sound.

The official macOS arm64 ProSystem buildbot dylib identified itself as
`1.3e 8a88014` and had SHA-256
`607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
The ZIP SHA-256 was
`b3a2849c656444e8ca2c895994fb79377cb92b1135ca7efeee6af81301245499`.
`curl`, `unzip`, `shasum -a 256` and `file` exited 0.
[Official binary directory](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)

The disposable libretro frontend wrapped the payload in a 128-byte A78 v3
header with 32 KiB big-endian length, type 0, controller bytes 1 and 1,
NTSC and no save peripheral. It used empty system and save directories,
default core options, RetroPad on both ports, neutral P2 and console
inputs, and verified `retro_get_region() == 0`. It polled one schedule
from call 1 of `retro_run()`. ProSystem B fired the sideways gun when
flying left and therefore maps to the physical Left button (Muhtari
movie position `2`). The oracle reads the middle (aboard) and right
(rescued) HUD counters as specified in the
[Atari manual](https://atariage.com/manual_html_page.php?SoftwareID=2121).

| Inclusive calls | P1 input |
| --- | --- |
| 160–166 | Left button, to start |
| 320–520 | Up + Left direction |
| 521–619 | Left direction |
| 620–700 | Left direction + Left button |
| 701–745 | Left button |
| 950–1185 | Up + Right direction |
| 1186–1347 | Right direction |
| 1348–1700, omission only | Up |

All other calls are neutral. `python3 reference.py RUN 1700 10 SEGMENTS`
exited 0 twice per branch in fresh processes. `diff -qr` exited 0 for
each same-input pair of captures and `cmp` exited 0 across branches at
call 1340. The matched branches show one aboard at 790 and six aboard
by 950. Both reach the post office with six aboard. The action lands,
registers the first rescue at 1469 and finishes with five rescued and zero remaining aboard. The matched control holds altitude
and finishes with six aboard and none rescued. A finer RGB565 crop
scan at every call from 1340 through 1700 found one unchanged rescued
counter crop on the omission branch. The action crop changed at 1469,
1521, 1573, 1625 and 1677. The third HUD counter at the end reads 05.
ROM and capture bytes stayed local.

## Maintenance

`gh run view RUN --json createdAt,updatedAt,startedAt,headSha,conclusion,url,jobs`
exited 0 for the following baseline runs. Run queue rounded to zero
seconds and no job was cancelled in any of the four receipts.

| Exact-source run | Critical path and job timings |
| --- | --- |
| [v23.0 archive CI](https://github.com/szTheory/muhtari/actions/runs/49862544463) | Hygiene 2m09s, changes 13s, aggregate finished at +2m17s. |
| [v23.0 archive Release](https://github.com/szTheory/muhtari/actions/runs/49862544709) | Release Please 12s, release target 6s, evaluation finished at +43s. Package work skipped. |
| [v23.0 full main CI](https://github.com/szTheory/muhtari/actions/runs/49853714713) | Windows ARM64 31m45s and aggregate finished at +32m45s. Windows x64 took 20m13s and Wasm took 3m33s off the required aggregate path. |
| [Latest scheduled Nightly](https://github.com/szTheory/muhtari/actions/runs/49717229759) | Equality 31m24s, calibrated property 19m47s, report finished at +31m36s. |

The current docs and planning paths already skip redundant native work
when eligible. The full-run comparison continues to agree with the v23.0
cost decision. Preserve job limits, caches, workflow shape and coverage.
A fresh local candidate build and generated-doc checks are the cheap
preflight for this scope. Local `act` would duplicate these commands
without verifying the hosted Windows ARM64 or Release route.
