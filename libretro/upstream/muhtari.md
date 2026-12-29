---
title: "muhtari – Atari 7800 core for RetroArch"
description: "RetroArch muhtari core (Atari 7800): BIOS files, core options and controls. muhtari is an Atari 7800 emulator core."
---

# Atari - 7800 (muhtari)

## Background

muhtari is an Atari 7800 emulator core written in C.

The muhtari core has been authored by

- muhtari contributors

### Author/License

The muhtari core is licensed under

- [MIT](https://github.com/szTheory/muhtari/blob/main/LICENSE)

It contains or derives from the following:

- `libretro.h`, MIT, by the RetroArch team
- cartridge data from the MAME software lists, CC0-1.0
- the a7800 palette, BSD-3-Clause
- YM2151 code derived from ymfm, BSD-3-Clause

The full text is in [THIRD-PARTY-NOTICES.md](https://github.com/szTheory/muhtari/blob/main/THIRD-PARTY-NOTICES.md).
The two BSD-3-Clause texts are repeated here in full.

The a7800 palette:

```
Copyright (c) Dan Boris, Fabio Priuli, Mike Saarna, Robert Tuccitto

Redistribution and use in source and binary forms, with or without modification, are permitted
provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions
   and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of
   conditions and the following disclaimer in the documentation and/or other materials provided
   with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to
   endorse or promote products derived from this software without specific prior written
   permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER
IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The YM2151 code derived from ymfm:

```
BSD 3-Clause License

Copyright (c) 2021, Aaron Giles
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

A summary of the licenses behind RetroArch and its cores can be found [here](../development/licenses.md).

## How to start the muhtari core

The core does not need content. To see its built-in test card, go to RetroArch's main menu, select 'Load Core', then
the muhtari core, then 'Start Core'.

To play, select 'Load Content' and choose an `.a78` or `.bin` image.

## Extensions

Content that can be loaded by the muhtari core have the following file extensions:

- .a78
- .bin

## Databases

RetroArch database(s) that are associated with the muhtari core:

- [Atari - 7800](https://github.com/libretro/libretro-database/blob/master/rdb/Atari%20-%207800.rdb)

## BIOS

No firmware file is required. The Boot option is Fast by default and starts the cartridge without a console BIOS. The
core includes no firmware.

Optional firmware files go in the frontend's system directory.

| Filename          | Description                                      | md5sum                           |
|:-----------------:|:------------------------------------------------:|:--------------------------------:|
| 7800 BIOS (U).rom | NTSC BIOS, 4,096 bytes - Optional                | 0763f1ffb006ddbe32e52d497ee848ae |
| 7800 BIOS (E).rom | PAL BIOS, 16,384 bytes - Optional                | 397bb566584be7b9764e7a68974c4263 |
| highscre.bin      | High Score Cartridge ROM, 4,096 bytes - Optional | -                                |

The two 7800 BIOS files are used only when the Boot option is set to BIOS. Any valid 4 KiB or 16 KiB image is
accepted. If neither file is usable, the core boots fast and says so on screen and in the log.

`highscre.bin` is used whenever the High Score Cartridge is attached, with either Boot setting. Without it the
cartridge is a stub that keeps no scores, and a game may show wrong ones. A `highscre.bin` that is present but unreadable or the wrong size refuses the
load when the cartridge is attached.

## Features

Frontend-level settings or features that the muhtari core respects:

| Feature           | Supported |
|-------------------|:---------:|
| Restart           | ✔         |
| Saves             | ✔         |
| States            | ✔         |
| Rewind            | -         |
| Netplay           | ✕         |
| Core Options      | ✔         |
| RetroAchievements | -         |
| RetroArch Cheats  | ✕         |
| Native Cheats     | ✕         |
| Controls          | ✔         |
| Remapping         | ✔         |
| Multi-Mouse       | -         |
| Rumble            | ✕         |
| Sensors           | ✕         |
| Camera            | ✕         |
| Location          | ✕         |
| Subsystem         | ✕         |
| [Softpatching](../guides/softpatching.md) | - |
| Disk Control      | ✕         |
| Username          | ✕         |
| Language          | ✕         |
| Crop Overscan     | ✕         |
| LEDs              | ✕         |

A `-` means that the feature has not been observed. The core declares a memory map for achievements; only the
project's own tests have checked it. See [Limits](#limits) for what Rewind rests on.

## Directories

The muhtari core's internal core name is 'muhtari'.

The muhtari core saves/loads to/from these directories.

**Frontend's System directory**

| File              | Description                         |
|:-----------------:|:-----------------------------------:|
| 7800 BIOS (U).rom | NTSC BIOS (optional)                |
| 7800 BIOS (E).rom | PAL BIOS (optional)                 |
| highscre.bin      | High Score Cartridge ROM (optional) |

**Frontend's Save directory**

| File             | Description                                                                             |
|:----------------:|:---------------------------------------------------------------------------------------:|
| content-name.srm | Battery save: High Score Cartridge and SaveKey or AtariVox EEPROM contents (frontend-written) |

**Frontend's State directory**

| File                | Description |
|:-------------------:|:-----------:|
| content-name.state# | Save state  |

## Geometry and timing

- The muhtari core's core provided FPS is 39375000/656711 (about 59.96) for NTSC games and 3546894/71051 (about 49.92) for PAL games
- The muhtari core's core provided sample rate is 48000 Hz
- The muhtari core's base width is 320
- The muhtari core's base height is 242 for NTSC games and 292 for PAL games
- The muhtari core's max width is 320
- The muhtari core's max height is 293
- The muhtari core's core provided aspect ratio is 960/847 (about 1.133) for NTSC games and 147500000/129461631 (about 1.139) for PAL games

## Core options

The muhtari core has the following options that can be tweaked from the core options menu. The default setting is
bolded.

Settings with (Reload) take effect when content is loaded: close the content and load it again. RetroArch's Restart
does not apply them.

- **Boot (Reload)** [muhtari_boot] (**Fast**|BIOS)

    Fast starts the cartridge at once. BIOS boots through a 7800 BIOS file in the system directory, or fast when none is usable.

- **Region (Reload)** [muhtari_region] (**Auto**|NTSC|PAL)

    Auto follows the cartridge's metadata. An explicit choice overrides it.

- **Palette** [muhtari_palette] (**Auto**|NTSC (warm)|PAL (warm))

    Auto follows the loaded region. An explicit choice changes colours only.

- **Left difficulty** [muhtari_left_difficulty] (**B**|A)

    The left difficulty switch at load and Restart; a change sets it at once. L on the port that supplies the console buttons (normally port 1) flips it.

- **Right difficulty** [muhtari_right_difficulty] (**B**|A)

    The right difficulty switch at load and Restart; a change sets it at once. R on the port that supplies the console buttons (normally port 1) flips it.

- **High Score Cartridge (Reload)** [muhtari_hsc] (**Auto**|On|Off)

    Auto attaches it when the cartridge asks for it or XM is in use. On attaches it and Off leaves it out.

- **Expansion hardware (Reload)** [muhtari_expansion] (**Auto (cartridge request)**|Off|XBoard|XM RAM/POKEY/HSC subset)

    Auto follows the cartridge's XM request; XBoard must be chosen. XM is a subset: RAM, POKEY, High Score and the selected YM2151 digital profile.

- **Port 1 battery device (Reload)** [muhtari_battery_port1] (**Auto**|None|SaveKey|AtariVox EEPROM)

    Overrides the controller selection for storage on port 1. At most one EEPROM can be attached.

- **Port 2 battery device (Reload)** [muhtari_battery_port2] (**Auto**|None|SaveKey|AtariVox EEPROM)

    Overrides the controller selection for storage on port 2. At most one EEPROM can be attached.

## User 1 - 2 device types

The muhtari core supports the following device types in the controls menu; the bolded device type is the default for
both users.

- **Auto (cartridge header)** - Joypad - The controller the cartridge header names. Unimplemented devices use ProLine; empty or unknown codes unplug.
- ProLine - Joypad - The two-button 7800 controller.
- Joystick - Joypad - A one-button 2600 joystick; A fires too.
- None - Nothing plugged in.
- SaveKey - Joypad - One 32 KiB serial EEPROM.
- AtariVox EEPROM - Joypad - The same EEPROM; no speech.
- Driving - Mouse - Relative mouse motion turns the wheel.
- XG-1 - Lightgun - The light gun.
- Paddle pair - Analog - Two paddles on one port.
- Keypad - Joypad - A twelve-key keypad.
- CX22 - Mouse - The CX22 Trak-Ball; either button fires.
- ST mouse - Mouse - Independent left and right fire.
- Amiga mouse - Mouse - Amiga wiring; independent left and right fire.
- SNES2Atari - Joypad - A SNES pad through the SNES2Atari adapter.
- Mega7800 - Joypad - A six-button pad through the Mega7800 adapter.

### Controller tables

#### Joypad

Port 1, with ProLine or Joystick:

| User 1 input descriptors | RetroPad Inputs                             |
|--------------------------|---------------------------------------------|
| Up                       | ![](../image/retropad/retro_dpad_up.png)    |
| Down                     | ![](../image/retropad/retro_dpad_down.png)  |
| Left                     | ![](../image/retropad/retro_dpad_left.png)  |
| Right                    | ![](../image/retropad/retro_dpad_right.png) |
| Button 1                 | ![](../image/retropad/retro_b.png)          |
| Button 2                 | ![](../image/retropad/retro_a.png)          |
| Select                   | ![](../image/retropad/retro_select.png)     |
| Pause                    | ![](../image/retropad/retro_start.png)      |
| Reset                    | ![](../image/retropad/retro_x.png)          |
| Left difficulty          | ![](../image/retropad/retro_l1.png)         |
| Right difficulty         | ![](../image/retropad/retro_r1.png)         |

Button 1 is the right fire button and Button 2 the left one; on a Joystick, A is also button 1. Select, Pause and
Reset are the console's switches. L and R flip their difficulty switch on each press.

Port 2:

| User 2 input descriptors | RetroPad Inputs                             |
|--------------------------|---------------------------------------------|
| Up                       | ![](../image/retropad/retro_dpad_up.png)    |
| Down                     | ![](../image/retropad/retro_dpad_down.png)  |
| Left                     | ![](../image/retropad/retro_dpad_left.png)  |
| Right                    | ![](../image/retropad/retro_dpad_right.png) |
| Button 1                 | ![](../image/retropad/retro_b.png)          |
| Button 2                 | ![](../image/retropad/retro_a.png)          |

When port 1 holds neither a ProLine nor a Joystick and port 2 holds one, port 2 also takes the Select, Pause, Reset and
difficulty inputs listed for port 1.

#### Other devices

The console's Pause, Select and Reset come from a ProLine or Joystick port when there is one. Otherwise they come from
the other device as listed here, and the difficulty switches come from the core options.

| Device                     | Inputs read                                                                                       | Pause / Select / Reset                  |
|----------------------------|---------------------------------------------------------------------------------------------------|-----------------------------------------|
| Driving                    | Mouse X turns the wheel; left button fires                                                         | Middle button / button 4 / right button |
| XG-1                       | Lightgun screen X and Y, trigger, offscreen and reload                                             | Start / Select / Aux A                  |
| Paddle pair                | Left and right analog X set the paddles; B and A are their buttons                                 | Start / Select / X                      |
| Keypad                     | Y, Up, X, Left, B, Right, L, Down, R, Select, A and Start are the keys 1 to 9, *, 0 and # in order | L2 / R2 / L3                            |
| CX22, ST mouse, Amiga mouse | Mouse X and Y, left and right buttons                                                             | Middle button / button 4 / button 5     |
| SNES2Atari                 | D-pad, B, Y, Select, Start, A, X, L and R under the same SNES names                                | L2 / R2 / L3                            |
| Mega7800                   | D-pad; Y is A, B is B, A is C, L is X, X is Y, R is Z, Select is Mode and Start is Start           | L2 / R2 / L3                            |
| None, SaveKey, AtariVox EEPROM | Nothing                                                        | From the other port's device; L2 / R2 / L3 on port 1 when both ports hold one of these |

## Compatibility

muhtari claims no universal title compatibility, and no title is verified playable. The
[compatibility page](https://github.com/szTheory/muhtari/blob/main/docs/compatibility.md) lists what has been checked
and how.

## Limits

- With Boot set to BIOS, the core tries `7800 BIOS (U).rom`, the NTSC file, first, for PAL games too.
- Rewind is proven by the project's own test host, which loads the built core and replays frames from saved states
  forwards and backwards. It has not been observed in RetroArch.
- There is no run-ahead and no netplay: the core claims serialized save states, not deterministic ones.
- Saving high scores needs `highscre.bin`.
- There is no AtariVox speech: the AtariVox device stores saves only.
- There is no Covox or ADPCM sound; a cartridge that declares either is refused.
- There is no BupChip audio: a Souper cartridge that uses it runs with that music missing, with no message.
- XM is a subset: RAM, POKEY, High Score Cartridge and YM2151.
- A 52 KiB BankSet cartridge with a High Score Cartridge attached is refused.

## External links

- [muhtari repository](https://github.com/szTheory/muhtari)
- [muhtari releases](https://github.com/szTheory/muhtari/releases)
- [Libretro muhtari core info file](https://github.com/libretro/libretro-super/blob/master/dist/info/muhtari_libretro.info)
- [Report muhtari core issues here](https://github.com/szTheory/muhtari/issues)

## Related cores

- [ProSystem](prosystem.md)
