# Choplifter! (NTSC) rescue replay

With the inputs below, the released ProSystem reference rescued five
hostages. Muhtari picked up four hostages, landed to the right of the
post-office pad and credited zero rescues. Both results repeated in
fresh headless processes.

| Call | ProSystem action | Muhtari action |
| --- | --- | --- |
| 169 | Helicopter and post office visible | Blank playfield |
| 754 | No hostages lost | One hostage lost |
| 950 | Six aboard | Four aboard |
| 1469 | First rescue credited | Four aboard, zero rescued |
| 1700 | Five rescued | Four aboard, zero rescued |

The omission movie holds Up instead of descending after call 1347.
ProSystem and Muhtari both remained airborne and credited zero rescues
with that input. The middle HUD counter shows how many are aboard and
the right counter shows how many made it to safety.
[Atari 7800 manual](https://atariage.com/manual_html_page.php?SoftwareID=2121)

## Run the comparison on Muhtari

Use your own 32 KiB NTSC payload, SHA-1
`6df15e73494d0a498dd044753a27544214210b14`. The runner's
`--probe` should report `linear`, `ntsc` and `proline` for both ports.
The tested runtime source was
[`5df05367`](https://github.com/szTheory/muhtari/tree/5df0536796e20575bb7f648ab3587515fcfbd406).
The comparison used a macOS arm64 Release build, fast boot and both
difficulty switches at B. Set `ROM` and `RUNNER` to absolute paths
and run from a disposable directory. The outputs contain game imagery
and should stay local.

```sh
set -eu
for branch in action omit; do
    {
        printf '%s\n' 'muhtari-movie 1' 'port1 proline' 'port2 proline' \
            'region ntsc' 'boot fast' \
            'rom-sha256 7a9d6f8b1c7e7c238bbf3db09dce047f36d78fa4299ffad3feb0b1b606c647e3'
        awk -v branch="$branch" '
            BEGIN {
                for (call = 1; call <= 1700; call++) {
                    up = (320 <= call && call <= 520) || (950 <= call && call <= 1185) ||
                         (branch == "omit" && call >= 1348)
                    left = 320 <= call && call <= 700
                    right = 950 <= call && call <= 1347
                    fire = (160 <= call && call <= 166) || (620 <= call && call <= 745)
                    printf "|%s.%s%s.%s|......|...BB|\n", up ? "U" : ".",
                        left ? "L" : ".", right ? "R" : ".", fire ? "2" : "."
                }
            }
        '
    } > "$branch.movie"
    for run in 1 2; do
        "$RUNNER" --movie "$branch.movie" --frames 1700 \
            --dump-frame "790:$branch-$run-790.png" \
            --dump-frame "950:$branch-$run-950.png" \
            --dump-frame "1347:$branch-$run-1347.png" \
            --dump-frame "1469:$branch-$run-1469.png" \
            --dump-frame "1700:$branch-$run-1700.png" \
            --hash-frame 1700 "$ROM" > "$branch-$run.txt"
    done
    cmp "$branch-1.txt" "$branch-2.txt"
    for frame in 790 950 1347 1469 1700; do
        cmp "$branch-1-$frame.png" "$branch-2-$frame.png"
    done
done
cmp action-1-1347.png omit-1-1347.png
```

To reproduce the earliest observed playfield transition difference, run
171 calls with a single P1 physical Left button press on call 160 and
neutral input otherwise. Capture calls 168, 169 and 171. ProSystem draws
the playfield at 168 and the post office at 169. Muhtari draws both by
171. With a neutral movie both stay at the title screen through 171.
The first observed counter disagreement is at 754 in the full movie,
where Muhtari registers one loss. The timing observations do not
establish the cause of the later rescue mismatch.

The reference used the released macOS arm64 ProSystem `1.3e 8a88014`
dylib, SHA-256
`607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
To replay there, wrap the payload in an A78 v3 header declaring 32 KiB
linear NTSC, two ProLine ports and no save device. Use empty system and
save directories, default options and the same one-based inputs at
`retro_run()`. Map the movie's physical Left button (`2`) to
ProSystem's RetroPad B. Inspect each branch at the calls in the table.
[Official binary directory](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)

This result covers one finite NTSC route on the specified inputs. The
compatibility ledger still uses its existing boot predicate for this
title.
