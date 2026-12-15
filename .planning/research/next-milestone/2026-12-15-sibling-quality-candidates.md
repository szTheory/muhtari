# Future Muhtari candidates from sibling emulators

Read-only review on 2026-12-15. The cited revisions establish what the
sibling repositories implement, test, or propose. Each transfer is a
hypothesis until exercised in Muhtari. No hardware, GUI or host test ran.

## Host-managed cheats

Muhtari marks cheats false in the generated libretro metadata and exports
empty cheat callbacks. Its frontend notes already document the memory-map
question for RetroArch-managed cheats. RetroArch documents both
frontend-handled memory edits and emulator-handled codes. RetroHQ
advertises cheats for its 7800 GameDrive. The latter establishes a 7800
precedent for the user experience. It gives no requirement to implement
that device or its format.
[Metadata](../../../libretro/muhtari_libretro.info.in) ·
[Adapter](../../../libretro/libretro.c) ·
[Host preparation](../../preparation/HOSTS-AND-INTEGRATION.md#2-retroachievements) ·
[RetroArch cheat guide](https://docs.libretro.com/guides/cheat-codes/) ·
[RetroHQ 7800 GameDrive](https://www.retrohq.co.uk/products/atari-7800-gamedrive-flash-cartridge)

Twentysixhundo `8cd38d0` deliberately leaves the libretro cheat callback
stubs empty and asserts them in its dynamic-library lifecycle harness
(`hosts/libretro/README.md`, `tests/libretro/dlopen_lifecycle.c`).
Admiral64 `3652921` (`integrations/libretro/admiral64_adapter.c`) and
Gamebloke `70b2f069` (`adapters/libretro/gamebloke_libretro.c`) also
export empty callbacks. These are implemented interface behaviors.

Start with one ROM-specific RAM edit in the frontend and an authored fixture
with an independently known effect. Qualify the address path and lifecycle
before changing the core. A request for exact Game Genie, Action Replay, or
GameDrive code compatibility would require a separately identified format
and a consumer reproducer. Default gameplay, saves, state continuation,
and achievement policy are acceptance concerns for any implementation.

## Input response and frame pacing

- LibFuturo `2ccbab43`, `docs/native-macos-host.md` and
  `src/macos-host/LFHostDiagnostics.m`: native macOS diagnostics report
  mean, p95 and maximum frame interval, core advance time, render latency
  and time from host input receipt to the next sample. Dropped audio is a
  separate counter. The metrics use host timestamps and exclude physical
  display and controller delays. The local planning tree had active edits;
  this is evidence for the existing diagnostics, not a new host acceptance.
- Playstead `30120af4`, `docs/coordination/libfuturo.md` and
  `docs/coordination/input-migration.md`: controller experience belongs to
  the player and device scheduling and presentation to the host. Its
  Phase 18 mapping work establishes a useful integration boundary; it
  does not provide a measured controller-to-display baseline.
- LibFuturo's `docs/nesturbator-profile.md` documents the Nesturbator
  frame boundary: pending input is sampled at the next positive advance,
  and an advance already in progress keeps its input. This is a comparison
  for contract clarity. Muhtari has its own VBLANK and legacy input semantics.
  [Muhtari input contract](../../../docs/embedding.md) ·
  [RetroArch latency guide](https://docs.libretro.com/guides/latency/)

Use an owned diagnostic and a qualified gameplay action to measure the
first guest-visible response frame with and without input. Record core
advance cost with the existing external timing tools and use a released
oracle or sourced hardware record for any emulated-timing discrepancy.
Revisit performance work if a repeated measurement shows a removable
delay. Host presentation and physical device measurements require their
own evidence and ownership.

## Diagnosis, delivery and test feedback

| Candidate | Sibling evidence and limits | Promotion trigger |
| --- | --- | --- |
| Shorten diagnosis of a stalled title | Twentysixhundo `8cd38d0`, `docs/deck-repro-triage.md`, documents a completed local replay and distinguishes guest status, first fault and host presentation. This does not establish physical playability or perceived A/V quality. | A real report that Muhtari's existing trace or movie cannot explain. Use the earliest divergent call or frame and capture the smallest useful source-qualified receipt. |
| Check upgrade and relocation from a consumer's perspective | Gabbaboy `620d0c39`, `docs/release.md`, separates installed-prefix relocation from testing the downloaded archive with external consumers. This is a documented procedure. Muhtari already has extracted-archive and latest-install checks. | A package, loader, exported interface, or platform change exposes an actual gap. Exercise a clean external consumer with the delivered artifact and include a failure control. |
| Improve test feedback with case coverage intact | Admiral64 `3652921`, `docs/maintainer-workflow.md` and `.planning/quick/261215-j9m-ci-efficiency-items-1-3/261215-j9m-SUMMARY.md`, documents focused checks and locally verified detection of missing, killed and dropped cases. Hosted validation was pending. | Comparable completed runs identify a dominant suite. Reuse Muhtari's CTest selection and inventories. Consider restructuring only when it preserves the exact checks and helps a measured critical path. |

Prefer the input-response baseline as the next discovery candidate. It
reuses the replay work, addresses a player-facing question independently of
host features, and can rule out core changes when the delay is elsewhere.
An actual save-loss, compatibility or install regression takes priority
over discretionary improvements.
