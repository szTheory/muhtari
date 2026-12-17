# Phase 58: Tune-up and compare titles - Context

**Gathered:** 2026-12-16
**Status:** Ready for planning

<domain>
## Phase Boundary

Record the maintenance decision from current CI, Release and scheduled Nightly
receipts. Run a short scripted play check on a few locally held titles from
distinct board types, on the runner and the released ProSystem reference. Rank
any differences and select one case for Phase 59, or none. No core change in
this phase.

</domain>

<decisions>
## Implementation Decisions

### Title set
Five pinned-list NTSC rows, held locally and matched by raw SHA-1:

| Row | Title | Board | Why |
| --- | --- | --- | --- |
| mspacmanu | Ms. Pac-Man | linear | widely played, simplest board |
| commandou | Commando | supergame, POKEY | banked ROM and POKEY |
| impmissu | Impossible Mission | supergame+ram | cartridge RAM |
| alienbrgu | Alien Brigade, joystick | supergame+rom_at_4000 | second banked layout |
| f18u | F-18 Hornet | absolute | a board no earlier title check played |

- Choplifter is excluded; its difference is already recorded.
- No Activision-board dump matching a pinned row is held. Record that gap.
- A title whose run is blocked in the reference is recorded as blocked and not
  silently replaced.

### Decided autonomously
- [Method] Q: "How is the reference run?" → Selected: "A disposable headless libretro host around the released ProSystem dylib, pinned by SHA-256, as in the v21.0 and v24.0 replays" — a local script, not committed.
- [Method] Q: "What input does each title get?" → Selected: "One fixed one-based call schedule per title that starts a game and then moves and fires, at most 1800 calls, fast boot, both difficulty switches at B" — a recorded table that can be edited and rerun.
- [Method] Q: "What counts as a visible difference?" → Selected: "A difference in what is drawn after allowing for palette and a small constant startup offset; report the offset separately and locate each difference by call" — a comparison rule only.
- [Method] Q: "Is sound compared?" → Selected: "Only presence or absence of sound over the run; no waveform judgement" — the references differ in mixing and no independent source settles level.
- [Ranking] Q: "How are differences ranked?" → Selected: "Blocks play, then changes the outcome, then cosmetic; a case qualifies only if a source independent of both emulators can decide the right behavior" — matches the existing requirement.
- [Maintenance] Q: "Change CI?" → Selected: "No change unless comparable completed runs support one without losing coverage" — existing project rule.

### Claude's Discretion
Exact call schedules, capture intervals and script structure.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `muhtari-run --movie`, `--dump-frame`, `--hash-frame` and `--probe`.
- The movie recipe and reference mapping in `docs/choplifter-rescue.md`
  (physical Left button is movie position `2` and ProSystem RetroPad B).
- `tests/compat/ledger.csv` for row ids, boards and hashes.

### Established Patterns
- Fresh processes, each run repeated once and compared byte for byte.
- ROM and capture bytes stay outside the repository; records carry hashes,
  commands and exit statuses, never personal paths.

### Integration Points
- Phase records only. Phase 59 owns docs and any core change.

</code_context>

<specifics>
## Specific Ideas

A startup lead of about two calls was seen on Choplifter. Treat a constant
offset as known and do not count it as a new case by itself.

</specifics>

<deferred>
## Deferred Ideas

PAL rows, light-gun play and waveform comparison.

</deferred>
