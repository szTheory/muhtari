# Local sweep results

The first three runs of the [local sweep](local-sweep.md) on 2026-12-17 and 2026-12-18, on macOS arm64, over the same 909
`.a78` and `.bin` files: one before and one after a correction the first run led to, and a third on the shipped
XM loader. A fourth, on 2026-12-19, judged a wider collection in place. The first three commit ids are from the
development branch, before it was squashed onto `main`; the fourth is a `main` commit. A fifth, on 2026-12-24, used
the published runner. The counts are not a compatibility claim, and pinned rows in the
[compatibility page](compatibility.md) stay not evaluated. What they are used for is in
[Why the core is not marked experimental](#why-the-core-is-not-marked-experimental).

## Why the core is not marked experimental

RetroArch's Core Downloader hides experimental cores by default. The libretro core's mark is off on boot evidence
only: no title is verified playable, and there is no claim of universal title compatibility. The sweep runs the
library and the runner, not the libretro core or RetroArch; the libretro host checks load the core with test images.

It stays off while:

- CI passes, including the libretro host checks, and builds from libretro's Linux and Windows compilers give the
  same test hashes ([how that is checked](maintaining.md#libretro-recipe)).
- When the core is submitted to libretro, the latest local sweep used the same core sources, judged at least two
  thirds of the pinned entries, and each failed entry has a recorded disposition with no known Muhtari fault among
  them.

A later failure that the reference avoids reopens this: fix it or restore the mark. A failed entry is never counted
as a pass.

The latest sweep is [2026-12-24, with the published runner](#2026-12-24--published-runner) (release commit
`3b2943612e39`, macOS arm64): 141 of 204 pinned entries matched, boot checks 138 pass and 3 fail, 63 absent. That
section gives no reason codes, so they come from the [2026-12-19 run](#2026-12-19) (core commit `d43907fe9416`). The
core sources are identical at both commits, and the core gives the same output for the same input. The dispositions
come from a comparison with `ProSystem 1.3e 8a88014` on 2026-12-17 and were carried to the later runs.

| Failed entry | Reason code | Disposition |
| --- | --- | --- |
| First | `one-frame` | draws after frame 120, past the check's window, as the released ProSystem core does |
| Second | `one-frame` | draws after frame 120, past the check's window, as the released ProSystem core does |
| Third | `no-dma` | does not draw within 600 frames; the reference does not draw it either; cause not established |

## 2026-12-24 — published runner

The published macOS arm64 runner from [release commit 3b294361](https://github.com/szTheory/muhtari/commit/3b2943612e39b8d65cfc3bb1ec728980935d8a59) and
the maintainer's ladder agreed on every rung and stop reason for all 141 matched images.
The runner completed the 600-frame script on all 141. Of those, 140 drew a non-uniform
picture, 140 changed the picture, 133 changed an audio sample and 138 responded to input.

The maintainer sweep matched 141 of 204 pinned rows. The other 63 were absent. The comparison
used one loose file per matched row. It excluded five duplicates, 624 unlisted files, six refused
files and two oversized files. There were no archives. The separate boot checks, including the
BIOS path, recorded 138 passes and three failures. A completed ladder can still miss a rung,
and the response count measures a different outcome from the boot pass count.

To repeat the comparison, verify the runner ZIP against the release checksums and build
`muhtari-test-predicate` from that release commit. Use the [maintainer sweep](local-sweep.md)
to select the same inputs. For each selected file, compare `muhtari-run --sweep FILE` with
`muhtari-test-predicate --ladder FILE`. The runner lists rungs in a fixed order and the
predicate prints them as they occur. Compare the sets and the final outcome. This checks
agreement on these inputs on one platform. It gives no playability or compatibility verdict.

## 2026-12-19

A run over a wider collection, judged in place. Core commit `d43907fe9416`, tree clean. 141 of the 204 pinned
titles were held: 138 pass and 3 fail.

```text
local: outside rows: 0 identified, 624 unlisted, 6 refused, 5 duplicate, 2 oversize, 0 empty
local: outside refused invalid-image: 6
local: archives: 0 found, 0 members, 0 refused
local: archive members: 0 identified, 0 unlisted, 0 refused, 0 duplicate, 0 oversize, 0 empty
local: rungs loads=141 draws=140 changes=140 sound=133 responds=138
local: reason no-dma: 1
local: reason one-frame: 2
local: 141 of 204 present, 138 pass, 3 fail, 63 absent, commit=d43907fe9416 tree=clean
```

The collection offered 776 readable candidates for judging: 770 `.a78` images and six other readable files. Two
files above the image maximum were counted as oversize and were not judged. It held no archives, so the zip path
is proved by the `title.local.fixture` control rather than by this run. This is the first run under the current
predicate and the archive-aware sweep described under [Later changes](#later-changes); the three fails carry the
same `no-dma` and `one-frame` dispositions as the 2026-12-18 run.

**Not held (60):** `aerial`, `antiair`, `ascend`, `awass`, `battlot`, `beefdrop`, `bonq`, `bootskell`,
`cacorm`, `cavit`, `cracky`, `devcard`, `diagtestp`, `dkong`, `dkongjr`, `dkongjru`, `dkongu`,
`dkongxmcc`, `dkongxmo`, `dkongxmou`, `dkongxmps`, `dkongxmups`, `dsrtflcn`, `dsrtflcna`, `dsrtflcnu`, `foodfup`,
`gatop1`, `gatop2`, `gatop3`, `gatop4`, `gatop5`, `gatop6`, `gatop8`, `guntus`, `hattrick`, `hattricku`,
`hopman`, `impetus`, `jrpacman`, `klax`, `lift`, `mariou`, `mazy`, `mazy2`, `mieyen`, `mspacatk`,
`neuras`, `osotos`, `paccoll`, `paccollu`, `polepos2p`, `readriot`, `ruptus`, `santasim`, `spaceinv`, `starwars`,
`svellas`, `xevious`, `xeviousup`, `yewdow`.

**Ledger-skipped (3):** `hiscore`, `xboard` and `xm` are skipped in the ledger, not missing.

The shared [limits below](#limits) apply, with two additions for this run: no archives, and no 2600 or
expansion-device files.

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

The three historical runs above predate these two changes; the 2026-12-19 run is the first under them. The
current sweep opens `.zip` archives read-only, extracts each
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

The same in the 2026-12-17 before and after runs.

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
- This run held no archives, so its zip path rests on the `title.local.fixture` control, not on the collection.
- This run held no 2600 or expansion-device files, so its outside counts are not comparable with the earlier
  runs'; its 624 unlisted entries are files, not titles.
- One machine and one reference version. Sound was checked for presence only.
