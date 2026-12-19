# Sweeping your own dumps

Optional. `library.local` reads a directory of your files, judges the ones the compatibility ledger names, and says
how far each gets and why any failed. It prints counts and ids only, never a path, a file name or an image hash.

## Run it

First build the samples and OpenBIOS under `build/ci/built` with
`cmake --preset ci && cmake --build --preset ci && ctest --preset ci -L '^built$'`, then:

```sh
MUHTARI_ROM_DIR=<dump dir> [MUHTARI_BIOS=<file>] cmake --workflow --preset library
grep -E '^(-- |  )local: ' build/library/Testing/Temporary/LastTest.log
```

The first command runs the sweep; the second shows its lines from ctest's log of that run. Share only those lines.
The workflow's own output, the rest of the log, `ctest -V` and the other files under `build/library/Testing/`
contain local paths.

Put copies or hard links in the directory: links are skipped and counted. A bracket, wildcard or semicolon in the
directory name, or an unmatched bracket or semicolon in a file name, stops the run.

## What is run

The **pinned rows** are the ledger's rows whose id is a MAME short name. A file belongs to a row when the core's
cartridge list identifies it as that row's image. A second copy is a duplicate.

Each row's file is judged on the fast boot and, if that passes, through the BIOS. It passes only when both do. Then
it climbs the **ladder**: 600 fast-boot frames of a fixed script on port 1, next to a second copy of the console
with no input.

| Frames | Held |
|--------|------|
| 121-130 | Select |
| 181-190 | Reset |
| 241-250 | button 1 |
| 301-310 | button 2 |
| 361-420, 421-480 | right, left |
| 481-540, 541-600 | up, down |

Pause is not scripted: it freezes a title, so every later input would look ignored.

| Rung | Reached when |
|------|--------------|
| `loads` | the image loaded and ran a frame |
| `draws` | some frame is not a single colour |
| `changes` | some frame differs from the first |
| `sound` | some audio sample differs from the first |
| `responds` | from frame 121, picture or sound differs from the copy with no input |

Each rung is counted on its own: a silent title can still respond.

Every other file gets a one-frame load check and is counted once: **identified** (it loads and the cartridge list
matches it), **unlisted** (it loads with no match) or **refused** with a reason. One that loads and then returns
an error on that frame is also counted on the `outside frame-error` line. The `identified` count stays zero while
every cartridge-list entry has a pinned row. [Sweep results](sweep-results.md) records the published runs.

A file whose identification crashes, hangs or fails is counted only as **unidentified**. It may be a pinned row's
image, in which case that row is shown `absent`.

## Zipped archives

A `.zip` in the directory is opened read-only. Its regular-file members are validated, extracted under the ignored
`build/` tree beside the counts file, and judged by the same identification, row and ladder path as a loose file.
The archive itself is never modified. Members are counted on their own lines, apart from the loose files, so a
reader can tell how many of the judged files came out of an archive.

Three bounds refuse an archive whole before anything is extracted: 1048704 bytes per member (the image maximum),
1024 members, and 64 MiB of uncompressed member bytes. A refused archive is counted on an `archive refused` line
with its reason:

| Code | Meaning |
|------|---------|
| `archive-unreadable` | the archive could not be listed or extracted |
| `archive-unsafe-member` | a member name outside letters, digits, `.`, `_`, `-` and `/` (so spaces, parentheses, brackets, semicolons and line breaks are refused), an absolute or drive-letter name, a `.` or `..` component, a backslash, a duplicate (case-folded), or a member that is not a regular file |
| `archive-oversize` | a member, the member count or the uncompressed total is over a bound |

A title held only under a refused name is not judged, and the refusal is counted. A `.zip` above the image maximum,
a zero-byte one or an unreadable one is counted on the existing `oversize`, `empty` or `unread` line before it is
opened, so a title held only in an archive above that bound is not judged either. `.7z` files are not opened.

## Reasons

A crash, a timeout or a failed load is recorded and the run goes on. Each process is bounded to 30 seconds.

| Code | Meaning |
|------|---------|
| `invalid-image`, `truncated-image` | the file is not a whole cartridge image |
| `unsupported-size`, `unsupported-2600`, `unsupported-board`, `unsupported-region`, `unsupported-device` | the core refuses what the image needs |
| `no-handoff`, `handoff-window` | the BIOS never started the cartridge, or started it outside frames 300 to 340 |
| `frame-error` | the core returned an error while running a frame |
| `title-unpinned`, `title-mismatch` | the row's title frame is not pinned, or was not shown |
| `no-dma`, `one-frame`, `jammed`, `no-draw` | the picture chip never fetched, the picture never changed, the CPU jammed, or every frame was a single colour |
| `archive-unreadable`, `archive-unsafe-member`, `archive-oversize` | a zip could not be listed or extracted (a malformed listing, a name holding a line break, or a broken archive), held an unsafe or duplicate member, or went over a bound |
| `load-error` | the file, or the machine for it, could not be set up |
| `crash`, `timeout` | the process died or ran past its bound |

A bad BIOS, a ledger predicate that does not parse, an output that cannot be written or a predicate program that
cannot run stops the run.

## Output

```text
local: U files unread (links or unreadable)
local: outside rows: I identified, L unlisted, R refused, D duplicate, O oversize, E empty
local: outside refused CODE: N
local: outside frame-error: N
local: unidentified CODE: N
local: archives: A found, M members, R refused
local: archive refused CODE: N
local: archive members: I identified, L unlisted, R refused, D duplicate, O oversize, E empty
local: archive member frame-error: N
local: rungs loads=A draws=B changes=C sound=S responds=T
local: reason CODE: N
local: P of N present, X pass, Y fail, Z absent, commit=HEX tree=clean|dirty
```

The `CODE` lines appear once for each code with a count, and `outside frame-error` and
`archive member frame-error` only with a count. `reason` counts present rows by their first failure: fast boot, then
BIOS path, then ladder.

`build/library/local.csv` has one line per row with the columns `id,predicate,status,stage,reason`: status `pass`,
`fail` or `absent`; stage the rungs reached, joined by `+`; reason the first failure or `-`. A row can pass and still
carry a ladder reason.

## Limits

- `boots@F`, the predicate of most rows, requires that graphics ran, two frames differed, the CPU did not
  jam and at least one frame was not a single colour. The last condition is the ladder's `draws` rung, so the
  two use one test. The windows still differ: the predicate looks at frames from the hand-off to `F`, the
  ladder at 600 frames, so a title can fail one and reach the other. It is still weak: a title that draws one
  uniform screen fails, and a pass is not evidence that a title is playable.
- The ladder runs on the fast boot and port 1 only, so a light gun or paddle title may show no response.
- A rung is not evidence that a title is playable.
- The `outside rows` counts are files, not titles: two copies of one title outside the rows count twice.
- On Windows, a file name with characters outside the active code page may fail to open and count as `load-error`.
- Results stay in the ignored `build/` directory. Do not copy them into tracked files. They never enter
  `results.csv` or the ledger, and a fail here is data, not a test failure.
