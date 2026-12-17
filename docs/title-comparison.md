# Five-title comparison with ProSystem

Ms. Pac-Man, Commando, Impossible Mission, Alien Brigade and F-18 Hornet
were run on `muhtari-run` and on a released ProSystem core: NTSC, fast
boot, the fixed input schedules below and one reference pin. No difference
that blocks play was observed in these runs. This is no pass,
compatibility or console claim, and these titles' rows in the
[compatibility page](compatibility.md) stay not evaluated.

## Setup

| Title | Raw payload SHA-1 | Board |
| --- | --- | --- |
| Ms. Pac-Man | `ff22e21fc953a288453c40eb6fc5378d42b871f6` | linear |
| Commando | `f8ae7da650ad38675b81675b77096794a9cd52e8` | SuperGame, POKEY at $4000 |
| Impossible Mission | `5437c0efb63a349953ec047efe6ec24144ed6914` | SuperGame, RAM |
| Alien Brigade (joystick dump) | `a8629fac962cc20b263a60bb2d2386d605713387` | SuperGame, ROM at $4000 |
| F-18 Hornet | `13a18a6b85db6222b01d37800e5e57db616a85a6` | Absolute |

- Both engines read the same file: each payload wrapped in an A78 v3
  header (size, cart type, two ProLine ports, NTSC, no save device). Alien
  Brigade's bare payload probes port 1 as `lightgun`; it was played with
  ProLine input.
- Runner: a macOS arm64 Release build. Its core sources match
  [`0ca8fba6`](https://github.com/szTheory/muhtari/tree/0ca8fba67a25d9b9518e76aa69c3182d240fdd6a).
- Reference: `ProSystem 1.3e 8a88014`, `prosystem_libretro.dylib.zip` from the
  [macOS arm64 buildbot](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/).
  ZIP SHA-256
  `b3a2849c656444e8ca2c895994fb79377cb92b1135ca7efeee6af81301245499`,
  dylib SHA-256
  `607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
- Buttons: the console's Left button is RetroPad B and the Right button is
  RetroPad A. Both difficulty switches are at B (the reference needs L and R
  held). Port 2 is neutral.

## Input schedules

Calls are inclusive and one-based. All other calls are neutral.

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

## Observed differences

Ordered by impact. Calls are runner calls unless marked.

| # | Title | First call | What is seen |
| ---: | --- | --- | --- |
| 1 | Ms. Pac-Man | 61 | The largest: play starts 13 calls later on the runner, which draws the maze more slowly. With fixed inputs, positions and score then diverge. |
| 2 | F-18 Hornet | about 1254 | The reference draws less of the runway, then none, until about 1425. It also omits the window crosshair and moving objects. The runner draws them. |
| 3 | Commando | 11 | Legal text types and the title screen appears later on the runner. |
| 4 | Alien Brigade | 824 | The fade steps every 4 calls on the runner and every 5 on the reference, so play appears 13 calls later on the reference. |
| 5 | Commando | 905 (reference 760) | The reference draws a yellow dashed line over the title menu. |
| 6 | F-18 Hornet | 301 | After Reset the runner is black; the reference keeps the title picture until the next screen. |
| 7 | Impossible Mission | 308 | During a room load the runner is black; the reference keeps the previous picture. |
| 8 | Alien Brigade | about 820 | Copyright lines are drawn and removed differently. |
| 9 | Commando | about 1105 | The playfield background starts one scanline apart. |
| 10 | F-18 Hornet | 520 | Small instrument and runway-marking differences; final fuel reads 4997 on the runner and 4994 on the reference. |
| 11 | Impossible Mission | 263 | Title text drawing, robot animation phase and three marks near the bottom differ. |
| 12 | Alien Brigade | 420 | Marks above the title differ. |
| 13 | Ms. Pac-Man | 7 | Title marquee and entering ghost differ by a few pixels. |

## What would decide them

In 6 and 7 the game turns DMA off. The
[7800 Software Guide](https://7800.8bitdev.org/index.php/7800_Software_Guide)
describes the background colour showing then, which matches the runner.

No source independent of both emulators says what the other differences
should look like, so they remain unexplained and nothing was changed. No
console recording is on record for these screens.

- Timing (1, 3, 4): a console recording, or a cycle count that accounts for
  the time, with a test program whose expected value cites the Guide. For
  Ms. Pac-Man, record from Reset to the first ghost move. The runner is
  later in 1 and 3 and earlier in 4, which does not suggest one global
  timing change.
- Drawn picture (2, 5, 9, 10): a console capture, or a traced display list
  and DMA budget for the affected lines checked against the Guide. That
  trace was not done.
- Other (8, 11, 12, 13): a console capture.

## Limits

- The results cover only these five titles and schedules.
- Colours were not compared: each colour in one picture was matched to the
  most common colour under it in the other. Only the reference's 223 visible
  rows were compared, against the runner's 242.
- The runs were aligned by a constant startup offset. None fitted Commando.
- No matching Activision-board dump was held, so that board is not covered.
- Sound was checked for presence only; it was present on both engines.
- Captures were every 5th call except around first differences, so a shorter
  transient can be missed.
- The comparison scripts are not published.
