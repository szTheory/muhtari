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
shift_calls=${SHIFT_CALLS:-0}
right_end=${RIGHT_END:-1347}
branch_point=$((right_end + shift_calls))
pickup=$((950 + shift_calls))
observation=$((1469 + shift_calls))
terminal=$((1700 + shift_calls))
for branch in action omit; do
    {
        printf '%s\n' 'muhtari-movie 1' 'port1 proline' 'port2 proline' \
            'region ntsc' 'boot fast' \
            'rom-sha256 7a9d6f8b1c7e7c238bbf3db09dce047f36d78fa4299ffad3feb0b1b606c647e3'
        awk -v branch="$branch" -v shift="$shift_calls" -v right_end="$right_end" '
            BEGIN {
                for (i = 1; i <= 1700 + shift; i++) {
                    call = i - shift
                    up = (320 <= call && call <= 520) || (950 <= call && call <= 1185) ||
                         (branch == "omit" && call > right_end)
                    left = 320 <= call && call <= 700
                    right = 950 <= call && call <= right_end
                    fire = (160 <= call && call <= 166) || (620 <= call && call <= 745)
                    printf "|%s.%s%s.%s|......|...BB|\n", up ? "U" : ".",
                        left ? "L" : ".", right ? "R" : ".", fire ? "2" : "."
                }
            }
        '
    } > "$branch.movie"
    for run in 1 2; do
        "$RUNNER" --movie "$branch.movie" --frames "$terminal" \
            --dump-frame "168:$branch-$run-168.png" \
            --dump-frame "169:$branch-$run-169.png" \
            --dump-frame "$pickup:$branch-$run-$pickup.png" \
            --dump-frame "$branch_point:$branch-$run-$branch_point.png" \
            --dump-frame "$observation:$branch-$run-$observation.png" \
            --dump-frame "$terminal:$branch-$run-$terminal.png" \
            --hash-frame "$terminal" "$ROM" > "$branch-$run.txt"
    done
    cmp "$branch-1.txt" "$branch-2.txt"
    for frame in 168 169 "$pickup" "$branch_point" "$observation" "$terminal"; do
        cmp "$branch-1-$frame.png" "$branch-2-$frame.png"
    done
done
cmp "action-1-$branch_point.png" "omit-1-$branch_point.png"
```

To reproduce the earliest observed playfield transition difference, run
171 calls with a single P1 physical Left button press on call 160 and
neutral input otherwise. Capture calls 168, 169 and 171. ProSystem draws
the playfield at 168 and the post office at 169. Muhtari draws the
terrain at 170 and the post office at 171. With a neutral movie both
stay at the title screen through 174.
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

## Timing and landing controls

Repeat the shell recipe in separate directories with the settings below.
For the startup control, keep both reference movies at their original
calls. Compare the two displayed startup landmarks at calls 168 and
169 in both engines, then compare the later Muhtari captures at the
corresponding shifted calls. The shifted playfield still has a dark
sky at 168, even though terrain and the post office appear on the same
calls as in the reference.

| Muhtari recipe settings | Aboard at pickup | Rescued by end, action | Rescued by end, omission |
| --- | ---: | ---: | ---: |
| Defaults | 4 | 0 | 0 |
| `SHIFT_CALLS=-2` | 4 | 0 | 0 |
| `RIGHT_END=1339` | 4 | 3 | 0 |
| `RIGHT_END=1335` | 4 | 2 | 0 |

The two-call shift preserves press lengths and tests whether a simple
startup offset explains the later differences. With the visual landmarks
aligned, Muhtari still records one loss by call 752, compared with zero
at the corresponding reference call 754. It still lands off the pad and
credits zero. Ending Right eight calls earlier on the **unshifted** route
moves the landing onto the pad and credits three. The matched hold-Up
control stays airborne with all four aboard. Ending Right four calls
earlier credited zero in the action.

The landing adjustment demonstrates that the tested Muhtari build can
credit a rescue. The cause of the pickup and trajectory differences
remains open. A timing change would need a hardware-backed observation
that distinguishes when the guest reads the startup input from when
MARIA displays the resulting playfield, or identifies a later
CPU/video timing difference before the first counter mismatch. An
owned diagnostic replay would then need to distinguish the proposed
timing rule from the current one.

These results cover the specified NTSC route and input variants. The
compatibility ledger still uses its existing boot predicate for this
title.
