# Local sweep results

One run of the [local sweep](local-sweep.md) on 2026-12-17, core commit
[`4a78d456`](https://github.com/szTheory/muhtari/tree/4a78d456), tree clean, on macOS arm64. The input set was
909 `.a78` and `.bin` files. The counts below are not a compatibility claim, and pinned rows in the
[compatibility page](compatibility.md) stay not evaluated.

```text
local: 0 files unread (links or unreadable)
local: outside rows: 0 identified, 594 unlisted, 139 refused, 34 duplicate, 1 oversize, 0 empty
local: outside refused invalid-image: 30
local: outside refused unsupported-2600: 65
local: outside refused unsupported-device: 44
local: rungs loads=141 draws=135 changes=135 sound=127 responds=132
local: reason no-dma: 6
local: reason one-frame: 2
local: reason jammed: 1
local: 141 of 204 present, 132 pass, 9 fail, 63 absent, commit=4a78d4562ac8 tree=clean
```

## The nine failing rows

Compared with a released ProSystem core (`ProSystem 1.3e 8a88014`), same 600-call input script.

| First reason | Fault in Muhtari | Neither engine draws | Draws after frame 120 |
| --- | ---: | ---: | ---: |
| `no-dma` | 5 | 1 | 0 |
| `one-frame` | 0 | 0 | 2 |
| `jammed` | 1 | 0 | 0 |

## Known fault: High Score Cartridge without firmware

All six faults in Muhtari have one cause. A game that declares the High Score Cartridge, run without its
firmware file, sees the detection bytes of the built-in stub and calls routines that are not there. At least two
of the passing rows stay blank for the same reason. This is not yet corrected.

Until it is, turn the cartridge off: `--hsc off` in [`muhtari-run`](runner.md), or the core option High Score
Cartridge set to Off ([libretro](libretro.md)). High scores kept on that cartridge are then not saved. Supplying
your own `highscre.bin` provides the missing routines, but no firmware was held, so that was not tested.

## Refused files

| Code | Files | What it means here |
| --- | ---: | --- |
| `unsupported-2600` | 65 | 2600 images, out of scope |
| `unsupported-device` | 44 | each asks for the XM and a POKEY at $4000 together |
| `invalid-image` | 30 | headerless files that are not a whole 7800 image |

The 44 load with expansion Off (`--expansion off`, or the core option Expansion hardware). That was checked as
loading and running 120 frames only, and it leaves out the XM's RAM, POKEY and High Score Cartridge.

## Limits

- `boots@120`, the predicate of most rows, is weak, and a pass can hide a fault, as above.
- A rung is not evidence that a title is playable.
- The ladder runs on the fast boot and port 1 only.
- The outside counts are files, not titles.
- Zipped files were counted privately and not swept; 7z files were not opened.
- One run on one machine against one reference version. Sound was checked for presence only.
