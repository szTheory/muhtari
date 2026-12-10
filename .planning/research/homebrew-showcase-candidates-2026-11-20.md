# Atari 7800 showcase and replay candidates

**Research date:** 2026-11-20

**Scope:** First-party evidence for a small set of homebrew titles that could support a Muhtari visual showcase or repeatable gameplay recording.
**Confidence:** HIGH for creators' stated release paths, cartridge features and public award results; LOW for reuse rights where no license was published. The award evidence is community-voted recognition, not professional game criticism. No ROMs were downloaded or run, and no screenshots or video were acquired.

## Candidates

### Dragon's Havoc — Atari 7800

- **Recognition and visual evidence:** Winner of Atari 7800 Best Homebrew (Original) in the fifth Atari Homebrew Awards, voted on 2022 games and announced in February 2023; the organizers published the [results](https://forums.atariage.com/topic/347449-5th-annual-atari-homebrew-awards-voting-information-discussion/). AtariAge's product page provides creator-attributed screenshots and describes seven stages, scrolling outdoor areas, indoor sections and dragon boss fights. These make the free demo a strong first visual-showcase probe. The store page currently lists three customer reviews; those are user reviews, not independent press coverage. ([product page](https://store.atariage.com/products/dragons-havoc-atari-7800))
- **Gratis access and path:** Yes, a creator-posted demo is downloadable from the [developer's AtariAge thread](https://forums.atariage.com/topic/307013-dragons-havoc-side-scrolling-shooter-cartridge-available-for-purchase-and-demo-available-for-download-in-thread/). The thread says this tour build reaches stage 6-1 with stage select enabled; it is not the complete retail game. The full cartridge is sold separately.
- **ROM rights:** No ROM license or permission to redistribute the demo was found. Free download is not redistribution permission.
- **Screenshot/video rights:** The creator thread and store page show game imagery, but neither page states a reuse license. Unknown; do not treat the visible media as cleared for Muhtari GIFs.
- **Muhtari profile and uncertainty:** Product specs say 48K, 1–2 players and ProLine controllers, making it a likely plain linear-ROM/TIA baseline; the ROM header and exact demo profile remain unverified. Muhtari supports linear ROMs through 48 KiB and ProLine input ([cartridge guide](../../docs/hardware/cartridge.md)). No replay-seed or determinism statement was found.

### Cartesian Chaos — Atari 7800

- **Recognition and visual evidence:** Runner-up for Atari 7800 Best Homebrew (Original) in the same fifth Atari Homebrew Awards, voted on 2022 games and announced in February 2023 ([results](https://forums.atariage.com/topic/347449-5th-annual-atari-homebrew-awards-voting-information-discussion/)). The creator's [final release post](https://forums.atariage.com/topic/342694-cartesian-chaos-final/) describes a grid-based shooter, color-coded speed, and a 160A graphics mode; the post includes the final A78/BIN builds. This is a compact, contrasting candidate for a visually legible short run.
- **Gratis access and path:** Yes. The author attaches the final 32K build to the release post.
- **ROM rights:** No license or redistribution grant was found in the creator's post. The public attachment establishes a download path only.
- **Screenshot/video rights:** No reuse terms found for images in the release post or for newly captured gameplay. Unknown.
- **Muhtari profile and uncertainty:** Creator-stated 32K, 160A, TIA sound and joystick controls suggest an uncomplicated linear/TIA profile; verify header/controller flags before selecting it. The creator labels the final build, but no replay format, randomness controls or determinism claim was found. Muhtari supports linear ROMs through 48 KiB ([cartridge guide](../../docs/hardware/cartridge.md)).

### BOMB MAN 7800 — Atari 7800

- **Recognition and visual evidence:** No award or independent review was located. The [creator's release post](https://forums.atariage.com/topic/394717-new-game-bombman-7800/) describes four arenas (Foundry, Ice, Conveyor and Warp), bombs, crates, power-ups and player/bot matches; its trailer shows the arena and bomb/power-up action. This is a good candidate for short matches with a repeatable solo setup, but gameplay determinism is unverified.
- **Gratis access and path:** Yes. The author says it is free on [itch.io](https://loktar.itch.io/bombman7800), playable in the browser, and attaches separate TIA and POKEY A78 builds in the release thread.
- **ROM rights:** No license or redistribution grant was found in the creator's post. Free access, including browser play, does not grant permission to host the ROM.
- **Screenshot/video rights:** The creator's trailer is evidence of appearance, not a reuse grant. No separate media license was found; GIF permission is unknown.
- **Muhtari profile and uncertainty:** The author identifies an optional POKEY window at `$0450`; their browser build uses the TIA version because the ProSystem browser core they used lacks that POKEY mapping. They also say the POKEY build has only been tested in emulation. Muhtari supports POKEY-at-`$0450` as a cartridge audio option ([cartridge guide](../../docs/hardware/cartridge.md)); exact ROM board/header profile, real-hardware status and deterministic bot behavior still need confirmation.

### Rikki & Vikki — Atari 7800

- **Recognition and visual evidence:** The [official 2019 awards ceremony](https://www.youtube.com/watch?v=P_5h4plwYo8&t=32m19s) has an Atari 7800 Best Homebrew results segment, but placement could not be verified from accessible official text, so no win is claimed here. The [developer's announcement and FAQ](https://forums.atariage.com/topic/285896-rikki-vikki/) includes a trailer and describes the two-character puzzle/action game; the developer says the footage was captured from a real 7800.
- **Gratis access and path:** No standalone 7800 ROM is offered. The developer says the game data is included with the paid Windows version and that the 7800 cartridge was a paid release. Current product availability was not verified; the developer linked the PC purchase through Steam/Humble.
- **ROM rights:** The developer explicitly says there will be no standalone ROM release. No ROM redistribution license was found; the purchased Windows bundle is not permission to rehost its files.
- **Screenshot/video rights:** The developer's trailer and game imagery have no reuse terms in the announcement. Unknown.
- **Muhtari profile and uncertainty:** This is a high-end visual reference but a poor low-friction ROM candidate: the developer identifies a 512 KiB Souper mapper plus a custom BupChip music processor. Muhtari implements the Souper memory map but does not generate BupChip audio ([cartridge guide](../../docs/hardware/cartridge.md#souper)). Reproducing its full audiovisual presentation would need BupChip support or separate permission to use cleared media; the current purchase path also needs rechecking.

## Permission needed before hosting

For any ROM, get explicit written permission from the rights holder to redistribute the exact binary through the intended site or repository; a free download or in-browser play option is not enough. Muhtari's [asset policy](../../ASSET_POLICY.md) also bars adding game ROMs to the repository except for specifically licensed, admitted fixtures.

For a GIF or video, get permission covering the game imagery and any included audio, separately from ROM permission, with the intended platform and attribution terms clear. A self-recorded capture still contains the game's copyrighted audiovisual material. Commercial YouTube clips are not automatically permission evidence, and a creator's public trailer is not a reuse license by itself.

## Selection note

Start with **Dragon's Havoc's free demo** for the strongest source-backed visual showcase; it has formal award recognition, creator-supplied screens, scrolling and boss variety, and a likely standard 48K profile. Use **BOMB MAN 7800** as the replay candidate because bots permit solo matches and the creator offers both TIA and POKEY variants; first establish the ROM profile and whether the same settings/input sequence reproduce a match. Treat **Cartesian Chaos** as the lighter TIA/linear fallback. None is cleared for hosting ROM bytes or gameplay GIFs yet.
