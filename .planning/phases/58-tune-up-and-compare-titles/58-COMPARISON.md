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

## Titles

| Row | Title | Board | Raw SHA-1 | Ports (wrapped) | Offset k | Result |
| --- | --- | --- | --- | --- | ---: | --- |
| mspacmanu | Ms. Pac-Man (NTSC) | linear | `ff22e21fc953a288453c40eb6fc5378d42b871f6` | ProLine, ProLine | -2 | compared |
| commandou | Commando (NTSC) | SuperGame, POKEY at $4000 | `f8ae7da650ad38675b81675b77096794a9cd52e8` | ProLine, ProLine | -10 (range edge) | compared |
| impmissu | Impossible Mission (NTSC) | SuperGame, RAM | `5437c0efb63a349953ec047efe6ec24144ed6914` | ProLine, ProLine | -1 | compared |
| alienbrgu | Alien Brigade (NTSC), joystick dump | SuperGame, ROM at $4000 | `a8629fac962cc20b263a60bb2d2386d605713387` | ProLine, ProLine | 0 | compared |
| f18u | F-18 Hornet (NTSC) | Absolute | `13a18a6b85db6222b01d37800e5e57db616a85a6` | ProLine, ProLine | 0 | compared |

No title was blocked. No Activision-board dump matching a pinned row is held, so that board is not
covered. Choplifter is excluded because its difference is already recorded. Alien Brigade was played
with ProLine input; its bare payload probes port 1 as `lightgun`, the wrapped file as `proline`, and
no light gun was needed. Fixing the schedules took about 8 minutes of the 60-minute limit.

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

### Commando (1800 calls)

| Calls | Input |
| --- | --- |
| 1100-1106 | Left button (starts the game) |
| 1350-1450 | Up |
| 1400-1406, 1460-1466, 1520-1526 | Left button |
| 1470-1560 | Right |
| 1570-1660 | Up |
| 1600-1606 | Right button |
| 1670-1760 | Left |
| 1700-1706 | Left button |

### Impossible Mission (1800 calls)

| Calls | Input |
| --- | --- |
| 300-306 | Reset (starts the game) |
| 500-640, 700-760 | Right |
| 800-806 | Left button |
| 860-940 | Right |
| 1000-1006 | Left button |
| 1060-1140 | Left |
| 1200-1206 | Left button |
| 1300-1420 | Right |
| 1500-1506 | Left button |
| 1560-1680 | Left |

### Alien Brigade (1800 calls)

| Calls | Input |
| --- | --- |
| 420-426 | Left button |
| 800-860 | Left; 820-826 also Left button (the game starts) |
| 880-940 | Right; 900-906 also Left button |
| 960-1000 | Up; 980-986 also Left button |
| 1020-1060 | Down |
| 1100-1160 | Left button |
| 1200-1300 | Right and Left button |
| 1320-1420 | Left and Left button |
| 1500-1506 | Right button |
| 1600-1700 | Left; 1640-1700 also Left button |

### F-18 Hornet (1800 calls)

| Calls | Input |
| --- | --- |
| 300-306 | Reset (mission selection) |
| 500-506, 700-706 | Left button (select and pass the briefing) |
| 900-906, 1100-1106 | Left button |
| 1200-1300 | Up |
| 1350-1356 | Left button |
| 1400-1480 | Down |
| 1500-1560 | Left |
| 1580-1586 | Right button |
| 1600-1660 | Right |
| 1700-1706 | Left button |

## Results

For every title below, the runner and reference commands exit 0 (two runs each), `diff -r` of each
pair exits 0, `python3 -I compare.py "$WORK/<row>"` exits 0, the shifted control
`run.py <row> shift k` plus `compare.py "$WORK/<row>" shift-runner k` exits 0, and sound is present
on the runner and on both reference channels. Calls are runner calls unless marked. Where k is 0 the
shifted control is the same run again.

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

### Commando (commandou)

`run.py commandou prepare` probes of payload and wrapped file (exit 0): `supergame`, `pokey_4000`,
board as in the ledger.

- Offset: no constant offset fits. The legal text types faster on the reference (a change every 3 to
  4 calls against every 4), and its title screen appears at reference call 760 against runner call
  905. -10, the edge of the range, was selected.
- First differing call: 11 (24 pixels, typing progress).
- Title screen: the reference draws a yellow dashed line over the lower half of `NOVICE` and
  `ONE PLAYER`; the runner draws the text without it.
- Gameplay: both start at about call 1105 from the same input. The reference switches from the
  status bar to the playfield background one scanline earlier (runner row 49 against 50). Enemy and
  rotor positions differ; both lose one life at the same point and end with 2 lives and 5 grenades.
- Shifted control (k = -10): differences persist (ranges 15-35 through 1050-1800).

### Impossible Mission (impmissu)

Probes (exit 0): `supergame`, 8192 bytes of RAM; the wrapped file also warns `header_corrected`.

- First differing call: 263 (title text part-way through drawing, 166 pixels).
- Room load: the runner is black from call 308, where the game writes `CTRL = $60` (DMA off,
  confirmed with `--trace-range 0x3C:0x3C`); the reference keeps showing the previous picture until
  the next screen at 323.
- Rooms: robot animation phase and three short marks near the bottom differ; screen transitions are
  within one call, and the two pictures at call 1800 match.
- Shifted control (k = -1): differences persist.

### Alien Brigade (alienbrgu)

Probes (exit 0): `supergame`, `rom_at_4000`.

- First differing call: 420, the response to the first input (the marks above the title, 658 pixels).
- At about call 820 the reference draws the copyright lines incompletely and then removes them; at
  850 the runner still shows them.
- Fade: from call 824 the runner steps every 4 calls and the reference every 5, so play appears 13
  calls later on the reference (runner 973 against reference 986). Later panning, crosshair and enemy
  positions differ. Ammunition and lives match at call 1800.
- Shifted control (k = 0): same run, differences persist.

### F-18 Hornet (f18u)

Probes (exit 0): `absolute`.

- First differing call: 301. The runner is black after the game writes `CTRL = $60` (DMA off,
  traced) on that call; the reference keeps the title picture until the mission screen at about 320.
- Cockpit: small instrument and runway-marking differences; fuel reads 4997 on the runner and 4994
  on the reference at the end.
- Runway: from about call 1254 the reference draws less of the runway than the runner; by 1310 it
  draws none, and it returns by 1425. The runner draws it throughout.
- Shifted control (k = 0): same run, differences persist.
