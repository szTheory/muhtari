# Sweeping images with the runner

`muhtari-run --sweep PATH` judges one image, or every image in a directory, on the fixed ladder: 600 fast-boot
frames of a scripted controller on port 1, next to a second copy of the console with no input. Per image it
reports the rungs reached and the first reason it stopped. `--share` prints the summary alone, with no path,
file name or image hash, so the result can be pasted or published.

This is the command-line sweep. The maintainer sweep over the compatibility ledger is
[sweeping your own dumps](local-sweep.md); it judges ledger rows and opens `.zip` members, which this one does
not.

```text
muhtari-run --sweep PATH [--share]
```

The command line is whole: exactly one PATH and optionally `--share`, as `--probe` takes one file. Any other
spelling is a usage error (exit 2), including `--share` without `--sweep`, a second path, and any run, movie,
state, trace or probe option. PATH's type selects the mode: a directory is walked, any other path is read as
one image. A symlink given as PATH is resolved and judged.

## Output

One line per candidate file, then the summary:

```text
image done loads+draws+changes+responds - path game.a78
image refused - invalid-image path notes.txt
image skipped - archive path titles.zip
sweep: 3 files: 1 done, 0 fail, 1 refused, 1 skipped
sweep: rungs loads=1 draws=1 changes=1 sound=0 responds=1
sweep: reason archive: 1
sweep: reason invalid-image: 1
```

`<class>` is `done`, `fail`, `refused` or `skipped`. `<rungs>` is `-` or the reached rung names in ladder
order, joined by `+`. `<reason>` is `-` for a `done` line and a reason code otherwise. Everything after the
literal `path` token is the path: the PATH as given, then the discovered relative path.

The path is escaped so one image is always one physical line and a name cannot inject terminal control:
`\` becomes `\\`, a newline `\n`, a carriage return `\r`, a tab `\t`, and every other byte below 0x20 or 0x7f
`\xHH`. Bytes 0x80 and above pass through unchanged.

The summary follows, in this fixed order: the files and class counts, the `directories unread` line only when
its count is nonzero, the rung totals, then one `reason CODE: N` line for each reason with a nonzero count, in
the order of the table below.

## Classes and reasons

| Class | Meaning |
|-------|---------|
| `done` | the ladder ran to its end without a frame or input failure |
| `fail` | the file could not be read, or a frame or input call failed |
| `refused` | the core refused the image before or at load |
| `skipped` | the entry was never opened: a link, a non-regular entry or an archive |

| Reason | Meaning |
|--------|---------|
| `link` | a symbolic link found in the walk; never followed |
| `not-a-file` | a FIFO, socket or device; never opened |
| `archive` | a `.zip` or `.7z`, whatever its case; never opened |
| `unreadable` | a regular file that could not be inspected, opened or read; on Windows, a name that cannot be converted to UTF-8 is skipped as this |
| `setup-error` | an instance could not be created or loaded for another reason |
| `frame-error` | the core returned an error while running a frame |
| `input-error` | the scripted input was refused |
| `invalid-image` | not a cartridge image, or a header that fits no board |
| `truncated-image` | the image ends before the size its header gives |
| `unsupported-size` | more than 1 MiB plus a 128-byte header |
| `unsupported-2600` | an Atari 2600 cartridge, which this core does not emulate |
| `unsupported-board` | a 7800 board this version does not emulate |
| `unsupported-region` | a region this version does not emulate |
| `unsupported-device` | a sound configuration this version does not emulate |

The last seven are the shared ladder's own names. `done` is not `pass`: a rung is not evidence that a title is
playable.

## What a result means

The ladder is a boot-and-response probe, not a verdict on a game.

### Players

A rung records how far the image got when the ladder booted it and drove a scripted controller. The rungs are
`loads`, `draws`, `changes`, `sound` and `responds`, in ladder order. `done` is not `pass`; the ladder reaching
its end says the image booted and answered, not that it is playable. A refusal names the first reason it
stopped, such as an unsupported board or an image that does not parse. Neither a rung nor a refusal is a
playability claim or a compatibility claim, and a sweep never edits a compatibility result.

`--share` prints the summary alone, with no path, file name or image hash, so you can paste it into a report or a
bug. The limits are the same for every reader: archives are not opened, there is no wall-clock watchdog, and the
entry list is capped at 65,536 names and 16 MiB of name bytes.

The published runner archives for Linux x64/arm64, macOS x64/arm64 and Windows x64/arm64 are executed on their own
platforms in CI, so the runner you download is the build that was tested. That proves it boots and reaches the
committed fixture's rungs, not that any image is playable or compatible, and it covers no libretro core on any
platform (the only published-core check is the [Linux x64 core check](libretro.md#published-linux-check)). See the
[packaged runner check](maintaining.md#packaged-runner-check) for the mechanism and its limits.

### Homebrew developers

The same ladder runs on every supported platform, so `--sweep` on a build's directory triages it: one result
line per image and a summary of the rungs reached and the reason codes, which name the first stop. A rung is
not a correctness claim; it says the image booted and responded to the scripted input, not that its logic,
timing or output is right.

`--share` prints ids and counts only, with no path, file name or image hash, so a build can record the summary
without publishing its layout. The limits are the same as for a player: archives are not opened, there is no
wall-clock watchdog, and the entry list is capped.

### Integrators

The stable command is `muhtari-run --sweep PATH [--share]`. `--share` output is path-free, deterministic and
compared byte for byte across the six native CI lanes, so a host can capture it and diff it between builds. The
exit statuses are 0/1/2/77: 0 for every image done, 1 for a failed or unreadable image, 2 for a usage error and
77 when no image failed but at least one was refused. The limits hold here too: archives are not opened, there
is no wall-clock watchdog, and the entry list is capped.

## Directory rules

The walk is recursive and sorted by the relative path bytes with `/` separators, so the order is the same on
every platform. Dotfiles are included, and every regular file is judged whatever its extension; a text file is
`refused invalid-image`. A symbolic link discovered in the walk is skipped and never followed. Non-regular
entries are skipped and never opened. `.zip` and `.7z` files are skipped and never opened; use the
[maintainer sweep](local-sweep.md) for archive members. An unreadable regular file is `fail unreadable`; an
unreadable subdirectory is counted on `directories unread` and the run continues. A directory with no files
prints an all-zero summary and exits 0.

## Bounds

One image is read and judged at a time, in two fast-booted instances: one image read buffer, three PAL-sized
video buffers (the ladder's first frame and one per side) and two audio buffers, allocated once for the run. Frames allocate nothing after load, so peak
memory is constant per image. The 600-frame climb is the bound; there is no wall-clock watchdog, because the
core returns from every frame call within a bounded amount of emulated time, and a deadline would add platform
code and fail valid images on a loaded host. The sorted name list is capped at 65,536 entries and 16 MiB of
name bytes; a run that would cross either prints a path-free error with the summary and exits 1. SIGINT
between images prints the summary so far and exits 0, like the runner's other orderly stops.

## Exit status

| Status | Meaning |
|--------|---------|
| 0 | every judged image was `done`, or SIGINT stopped the run between images |
| 1 | an image failed or could not be read, or the root, an instance or the entry list could not be set up |
| 2 | the command line is invalid, so nothing ran |
| 77 | no image failed, and at least one was refused by the core |

A directory returns 1 if any image failed or was unreadable, otherwise 77 if any was refused, otherwise 0.
Skipped entries never change the status. A missing or unopenable root prints one `muhtari-run` message and
exits 1 with no image line. Malformed, truncated and oversized images are refusals (77) here, where `--probe`
exits 1 for them.

## Sharing and determinism

`--share` prints only the summary lines. Neither standard output nor standard error carries a path, a file name
or an image hash, and there is no commit line, so the output can be shared as it is. Two runs over the same
directory on one host are byte-identical, and the same summary is compared byte for byte across the six native
CI lanes; the wasm32 lane is excluded, as from the other cross-lane hash comparisons.

The invariants that make that hold: the sorted entry order, the fixed rung and reason order, integer
formatting, LF newlines in the compared artifact, and no timing values, locale-dependent text, host
error strings or absolute paths in the shareable output. The runner writes LF on every platform: the
Windows binary sets its standard output to binary mode, so raw `--share` output carries no carriage
return and compares byte for byte across platforms.

## Limits

- A rung is not a pass and not a playability claim; it says what the ladder observed.
- The ladder runs on the fast boot and port 1 only, so a light-gun or paddle title may show no response.
- Archives are skipped, never opened; the [maintainer sweep](local-sweep.md) covers their members.
- A sweep writes nothing and changes no ledger verdict or published result; results stay on standard output.
