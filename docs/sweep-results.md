# Local sweep results

Three runs of the [local sweep](local-sweep.md) on 2026-12-17 and 2026-12-18, on macOS arm64, over the same 909
`.a78` and `.bin` files: one before and one after a correction the first run led to, and a third on the shipped
XM loader. The commit ids are from the development branch, before it was squashed onto `main`. The counts are not a
compatibility claim, and pinned rows in the [compatibility page](compatibility.md) stay not evaluated.

## 2026-12-18

A rerun on the shipped XM loader. Core commit `81a3a1476896`, tree clean. 141 of the 204 pinned titles were held:
138 pass and 3 fail.

```text
local: 0 files unread (links or unreadable)
local: outside rows: 0 identified, 638 unlisted, 95 refused, 34 duplicate, 1 oversize, 0 empty
local: outside refused invalid-image: 30
local: outside refused unsupported-2600: 65
local: rungs loads=141 draws=140 changes=140 sound=133 responds=138
local: reason no-dma: 1
local: reason one-frame: 2
local: 141 of 204 present, 138 pass, 3 fail, 63 absent, commit=81a3a1476896 tree=clean
```

**Player-visible change:** the 44 files that previously refused as `unsupported-device` now load with expansion
on, as one active cartridge POKEY at $4000, and no longer need expansion Off. They are counted among the outside
files, not the pinned titles, and the pinned-row counts are the same as in the earlier runs. The limits are
unchanged: `boots@120` is weak, a rung is not evidence that a title is playable, the ladder runs on the fast boot
and port 1 only, the outside counts are files rather than titles, and one machine and one reference version were
used.

**What changes for a player:** without the High Score Cartridge's `highscre.bin` firmware, the held titles that
stayed blank or jammed for lack of it now draw: six rows that failed, and two that passed while staying blank
with input. Some can show wrong high scores. Other games that call the cartridge's routines were not checked. Three more held titles behave differently with no
input and play with it; whether the stand-in affects them was not established.

## After the correction

Core commit `28e100cc`, tree clean. 141 of the 204 pinned titles were held: 138 pass and 3 fail.

```text
local: 0 files unread (links or unreadable)
local: outside rows: 0 identified, 594 unlisted, 139 refused, 34 duplicate, 1 oversize, 0 empty
local: outside refused invalid-image: 30
local: outside refused unsupported-2600: 65
local: outside refused unsupported-device: 44
local: rungs loads=141 draws=140 changes=140 sound=133 responds=138
local: reason no-dma: 1
local: reason one-frame: 2
local: 141 of 204 present, 138 pass, 3 fail, 63 absent, commit=28e100cc1fd5 tree=clean
```

| Still failing | Titles | Against the released ProSystem core |
| --- | ---: | --- |
| `no-dma` | 1 | it does not draw this one either |
| `one-frame` | 2 | both draw only after frame 120, past what the check looks at |

The table's dispositions follow the run's `stage` column: the two `one-frame` rows reach `draws` in the 600-frame
ladder while their 120-frame predicate window does not, and the `no-dma` row does not reach `draws` at all,
matching the released reference.

## Before the correction

Core commit `4a78d456`, tree clean: 132 pass and 9 fail.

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

| First reason | Fault in Muhtari | Neither engine draws | Draws after frame 120 |
| --- | ---: | ---: | ---: |
| `no-dma` | 5 | 1 | 0 |
| `one-frame` | 0 | 0 | 2 |
| `jammed` | 1 | 0 | 0 |

The comparison used `ProSystem 1.3e 8a88014` and the sweep's 600-call input script.

## Later changes

Two later changes do not re-run the sweep below. The current sweep opens `.zip` archives read-only, extracts each
regular-file member under the ignored build tree, judges it by the same identification, row and ladder path as a
loose file, and counts members on their own lines apart from the loose files. `.7z` files are still not opened.
The predicate now also requires at least one frame that is not a single colour, so a title that changes frames
without drawing is reported as `no-draw` instead of a pass; a later run can only lower a pass count, never raise
one. The historical counts above stand for the predicate and file set they were taken with, and each disposition
still follows its run's `stage` column.

## The High Score Cartridge correction

Without firmware, the core supplies a stand-in with the cartridge's detection bytes. Games that found them
called routines that were not there. Each of the seven entry points now just returns. That return is
Muhtari's own behaviour, not documented hardware or the firmware's: no routine does any work, so some games
show wrong high scores. `--hsc off` in [`muhtari-run`](runner.md), or the core option High Score Cartridge
set to Off ([libretro](libretro.md)), avoids that, and high scores kept on the cartridge are then not saved.
No firmware was held, so running with `highscre.bin` was not tested.

## Refused files

The same in both runs.

| Code | Files | What it means here |
| --- | ---: | --- |
| `unsupported-2600` | 65 | 2600 images, out of scope |
| `unsupported-device` | 44 | each asks for the XM and a POKEY at $4000 together |
| `invalid-image` | 30 | headerless files that are not a whole 7800 image |

The 44 load with expansion Off (`--expansion off`, or the core option Expansion hardware). That was checked as
loading and running 120 frames only, and it leaves out the XM's RAM, POKEY and High Score Cartridge.

## Limits

- `boots@120`, the predicate of most rows, is weak, and a pass can hide a fault, as this one did.
- A rung is not evidence that a title is playable.
- The ladder runs on the fast boot and port 1 only.
- The outside counts are files, not titles.
- The historical runs above did not sweep zipped files; the current sweep does, and 7z files remain unopened.
- One machine and one reference version. Sound was checked for presence only.
