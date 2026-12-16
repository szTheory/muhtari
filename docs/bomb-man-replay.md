# BOMB MAN 7800 v1.0 replay

One solo Foundry sequence reproduced in a released ProSystem core and
`muhtari-run`. P1 plants a bomb and walks right. At the same point in the
omission run, P1 has walked right and the starting tile is empty. Use the
standard `bombman7800-v1.0.a78` from the creator's download. This test uses
NTSC fast boot, two ProLine ports, difficulty B on both switches in Muhtari,
and the cartridge's built-in TIA sound profile. The standard cartridge has
128 KiB of SuperGame ROM and 16 KiB of RAM. Keep the ROM, snapshots and
captures in a local scratch directory. [Creator download](https://loktar.itch.io/bombman7800)

In the scratch directory, set `ROM` to the absolute path of that image
and put `muhtari-run` on your `PATH`. Check the whole-file SHA-256 and
board settings before running the movies.

```sh
muhtari-run --probe "$ROM"
```

Expected whole-file SHA-256 is
`b84035c3528641dad2e57a0053d1bd837982828184f7af5fe9913f5890620133`.
The probe should report `supergame`, NTSC, two ProLine ports, and no
cartridge sound or devices. The script binds both movies to the ROM
payload. The calls below are one-based and include the partial fast-boot
first frame. Both movies press P1 Left button on calls 90–94 and 210–239
to enter setup and start the default solo match with Normal bots. Both
hold Right on calls 295–305. Only the action movie presses Left button
at call 280.

```sh
set -eu
movie_header() {
    printf '%s\n' 'muhtari-movie 1' 'port1 proline' 'port2 proline' \
        'region ntsc' 'boot fast' \
        'rom-sha256 4c7269b46a1b3c335c53a2657069ec385766d2ea3a40a5d8139379eee6adc295'
}

for branch in action omit; do
    movie_header > "$branch.movie"
    movie_header > "$branch-suffix.movie"
    awk -v branch="$branch" -v suffix="$branch-suffix.movie" '
        BEGIN {
            for (call = 1; call <= 315; call++) {
                p1 = "......"
                if ((call >= 90 && call <= 94) || (call >= 210 && call <= 239) ||
                    (branch == "action" && call == 280))
                    p1 = ".....2"
                if (call >= 295 && call <= 305)
                    p1 = "...R.."
                row = "|" p1 "|......|...BB|"
                print row
                if (call > 280)
                    print row >> suffix
            }
        }
    ' >> "$branch.movie"

    muhtari-run --movie "$branch.movie" --frames 315 \
        --dump-frame "310:$branch.png" --hash-frame 315 \
        --state-at-frame "280:$branch.state" --hash-state 315 "$ROM" > "$branch-full.txt"
    muhtari-run --movie "$branch-suffix.movie" --frames 35 \
        --load-state "$branch.state" --hash-frame 35 \
        --hash-state 35 "$ROM" > "$branch-resumed.txt"

    awk '/^(frame|state) [0-9]+ sha256 / { print $1, $4 }' \
        "$branch-full.txt" > "$branch-full.hashes"
    awk '/^(frame|state) [0-9]+ sha256 / { print $1, $4 }' \
        "$branch-resumed.txt" > "$branch-resumed.hashes"
    test "$(wc -l < "$branch-full.hashes")" -eq 2
    cmp "$branch-full.hashes" "$branch-resumed.hashes"
done
```

Compare `action.png` and `omit.png` at the upper-left playable tile.
The matching final frame and state hashes confirm the end of each
resumed branch. During qualification, the runner also matched the
uninterrupted picture at every call from 281 through 315. The two
full runs per branch had identical picture, PCM and final state
hashes within that branch.

ProSystem `1.3e 8a88014` (macOS arm64) reproduced the action and omission
with a headless libretro frontend and its default console switches. The
frontend loaded the whole A78, used empty system and save directories, left
P2 neutral, and mapped P1 Left button and Right to RetroPad B and Right.
The bomb and empty tile were visible by reference call 315. The Mac dylib
SHA-256 was
`607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
[Released binaries](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)

This local result covers the named input sequence and same-build snapshot
continuation. PAL, the POKEY build, firmware boot, a full match, resumed
audio and physical hardware are outside the tested scope.
