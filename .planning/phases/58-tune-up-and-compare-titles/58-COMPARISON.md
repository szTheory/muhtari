# Title comparison: muhtari-run against the released ProSystem

## Reference

- Runner: fresh Release build of `muhtari-run` from source commit
  `8d2250d601546b4df090ce021f898477e6fa421b`
  (`cmake -S . -B "$WORK/build" -DCMAKE_BUILD_TYPE=Release`,
  `cmake --build "$WORK/build" --target muhtari-run`, both exit 0).
- Reference: `prosystem_libretro.dylib.zip` from
  [the macOS arm64 buildbot directory](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/),
  ZIP SHA-256 `b3a2849c656444e8ca2c895994fb79377cb92b1135ca7efeee6af81301245499`,
  dylib SHA-256 `607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`
  (the same pin as v24.0). It reports `ProSystem 1.3e 8a88014`. `curl`, `unzip`, `shasum -a 256` exit 0.
- Host: a disposable standard-library ctypes libretro frontend, not committed, run with `python3 -I`.
  Empty system and save directories, default core options, RetroPad on both ports, neutral port 2,
  `retro_get_region() == 0`, RGB565, one-based schedule applied at `retro_run()`, at most 1800 calls.
  Visible frame 320x223 (runner: 320x242).
- Mapping from the reference's input descriptors: movie `2` (physical Left button) is RetroPad B
  (described `1`), movie `1` is RetroPad A (`2`), directions are the d-pad, console Reset, Select and
  Pause are X, Select and Start. L and R are the difficulty switches.
- Difficulty: a throwaway cart that copies `SWCHB` to RAM read `0xFF` on the reference with no input
  (both A) and `0x3F` on the runner with movie `BB`. A single press does not latch in the reference;
  a switch reads B only while its button is held. The host holds L and R on every call, and the cart
  then reads `0x3F` on both.
- Media: each payload (SHA-1 equal to the ledger `sha1_raw`) is wrapped in a new A78 v3 header
  (size, cart type, ports 1 and 1, NTSC, no save device). Both engines get the same wrapped file.
- Captures: the runner every 5th call, the reference every call. Each engine runs twice in fresh
  processes and `diff -r` of each pair exits 0.
- Comparison (`compare.py TITLEDIR`, exit 0 when it gives a result): the reference picture is the
  runner picture at a fixed row offset (found from non-blank frames; 11 rows). Runner call c is
  compared with reference call c+k. In each pair, every colour of one image maps to the majority
  colour of the other at the same pixels; the mismatch count is the larger of the two directions.
  k, from -10 to 10, is the constant startup offset with the fewest mismatched pixels over the
  samples before the first scheduled input. A whole-run vote was rejected: long static screens match
  at every offset. The first differing call is found by capturing every runner call in the interval.
  A transient shorter than the 5-call sample interval can be missed.
- Sound: a channel has sound when any of its samples over the run is non-zero. Reference: every left
  and right sample. Runner: mono PCM applied to both channels, present when `audio_pcm_sha256` differs
  from the SHA-256 of `2 * audio_samples` zero bytes.
- Reader checks: on the silent diagnostic `tests/diag/linear16.a78` (600 calls) the reference's
  314400 samples per channel were all zero, and the runner's PCM hash equalled that of 479591 zero
  samples. On Ms. Pac-Man gameplay all three channels read non-zero.

## Schedules

Calls are inclusive and one-based. All other calls are neutral. Both difficulty switches B.

### Ms. Pac-Man (1200 calls)

| Calls | Input |
| --- | --- |
| 60-66 | Reset (starts the game) |
| 200-206 | Left button |
| 400-480 | Left |
| 500-580 | Up |
| 600-700 | Right |
| 720-800 | Down |
| 820-900 | Left |
| 920-926 | Left button |
| 940-1060 | Right |
| 1080-1200 | Up |

## Results

### Ms. Pac-Man (mspacmanu)

Raw SHA-1 `ff22e21fc953a288453c40eb6fc5378d42b871f6`, 16 KiB. `muhtari-run --probe` of the payload and
of the wrapped file (both exit 0) give `linear`, `ntsc`, `proline` on both ports; the board equals the
ledger's.

Commands, all exit 0: two runs of `muhtari-run --movie M --frames 1200 --info --hash-audio
--dump-frame ...` and two of the reference host; `diff -r` on each pair;
`python3 -I compare.py "$WORK/mspacmanu"`. Both engines show the maze and gameplay after Reset.

- Offset k = -2 (reference two calls ahead), row offset 11.
- First differing call: 7, while the title screen is being drawn (70 pixels). The title appears on
  calls 7-9 on both; the marquee dashes and the entering ghost then differ by a few pixels at every
  tested offset. Cosmetic.
- Start of play: after Reset the reference draws the maze in calls 61-68, the runner in calls 61-81.
  At runner call 75 the reference already shows ghosts, the player, lives and `READY!` while the runner
  is still drawing dots. Ghost movement events then come 13 calls earlier in the reference (runner 333
  and 339 against reference 320 and 326). With the fixed inputs, ghost and player positions and score
  diverge afterwards (540 against 240 at call 1200).
- Shifted control (`run.py mspacmanu shift -2`, then `compare.py "$WORK/mspacmanu" shift-runner -2`,
  both exit 0): the title and start-of-play differences persist (mismatch ranges 7-82 and 322-1200).
- Sound: present on the runner and on both reference channels.
