# Cartridge images

`src/cart.c` identifies a cartridge image for `muhtari_probe` (`docs/embedding.md`): it says whether the bytes are a
7800 cartridge, which board and devices it needs, or why it is refused. It reads the A78 header when there is one,
looks the ROM bytes up in two lists generated from MAME's CC0 software lists (`src/cartdb.c`), and otherwise falls
back to the test the 7800 BIOS itself applies.

Sources:

- **The A78 header specification**, 7800.8bitdev.org, "A78 Header Specification", revision 1120, with its older
  revisions for the version history.
- **The cartridge notes**, `.planning/preparation/A7800-CARTRIDGES-AND-PERIPHERALS.md` sections 1, 2 and 7, which
  gather the header fields, how MAME, a7800, MiSTer, A7800DS and BizHawk read them, the boards, the BIOS footer
  checks and the bounds for hostile input, each with its own source.
- **The software lists**, MAME `hash/a7800.xml` and `hash/a2600.xml` (CC0) at the commit `src/cartdb.c` names.

## The A78 header

An A78 file is a 128-byte header and the ROM after it. Bytes 1-9 hold `ATARI7800`; the 7 bytes after it are padding,
zeros in the specification and spaces in some tools, and only the 9 bytes are compared. Multi-byte fields are
big-endian.

| Offset | Size | Field | Read as |
|---|---|---|---|
| 0 | 1 | version | 1 to 4; above 4 is read as 4 |
| 1 | 16 | magic | `ATARI7800` and padding |
| 17 | 32 | title | up to the first NUL, or all 32 bytes when there is none |
| 49 | 4 | ROM size | the bytes after the header the cartridge maps |
| 53 | 2 | cart type | the board bits below |
| 55, 56 | 1 + 1 | port 1, port 2 | controller codes 0 to 12 |
| 57 | 1 | TV | bit 0 PAL; bits 1 and 2 composite artifacts and multi-region; bits 3-7 reserved |
| 58 | 1 | save | bit 0 High Score Cartridge, bit 1 SaveKey or AtariVox; bit 2 an old way to say the HSC; bits 3-7 reserved |
| 59 | 4 | reserved | zero |
| 63 | 1 | XM | non-zero when the XM expansion is wanted; 1 is the value written |
| 64 | 1 | mapper | version 4: 0 linear, 1 SuperGame, 2 Activision, 3 Absolute, 4 Souper |
| 65 | 1 | mapper options | version 4: the device at $4000, and bit 7 bankset |
| 66 | 2 | audio | version 4: POKEY placement in bits 0-2, bit 3 YM2151, bit 4 Covox |
| 68 | 2 | IRQ | version 4: interrupt sources in bits 0-2 |
| 70 | 30 | reserved | zero |
| 100 | 28 | `ACTUAL CART DATA STARTS HERE` | not read |

Below version 4, bytes 64-69 are reserved too.

### Cart type

| Bit | Meaning | Bit | Meaning |
|---|---|---|---|
| 0 | POKEY at $4000 | 8 | Activision banking |
| 1 | SuperGame banking | 9 | Absolute banking |
| 2 | 16 KiB RAM at $4000 | 10 | POKEY at $0440 |
| 3 | ROM at $4000, the extra first bank of SG9 | 11 | YM2151 at $0460 |
| 4 | bank 6 at $4000 | 12 | Souper |
| 5 | banked RAM, two 16 KiB banks | 13 | bankset |
| 6 | POKEY at $0450 | 14 | halt-banked RAM |
| 7 | Fractalus mirror RAM, 2 KiB at $4000 | 15 | POKEY at $0800 |

Some bits cannot hold together. They are resolved in MAME's order, and `MUHTARI_CART_WARN_CART_TYPE_CONFLICT` says
one was:

1. More than one of Fractalus, Absolute, Activision, bankset and Souper is a conflict; the last in that list wins.
2. Activision or Absolute clears bits 0-7.
3. ROM at $4000, bank 6 or banked RAM without SuperGame sets SuperGame.
4. Except on BankSet, POKEY at $4000 is dropped beside RAM, bank 6 or banked RAM at $4000. Beside ROM at $4000 it stays, as a
   write-only POKEY, which is no conflict.
5. RAM at $4000 is dropped beside ROM at $4000, bank 6 or banked RAM.
6. ROM at $4000 is dropped beside bank 6 or banked RAM.
7. Bank 6 is dropped beside banked RAM.

### The v4 block

A version 4 header's block at bytes 64-69 replaces the cart type's board, RAM and sound when it validates and its
board fits the body (see Geometry). It validates when the mapper is at most 4, the audio word uses only bits 0-5
with a POKEY code of at most 5, the IRQ word only bits 0-2, and the options name a device the mapper has with every
other option bit clear:

| Device code | Linear (bits 0-1) | SuperGame (bits 0-2) | Read as |
|---|---|---|---|
| 1 | 16K RAM | 16K RAM | 16 KiB RAM at $4000 |
| 2 | 8K EXRAM/A8 | 8K EXRAM/A8 | the Fractalus mirror RAM |
| 3 | 32K EXRAM/M2 | 32K EXRAM/M2 | halt-banked RAM |
| 4 | | EXROM | ROM at $4000 |
| 5 | | EXFIX | bank 6 at $4000 |
| 6 | | 32K EXRAM/X2 | banked RAM |

The specification names these options without specifying their wiring. Linear/A8 with 32 KiB ROM is accepted
as the physical 2 KiB Fractalus board described below; the name “8K EXRAM/A8” does not establish 8 KiB SRAM.
Valid SuperGame/A8 and BankSet/A8 remain unsupported, even when the v3 header names a supported board;
they do not fall back to v3. Malformed reserved v4 bits retain the ignored-block warning and v3 fallback.
A hash match retains its existing override precedence. M2 is supported on BankSet only; X2 uses the cartridge notes'
banked-RAM interpretation (section 1.1). The audio POKEY codes are 1 at $0440, 2 at $0450, 3 at both, 4 at $0800 and 5 at $4000. The other
mappers take no device. Otherwise the cart type applies and `MUHTARI_CART_WARN_HEADER_V4_IGNORED` is set. Ports, TV,
save and XM always come from bytes 55-63.

### Warnings

A defect the probe accepts sets a bit in `warnings`:

| Bit | Set when |
|---|---|
| `HEADER_V4_IGNORED` | a version 4 block does not validate, or its board does not fit the body |
| `HEADER_CORRECTED` | a list entry matches the ROM bytes and its board, RAM or sound differs from the header's |
| `VERSION_ABOVE_4` | the version byte is above 4 |
| `SIZE_FIELD_MISMATCH` | the ROM size differs from the bytes after the header |
| `TITLE_NONPRINTABLE` | a title byte before the first NUL is outside $20-$7E; it is shown as `?` |
| `UNKNOWN_PORT` | a controller code is above 12; that port is reported as none |
| `LEGACY_SAVE_BIT` | save bit 2 is set; it is read as the HSC |
| `XM_VALUE` | the XM byte is neither 0 nor 1; it still asks for the XM |
| `RESERVED_NONZERO` | a reserved byte or bit is set |
| `CART_TYPE_CONFLICT` | cart-type bits conflict, resolved as above |
| `ACTIVISION_LAYOUT_ASSUMED` | explicitly declared Activision content has no hash match; OM layout is assumed |

The title keeps at most 32 bytes, drops trailing spaces and is NUL-terminated in the 36-byte field. Magic padded with
spaces is common, the 7800basic tools write it, and sets nothing. Region is PAL when TV bit 0 is set, NTSC otherwise.

## Probe order

1. The arguments, the size tag and the size cap, before any byte is hashed.
2. **The A78 magic.** A file that ends inside the header, or right after it, is truncated, except that a ROM size of
   0 is invalid. The header is parsed, and the cartridge maps min(ROM size, bytes after the header). Those bytes
   are looked up in the 7800 list as the Hash list section describes; a match to an entry that is not a cartridge (the HSC ROM, the XM, the
   XBoard) is invalid, and any other match replaces the board, RAM and sound and makes the source the hash, never
   the ports, nor the region unless TV bit 2 (multi-region) leaves the header naming none (see Hash list). Then a
   refused board is reported, and the geometry is checked: a body that fails it is truncated when the ROM size is
   larger than the bytes present, and invalid otherwise. A short body that fits its board loads as the bytes present.
3. **The 7800 list**, for an image without the magic, by the whole image, as for a header. The entry gives the board, RAM,
   sound and region (PAL for a PAL-only entry, else NTSC), and port 1 is a light gun for a light-gun entry, ProLine
   otherwise; port 2 is ProLine. The image must fit the entry's board geometry or is invalid.
4. **The 2600 list**, by the first 8 bytes of the same SHA-1: a 2600 image.
5. **The footer test** below: a headerless 7800 image, linear up to 48 KiB and SuperGame above, which must fit that
   board's geometry or is invalid.
6. **The 2600 sizes**: a multiple of 2 KiB up to 64 KiB, 10,495 bytes, or a multiple of 8,448 bytes (Supercharger
   loads): a 2600 image.
7. Anything else is not a cartridge image.

A 2600 image reports only its kind, source, size and, for a list match, the match flag.

## Hash list

`src/cartdb.c` holds two lists generated from MAME's CC0 software lists, which `src/cartdb.h` describes:

- **The 7800 list.** One key per ROM chip, the chip's full SHA-1, sorted, pointing at an entry. An entry gives the
  board, board options, RAM, sound, its regions and a light-gun flag. A multi-chip entry also names a layout: the
  slice sizes of its image in address order, and which chip each slice holds (one chip may fill two slices).
- **The 2600 list.** The first 8 bytes of the SHA-1 of every 2600 ROM, sorted. Eight bytes keep the list at 12.8 KB
  instead of 32 KB. A false hit only refuses an image, and forging one needs a second preimage of 64 bits. The 7800
  keys stay full width, because a match overrides the header.

A body is looked up in a fixed number of SHA-1 passes, each over at most the body:

1. the whole body, matched against single-chip entries;
2. on a miss, each slice of every layout whose sizes add up to the body, matched when the slices are one entry's
   chips in the layout's order;
3. on a miss at exactly 128 KiB, the body again with each 16 KiB bank's 8 KiB halves swapped, fed to SHA-1 in that
   order without a copy. Activision boards come dumped both ways (cartridge notes, section 1.4), and only an
   Activision entry counts for this pass.

The slice and swap hashes are computed at run time, not listed: SHA-1 does not compose, so a whole-image key cannot
be derived from per-chip keys, nor a swapped key from a straight one.

A match overrides the header's board, board options, RAM and sound, sets `MUHTARI_CART_HASH_MATCH`, makes the
source `MUHTARI_SOURCE_HASH`, and sets `MUHTARI_CART_WARN_HEADER_CORRECTED` when the header said otherwise. It never
changes the controllers. The region comes from the header, from the entry when the header sets TV bit 2
(multi-region) and so names none, and otherwise NTSC. A headerless match takes the entry's region (PAL for a
PAL-only entry) and puts a light gun on port 1 for a light-gun entry, ProLine elsewhere.

Entries that are not cartridges stay in the list, so an image matching one is refused as invalid: the High Score
Cartridge ROM, listed both alone and inside the XM (its one duplicate key resolves to the first entry), and any XM or
XBoard entry. The test program links `tests/cart/test_cartdb.c` in place of the bundled lists, with keys for images
built in memory, and `cart.identify.bundled_has_no_test_entries` fails if any of its keys appears in `src/cartdb.c`.

## The footer test

The NTSC 7800 BIOS starts a cartridge in 7800 mode only when its last 8 bytes, $FFF8-$FFFF, pass three checks; it
falls back to 2600 mode otherwise (cartridge notes, section 1.5). The probe applies them with the region bit ignored:

- $FFF8's high nibble is $F.
- $FFF9's low nibble is 3 or 7, and its high nibble, the page where the signed area starts, is at least $4 and at or
  below the reset vector's page.
- The reset vector at $FFFC-$FFFD is neither $0000 nor $FFFF.

## Geometry

The body sizes each board this library runs accepts:

| Board | Body sizes |
|---|---|
| Linear | a multiple of 4 KiB from 4 KiB to 48 KiB, or exactly 64 KiB, of which the top 48 KiB is mapped |
| SuperGame | a multiple of 16 KiB from 32 KiB (2 banks) to 1 MiB |
| SuperGame with ROM at $4000 (SG9) | (2^n + 1) x 16 KiB up to 1 MiB: 48, 80, 144, 272 or 528 KiB |
| Absolute | exactly 64 KiB, no board options or cartridge RAM |
| Fractalus | exactly 32 KiB ROM and 2 KiB physical RAM, no board options |
| Activision | exactly 128 KiB, no board options or cartridge RAM |
| BankSet | equal CPU-then-MARIA halves of 32, 48, 52, 128, 256 or 512 KiB; at most 1 MiB total |
| Souper | exactly 512 KiB ROM and 32 KiB volatile EXRAM |

The evidence is MAME's 7800 list, which gives these ROM sizes per slot:

| Slot | Sizes (entries) |
|---|---|
| linear (`a78_rom`) | 16 KiB (27), 32 KiB (57), 48 KiB (24), 64 KiB (11) |
| linear with POKEY (`a78_pokey`) | 16 KiB (1), 32 KiB (4) |
| SuperGame (`a78_sg`, `a78_sg_pokey`) | 64 KiB (5), 128 KiB (41) |
| SuperGame with RAM (`a78_sg_ram`) | 64 KiB (2), 128 KiB (10) |
| SG9 (`a78_sg9`, `a78_p450_ta`) | 144 KiB (13) |

Every listed size fits. The list's smallest linear body is 16 KiB; the table also accepts 4 KiB steps down to 4 KiB,
so small homebrew loads. A rule too loose only loads more short images as the bytes present, while one too strict
refuses a working game. SuperGame banks are 16 KiB, and the SG9 rule generalises the 144 KiB board to 2^n + 1 banks
as MAME and MiSTer do (cartridge notes, sections 2.1 and 7). A size outside the table is refused: as truncated when
the header claims more bytes than the file holds, as invalid otherwise.

## Cartridge audio access

Declared POKEY registers repeat every 16 bytes over $4000-$7FFF or $0800-$0FFF;
$0450-$045F selects the primary chip and $0440-$044F the secondary chip,
including the dual-chip declaration (cartridge notes, section 2.1).
Probe preserves the normalized sound declaration. An XM that declares the
cartridge $4000 chip installs it as the primary in slot 0 and always decodes
it; the XM $0450 chip is not installed and $0470 bit 4 never gates the
cartridge chip. When a RAM window is enabled over $4000, the POKEY register and the XM RAM byte both take the write,
a read returns the RAM byte, and this two-device decode is a selected compatibility policy, not a measured one.
Loading refuses multiple primary locations; XBoard + $4000,
XM + $0800 and XM + $4000 + $0440 stay refused, and accepted content has at
most one primary and one secondary.
CPU writes select POKEY before board RAM or ROM; BankSet also applies its independent memory write. CPU reads select readable
RAM or overlapping linear, Absolute or Activision ROM, EXROM or EXFIX before a write-only $4000 POKEY;
otherwise POKEY answers. Peeks and MARIA fetches always observe board memory
or open bus, without clocking or reading POKEY registers.

The two fixed chip slots retain primary source IDs 2-5 and secondary IDs 6-9.
A lone $0440 chip uses secondary IDs and IRQ bit 1 while the mixer normalizes
for one actual chip. Only an accepted, validated v4 block supplies effective
IRQ bits 0-1; ignored blocks keep their raw probe fields but supply no wiring.
Reload and power cycle restore declared chip count and the boot clock origin.

## Boards

`MUHTARI_STATUS_OK` includes linear, Absolute, Activision, Fractalus, BankSet,
Souper and the SuperGame family: SuperGame, with RAM, SG9, bank 6 at $4000 and
banked RAM. Non-BankSet halt-banked RAM is reported with
`MUHTARI_STATUS_ERR_UNSUPPORTED_BOARD`. YM2151, Covox and ADPCM remain descriptive
probe metadata; executable load refuses these unimplemented audio requests before
allocation. Selecting expansion Off does not erase independent audio declarations.

### XBoard

XBoard has 128 KiB volatile RAM in eight 16 KiB banks. All writes at
$0470–$047F select the same control latch: bits 0–2 choose the bank, bit 3
enables the $4000–$7FFF overlay and bit 4 enables POKEY register decode at
$0450–$045F. Disabled RAM windows pass through to the cartridge. Bank/gate
changes retain stored bytes; power cycle zero-fills RAM and resets controls.
The console Reset input does not power cycle this hardware. The installed
POKEY keeps its clocks, timers, audio and IRQ identity while decode is off;
off-window stores are ignored. A declared $0450 uses that same chip, and a
declared secondary $0440 can coexist. Separate primary $4000/$0800 owners
and the unverified optional $0460 XBoard POKEY are outside this profile.

This map follows the permissively licensed XBoard implementation cited in
cartridge preparation section 2.1 (CART.20), not a new physical measurement.

The boards are one `switch` in `src/cart.c`, so the core keeps no table of function pointers. MARIA's fetches see the
same bytes as the CPU except for BankSet and XM during the shared electrically
selected MARIA interval.

### XM RAM/POKEY/HSC and declared YM

XM has sixteen physical 8 KiB RAM pages. Exact writes at $0470 use bits 5/6
to enable $4000–$5FFF/$6000–$7FFF independently. The low/high nibbles at
$0478 select their CPU pages; $047C selects the MARIA pages during the same
electrical HALT interval used by BankSet. Non-HALT MARIA reads and CPU peeks
retain the CPU pages. Each offset is bounded through $1FFFF. Disabled windows
reveal the cartridge, and mapper stores outside enabled overlays still work.
Power cycle clears the page and control latches and zero-fills physical RAM.

XM Auto physically provisions HSC at load unless the HSC override is Off.
$0470 bit 3 gates both $1000–$17FF SRAM and $3000–$3FFF firmware. Both start
hidden; save import is available before execution through the stable physical
battery span. Hidden writes do nothing. Gate changes retain bytes, pointer,
layout 1, firmware identity and generation. Power cycle retains attachment and
committed battery bytes/token while clearing volatile XM state; the console
Reset switch does not clear it. Standalone HSC remains always decoded.
Gating both HSC windows is a physical inference with medium confidence: the
reference implementation's always-on SRAM is explicitly a persistence
workaround, which this profile does not reproduce. The HSC stub
and supplied-firmware validation retain their documented limits.

This is an implementation-backed compatibility profile with medium confidence
for physical XM semantics, following the individually BSD-3-licensed `xm.cpp`
at a7800 revision `7a2afdc1ea08` (cartridge preparation, CART.22). The original
developer specification remains unavailable. Bits 0–2 at $0470, $0471/$0472
and neighboring aliases have no implemented effect. Bit 7 gates the separately
qualified [YM2151 digital profile](ym2151.md) at $0460/$0461; its clock, IRQ,
mono gain and evidence limits are documented there. Absent register reads
retain open bus. ROF aliases, internal BIOS/top-slot switching, flash, PIA,
flat 48 KiB mode, protection, sticky locks and PAL firmware selection remain
unavailable. Probing them produces no synthetic service or detection behavior.

### BankSet

The image contains equal CPU and MARIA ROM sets in that order. The complete
accepted matrix is below; sizes are per set, with twice that many image bytes.

| Per-set ROM | No RAM | Shared 16 KiB RAM | HALT-selected 32 KiB RAM |
|---|---|---|---|
| 32 KiB | yes | yes | yes |
| 48 KiB | yes | refused | refused |
| 52 KiB | yes | refused | refused |
| 128 KiB | yes | yes | yes |
| 256 KiB | yes | yes | yes |
| 512 KiB | yes | yes | yes |

Linear 32, 48
and 52 KiB sets end at $FFFF, beginning at $8000, $4000 and $3000. Switched
128, 256 and 512 KiB sets use 16 KiB banks: $4000 holds the second-last bank,
$8000 the selected bank and $C000 the last bank of the selected set. One shared
register starts at zero; stores at $8000–$BFFF select modulo the per-set bank
count. Peeks retain the CPU view and change neither time nor the register.

All six sizes accept no RAM. The 32/128/256/512 KiB sets also accept declared
shared 16 KiB or HALT-selected 32 KiB RAM; 48/52 KiB sets refuse RAM. Omission
creates none. A8, X2, EXROM and EXFIX combinations are unsupported. Odd,
unsupported or header/body-mismatched BankSet sizes refuse before allocation;
a valid unsupported v4 declaration cannot fall back to stale v3 metadata.

The BankSet wiki (cartridge notes section 2.1) documents through 128 KiB per
set and describes HALT RAM. The 256/512 KiB sizes and shared RAM support are
producer/emulator extensions, not measured cartridge capacities or identical
physical boards. The time-aware bus path selects MARIA memory from the actual
second phi2 fall after HALT falls until its release; the c1 CPU store commits
before selection changes at that same edge. Non-HALT VBE reads and peeks retain
the CPU view. The first fetch cannot precede c2. For fast/fast, fast/slow,
slow/fast and slow/slow c0/c1 pairs, second falls are 8/9/10/11 ticks and first
fetches are 8/10/10/12 ticks after HALT fall. This slow-edge causal fit is derived,
not measured; the absolute line-reset deadline stays fixed. See
[bus timing](bus.md#halt) for the fit and independent timing controls.

Shared RAM is one 16 KiB span at $4000–$7FFF for both readers. HALT RAM has
two physical 16 KiB halves: CPU stores at $4000–$7FFF update the CPU half;
CPU stores at $C000–$FFFF redirect to the MARIA half, while reads there
remain ROM. MARIA reads its half at $4000–$7FFF only during the electrical
interval. A write-only $4000 POKEY also receives stores without consuming the
BankSet memory effect. `MUHTARI_MEMORY_CART_RAM` exposes all 16384 or 32768
physical bytes, zero-filled on load/power cycle and stable until successful
replacement or destroy. Refused loads preserve the pointer and every byte.

A 52 KiB set overlaps HSC ROM at $3000–$3FFF. Effective HSC
attachment is refused before allocation, including Auto metadata and supplied
firmware and initially hidden XM Auto; explicit HSC Off removes the conflict.
MEN/BIOS decode retains bus priority over cartridge memory. Enabled expansion
RAM overlays take priority over cartridge RAM/ROM; disabling them reveals the
underlying bytes. Bank stores at $8000–$BFFF and redirects at $C000–$FFFF remain
outside those overlays. CPU audio decode precedes ordinary cartridge storage;
BankSet preserves its independent memory write beside the write-only POKEY.

The owned `bankset32n` through `bankset512h` diagnostic variants exercise all
fourteen accepted geometries, tagged endpoints, all 256 selector values and
shared/HALT stores. Their independently derived numeric records live in
`tests/diag/expected.csv`; unequal CPU/MARIA graphics, ownership and host audio
checks supplement those records. These checks establish the selected model,
not universal gameplay or measured hardware accuracy.

### Souper

The selected software profile accepts a 512 KiB ROM body and owns 32 KiB of
volatile EXRAM per cartridge instance. A version 3 header selects it with cart
type bit 12; a valid version 4 block selects mapper 4 with options zero. Other
mapper options, unsupported audio declarations and mismatched or extra payload
bytes are refused before the running cartridge changes. Existing POKEY metadata
is parsed by the common loader; this profile adds no Souper-specific POKEY
wiring, and `$8007` does not queue BupChip audio.

For either declaration, the A78 ROM-size field must equal the complete body
length, and both must be exactly 512 KiB. A declared body longer than the
available bytes is truncated; a shorter declaration with trailing bytes, or
any other body size, is invalid. When v4 explicitly names mapper 4, invalid
options, audio or geometry refuse that declaration instead of selecting a
geometry-compatible v3 fallback; other valid v4 board declarations retain
their usual precedence.

At load and power cycle, EXRAM and mapper latches are zeroed. Writes anywhere in
`$8000–$FFFF` select a register by the low three address bits; reads never write
a register. Register 0 selects the low five bits of the 16 KiB `$8000–$BFFF` ROM
bank, while `$C000–$FFFF` remains the final ROM bank. Registers 1 and 2 retain
the complete character A/B selectors. Register 3 independently selects MARIA
fetch trapping (bit 0), character mapping (bit 1), and segmented EXRAM (bit 2).
Registers 4 and 5 select the video and data 4 KiB EXRAM pages from their low
three bits. Register 6 is undefined; register 7's BupChip command is outside
this mapper-only profile and has no audio effect.

CPU reads expose the first 16 KiB of EXRAM at `$4000–$7FFF` in flat mode. With
segmentation enabled, `$4000–$5FFF` remains on the first 8 KiB, and the
independent register 4/5 pages appear at `$6000–$6FFF` and `$7000–$7FFF`.
MARIA uses the same CPU window for `$4000–$7FFF`. When character mapping is
enabled, MARIA sees the final ROM bank at `$8000–$9FFF` and selected character
ROM at `$A000–$BFFF`; address A12 aliases, and address A7 chooses selector A or
B. Selector bits 7..1 supply ROM address bits 18..12, address bits 11..8 are
preserved, selector bit 0 supplies bit 7, and address bits 6..0 are preserved.
When fetch trapping is enabled, MARIA's `$C000–$FFFF` window uses the selected
CPU EXRAM view; the CPU still reads fixed ROM there. The controls combine
independently. These view rules follow the public software map and development
description gathered in cartridge preparation (CART.25/CART.42), not a
calibrated physical measurement or a Rikki & Vikki compatibility claim.

The zero-filled EXRAM power-on behavior is an explicit emulator policy because
physical EXRAM startup is not established. The console Reset input is a
software-readable switch and does not clear Souper latches or EXRAM; a power
cycle resets the latches and zero-fills EXRAM. The owned diagnostic uses
generated images and literal mapper observations through the library, runner
and loaded module. Those results establish conformance to this selected
software model, not physical hardware accuracy, BupChip audio, or retail-game
compatibility.
Souper snapshots use format 3 / behavior revision 8 and include all five mapper
latches plus every EXRAM byte, including hidden pages. Restore validates the
complete payload before changing the instance and reuses its existing EXRAM
allocation. Other installed topologies keep their legacy format 1 / revision 6
or YM format 2 / revision 7 bytes and identities.

### Linear

The ROM ends at $FFFF: a 16 KiB ROM starts at $C000, a 48 KiB one at $4000. Below its start nothing drives the bus, and
a read returns the open-bus byte (`docs/hardware/bus.md`, Open bus). A write changes nothing. A linear header that asks
for RAM gets it at $4000-$7FFF, in place of any ROM there (cartridge notes, section 2.1).

### SuperGame

The ROM is banks of 16 KiB. $C000-$FFFF holds the last bank. $8000-$BFFF holds the bank the register selects, and a
write anywhere in $8000-$BFFF sets the register. At power-on and after a power cycle the register is 0. $4000-$7FFF
depends on the board:

| Board | $4000-$7FFF | $8000-$BFFF after writing v |
|-------|-------------|-----------------------------|
| SuperGame | the second-to-last bank | bank v mod banks |
| with RAM | 16 KiB of RAM | bank v mod banks |
| bank 6 | bank 6 mod banks | bank v mod banks |
| SG9, 2^n + 1 banks | bank 0 | bank 1 + (v mod 2^n) |
| banked RAM | RAM half (v >> 5) & 1 of 32 KiB | bank v mod banks |

Sources: cartridge notes, section 2.1; the 144 KiB board is 9 banks and generalises to 2^n + 1. The board ROMs below
read each layout.

**Hostile input.** A bank number never indexes the ROM raw: every one is reduced modulo the bank count, so a write of
any value selects a bank that exists. A RAM index is masked with `ram_size - 1`, a power of two, so no header can
make a read or write leave the RAM (cartridge notes, section 7). A list entry for an 8 KiB-RAM game gives 8 KiB, which
the mask mirrors over $4000-$7FFF.

### Activision

Activision accepts exactly 131,072 ROM bytes. The installed representation is
OM, matching the bundled software list. Each 8 KiB CPU window uses this image
offset, plus the address within that window:

| CPU window | OM image offset |
|---|---|
| $4000-$5FFF | $18000 |
| $6000-$7FFF | $1A000 |
| $8000-$9FFF | $1C000 |
| $A000-$BFFF | bank × $4000 + $2000 |
| $C000-$DFFF | bank × $4000 |
| $E000-$FFFF | $1E000 |

CPU writes at $FF80-$FF8F select address bits A2-A0; data is ignored. Reads,
MARIA fetches and peeks never select a bank. Other writes leave the latch
alone. The switched $A000/$C000 halves are reversed within each OM bank.
Declared audio keeps its established write priority; overlapping ROM at
$4000 remains readable while the POKEY there is write-only.

The [bankswitching guide, revision 391](https://7800.8bitdev.org/index.php?title=ATARI_7800_BANKSWITCHING_GUIDE&oldid=391)
and cartridge preparation sections 1.4 and 2.1 supply the map and layout evidence.
$FF88-$FF8F decoding and bank-zero startup on load/power cycle are selected
compatibility/profile policies, not new cartridge measurements.

Only an Activision hash match in the half-swapped lookup pass authorizes
swapping each 16 KiB bank's 8 KiB halves while copying the new private ROM.
The supplied bytes remain unchanged, including when reloaded. A direct or
slice match needs no conversion. The descriptive
`MUHTARI_CART_ACTIVISION_HALF_SWAPPED` flag records identified input orientation
for headered and headerless content. Probe and host hashes retain their raw
supplied-image meanings; they never hash the normalized private copy.

An unknown image explicitly declaring Activision uses assumed OM and reports
`MUHTARI_CART_WARN_ACTIVISION_LAYOUT_ASSUMED`. An unknown headerless image
retains the ordinary footer/size fallback; 128 KiB alone never identifies this
board. Modified AM dumps without an authorized match must be converted
externally. Neither a filename nor trial execution detects orientation.

### Absolute

An Absolute cartridge has exactly 65,536 ROM bytes. The CPU window $4000-$7FFF
holds image offsets $0000-$3FFF (bank zero) or $4000-$7FFF (bank one).
$8000-$FFFF always holds the same-numbered image offsets, the fixed upper
32 KiB. CPU reads, MARIA fetches and peeks agree and never select a bank.
Only a CPU write at $8000 selects: D0 chooses zero; otherwise D1 chooses one;
otherwise the previous bank remains. Values 0/1/2/3 therefore mean retain/zero/one/zero,
and higher data bits are ignored. Audio decoding still takes writes first.

The [bankswitching guide, revision 391](https://7800.8bitdev.org/index.php?title=ATARI_7800_BANKSWITCHING_GUIDE&oldid=391)
establishes the windows and leaves unusual write values uncertain. The exact
$8000 decoder and D0 precedence follow the implementation evidence collected
in the cartridge preparation, section 2.1, as selected compatibility policies.
Bank-zero startup on load and power cycle is the deterministic profile. These
policies are not new cartridge measurements. Console RESET input remains a
switch read by software; it does not power-cycle the board.

Behaviour revision 3 first made this board executable. The current public API
is 8, ABI 1 and latest behaviour revision 9. The disposable Absolute
tracer copies a version-1 numeric mailbox from fixed ROM and replaces its
record with a real $4000 read: the independently selected bank-zero tag $5A
must report value 90. The library, runner and actual libretro module validate
the same mailbox, with no inference from frame hashes.

### Fractalus

The board maps exactly 32 KiB ROM at $8000-$FFFF and exactly 2,048 physical
RAM bytes across $4000-$7FFF. Adjacent 256-byte pages alias: $4000/$4100
hold physical block zero, $4200/$4300 block one, through $4E00/$4F00 block
seven. Those page pairs repeat at $5000, $6000 and $7000. Each physical byte
has eight CPU aliases. A8 and the upper mirror bits are disconnected; the
physical index is `((address & $0E00) >> 1) | (address & $00FF)`, rather than
masking the uncompressed CPU offset with 2047. CPU, MARIA and peek agree.
Writes use the same physical index, with declared audio writes taking priority.

The [bankswitching guide, revision 391](https://7800.8bitdev.org/index.php?title=ATARI_7800_BANKSWITCHING_GUIDE&oldid=391)
describes the 2 KiB and adjacent-page aliases. Mirrors above $4FFF follow the
implementation evidence collected in the cartridge preparation, section 2.1,
as a selected compatibility policy. Zero-filled volatile RAM at load and power
cycle is the deterministic profile, not a new hardware measurement. The A8
metadata label supplies no evidence for physical 8 KiB SRAM or a switched
SuperGame/A8 board. Core bus aliases do not imply complete achievement visibility;
host descriptors have their own documented limits.

Independent page-pair tests cover all 16,384 addresses and all 2,048 physical
locations with multiple patterns. An owned disposable CPU program writes $5A
through $4107 and reads it through $7007, writes $A6 through $4207 and reads it
through $6307, then reads $4007 to require the original $5A. Its three numeric
observations are therefore 90, 166 and 90, derived from the page pairs before
execution. These checks establish memory semantics, without claiming retail
playability or cartridge measurements.

## HSC

The High Score Cartridge pass-through provides 2,048 SRAM bytes at $1000-$17FF
and 4,096 ROM bytes at $3000-$3FFF, without reset vectors. Detection reads
$C6 at $3900 and $FE at $3904 (cartridge preparation §4.1, CART.06).
CPU reads/stores, MARIA fetches and side-effect-free peeks use the same installed
arrays after the bus applies MEN/BIOS selection. Existing audio decode still
takes CPU reads and writes first. No HSC means these windows retain their
existing board/open-bus owners; disabled MEN never creates an HSC alias.

New HSC SRAM is FF-filled, without formatting. A changed CPU store increments
the instance's uint64 battery equality token; same-value stores, reads and peeks
do not. Power cycle preserves SRAM and the token. Successful replacement load
starts a new FF baseline; rejection leaves installed storage and execution intact.

Optional user firmware is copied only at exactly 4,096 bytes. SHA-1
`a3af676991391a6dd716c79022d4947206b78164` identifies the canonical image
(cartridge preparation CART.06/CART.18/CART.40). Unknown supplied firmware is
accepted with a warning; missing detection bytes warn independently. It has
no BIOS vector validation. No Atari firmware is distributed.

Without firmware, the installed ROM is FF except the two C6/FE signatures and
an RTS ($60) at each of the seven entry points, $3FEB to $3FFD in steps of
three (cartridge preparation §4.1). Software that finds the signatures calls
those entry points as subroutines and gets control back. The bare return is
muhtari's own choice, not the firmware's or any documented hardware's
behaviour: registers and flags are left as they were, and no routine formats
SRAM, records a score or shows a screen, so software that expects those
results can show wrong high scores. Software that writes the SRAM itself can
save. There are no firmware traps. Supplied ROM and this stub are visible
through the same read-only query and hardware windows.
See [embedding](../embedding.md#battery-storage-and-hsc-firmware) for ownership,
load-time controls, stable raw layout and clean host import.

## Loading

`muhtari_load` first identifies the image as `muhtari_probe` does, then validates
effective hardware, firmware and sound topology. A descriptive successful probe
does not guarantee a successful load: unsupported devices and conflicting
attachments can refuse before allocation. Rejection or allocation failure leaves
the live machine unchanged. An accepted image's mapped bytes, `rom_size` of them
from after the header when there is one, are copied into one allocation through the instance's allocator, which
replaces any cartridge loaded before; `muhtari_destroy` frees it. A board with RAM gets its ROM followed by its
cartridge RAM, `ram_size` bytes, followed by 131,072 expansion bytes when installed,
in the same checked allocation. A load allocates once and running allocates
nothing. Volatile RAM starts zeroed, and a power cycle zeroes it again; battery
storage has the separate retained lifetime described above.

## The board ROMs

Three diagnostic ROMs, built like the others (`docs/emulation-tests.md`, diag), read the bytes each board puts at
fixed addresses and report them through the mailbox and on the results screen. Each bank of each ROM starts with its
own number, so a read of a window's first byte names the bank in it. Every value below follows from the board rules of
cartridge notes, section 2.1, and is in `tests/diag/expected.csv` before the ROM first runs. The source is `guide`.
Record n has test id n and is the n-th row for its ROM.

| ROM | Mailbox id | Board | Records, in order |
|-----|------------|-------|-------------------|
| `tests/diag/linear16.s` | 4 | linear, 16 KiB at $C000 | 4: `c000`, `at_4000`, `at_8000`, `at_bfff` |
| `tests/diag/bank6.s` | 5 | SuperGame, 8 banks, bank 6 at $4000 | 12: `power_on`, `at_4000`, `at_c000`, `sel_0` to `sel_7`, `sel_11` |
| `tests/diag/sg144.s` | 6 | SuperGame 144K, 9 banks, bank 0 at $4000 | 12: `power_on`, `at_4000`, `at_c000`, `sel_0` to `sel_7`, `sel_9` |

The `modes` ROM is a plain SuperGame board of 4 banks; its `at_4000` reads bank 2, the second-to-last
(`docs/hardware/maria.md`, The modes ROM).

**linear16.** The 16 KiB ROM ends at $FFFF, so it starts at $C000, whose byte is $16: `c000` = 22. Nothing drives
$4000-$BFFF. A read there returns the open-bus byte (`docs/hardware/bus.md`, Open bus), and the last byte on the bus
before `LDA abs`'s read is the operand's high byte. So `LDA $4000` gives `at_4000` = $40 = 64, `LDA $8000` gives
`at_8000` = $80 = 128 and `LDA $BFFF` gives `at_bfff` = $BF = 191. A ROM mirrored there would give $16 or a code
byte instead.

**bank6.** 128 KiB is 8 banks. Before any write the bank register is 0, so `LDA $8000` reads bank 0: `power_on` = 0.
With the bank-6 option $4000 holds bank 6, `at_4000` = 6, and $C000 holds the last bank, `at_c000` = 7. Each test
then writes v to $8000 and reads $8000, which shows bank v mod 8: `sel_0` to `sel_7` give 0 to 7, and `sel_11`,
v = 11, gives 3.

**sg144.** 144 KiB is 9 = 2^3 + 1 banks. Bank 0 is fixed at $4000, `at_4000` = 0, and bank 8 at $C000, `at_c000` =
8. $8000 shows bank 1 + (r mod 8) for the register r. The register is 0 at power-on, so `power_on` = 1. Writing v
gives 1 + (v mod 8): `sel_0` to `sel_7` give 1 to 8, and `sel_9` gives 2.
