# SuperGame gameplay qualification

**NO-GO for a player-action replay on the pinned doublebuffer sample.**
Both emulators animate the scene. A P1 Right hold and its omission
produce identical video within each emulator. The BASIC demo loop
updates sprite positions from stored velocities and draws automatically.
It has no controller-driven action to qualify.

## Fixture and intended use

`cmake --preset ci -B BUILD`, `cmake --build BUILD --target muhtari-run`,
`ctest --test-dir BUILD -R '^built.doublebuffer$' --output-on-failure`
and `muhtari-run --probe ROM` each exited 0. The recipe uses
`samples/doublebuffer/doublebuffer.bas` from the [7800basic v0.41
release](https://github.com/7800-devtools/7800basic/releases/tag/v0.41),
tag commit `03aebb85206f53046425c19a236f65ae80d9f498`, its bundled
assembler and wasmtime 48.0.6. The probe identified A78 v4,
NTSC, 128 KiB SuperGame ROM, 16 KiB cartridge RAM, two ProLine ports,
no cartridge audio and no attached devices.

| File | SHA-256 |
| --- | --- |
| A78 | `7e539ce2cec96d036b065dbc4bcf5a145e5ff6c9bd5bd24d1fe43f5d4b1821ea` |
| Payload after the 128-byte header | `452bf198c3b44ebfcf4c6f8e8b357236df70cb341978094b0f39f746e8e19aff` |

Both hashes match [the existing fixture pin](../../../tests/built/expected.txt).
The pinned package's license distinguishes the compiler, generated assembly
and an author's own BASIC inputs. The sample has no stated redistribution
license. [Asset policy §3](../../../ASSET_POLICY.md#3-built-in-ci-hashes-committed)
covers this existing build-only use in disposable local and CI output.
Keep ROMs and captures out of committed files, artifacts and releases.

## Action and omission

Run 60 calls from a fresh NTSC load per branch, twice in separate
processes, with empty system and save directories and both ports set to
ProLine in the runner and RetroPad in ProSystem. Hold P1 Right for calls
20–39 in the action branch. Use neutral input everywhere else, including
all P2 and console inputs. The version 1 runner movie specifies
`region ntsc`, `boot fast`, both ProLine ports, and the payload SHA-256
above. Rows are `|...R..|......|...BB|` for Right and
`|......|......|...BB|` for neutral. Use one `--hash-frame N` for
every call.

Use the [published macOS arm64 ProSystem binary](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/prosystem_libretro.dylib.zip)
reporting `1.3e 8a88014`. The archive SHA-256 was
`b0869b566b1487882a8e57e2929bec0ac4a117c5cc4af83414acefbe7f6f58a5`
and the dylib SHA-256 was
`607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
The disposable ctypes frontend passed the whole A78 to
`retro_load_game`, called `retro_run` once per call and supplied 1 by
the schedule above for port 0, device 1, index 0, ID 7. It asserted that
the core queried that tuple on every call and that the callback returned
the asserted input on the designated calls. Hash the RGB565 video rows
without pitch padding.

`python3 reference.py doublebuffer BRANCH` and
`muhtari-run --movie MOVIE --hash-frame N ... ROM` exited 0 on each
repeat. `cmp` exited 0 between repeats and between the Right and
omission sequences for each emulator. The traces contain multiple
distinct frames, confirming that the video comparison covers animation.
At call 30, the ProSystem 320 × 223 framebuffer SHA-256 was
`1ffb6a6ed3b6ba82c2577bdc1d5b33eee0cb8cac4485d1db15b78df87912293a`
for both branches. The corresponding runner frame hash was
`eb3665af45d8ef925ad143a3fdf81cb731d505687284abe3e357078bdd853f79`
for both branches. Each hash is compared within its emulator.

As a positive control for input delivery, the same frontend ran the
[pinned smasteroids fire schedule](../../milestones/v18.0-phases/42-tune-up-and-gameplay-replay-qualification/42-QUALIFICATION.md#movie-and-independent-observation)
twice per branch. The repeats agreed. Frame 27 differed when fire was
held versus omitted, consistent with the earlier observed projectile.

Keep the existing boot evidence for doublebuffer. Reopen the replay
scope with an approved input-responsive SuperGame+RAM fixture and a
released independent reference that shows both the action and omission.
A small first-party scene that responds to Right using cartridge RAM
would provide a targeted regression. Qualifying a playable permissive
homebrew would be the stronger alternative if external gameplay breadth
is the goal, with additional fixture and setup work.

## Delivery baseline

`gh run view RUN --json headSha,conclusion,jobs` exited 0 for the
receipts below on December 15. The completed gameplay merge source
`083a5bb3bb8d53b6e85d9c39aa679db8e21827e6` passed required CI and
Release evaluation. The source-specific `tools/check_ci_run.cmake`
audit also exited 0. Windows ARM64 ran for 44m42s and controlled the
required path. RetroArch began 8s after it finished and took 33s.
The archive source `380794577f9d76cb22640075aea4d24e10b27120` passed
its planning-only check in 2m22s from workflow creation, with the heavy
jobs skipped. Its Release evaluation passed without a release target.
No jobs were cancelled in those CI runs.
[Gameplay CI](https://github.com/szTheory/muhtari/actions/runs/49650742615) ·
[Gameplay Release](https://github.com/szTheory/muhtari/actions/runs/49650742790) ·
[Archive CI](https://github.com/szTheory/muhtari/actions/runs/49661258820) ·
[Archive Release](https://github.com/szTheory/muhtari/actions/runs/49661259129)

Feedback latency remains the relevant delivery issue. The archived
comparison found different limiting lanes, including macOS availability
in other runs. In this main run, starting RetroArch sooner could have
saved little required-path time. Retain current coverage, topology,
caches and deadlines pending comparable measurements.
[Baseline comparison](../../research/next-milestone/2026-12-15-v18.0-successor-review.md#delivery-and-nightly-receipts)

`gh run list --workflow nightly.yml --event schedule --limit 2`
exited 0. The latest scheduled run at closeout used the older
configuration. Its property job cancelled after 9m15s and its advisory
report job passed. The calibrated manual run passed properties in
18m53s and passed reporting. The first scheduled run on the calibrated
configuration remains pending. Review that run's property and report
jobs when it arrives and preserve the current limits in the meantime.
[Scheduled run](https://github.com/szTheory/muhtari/actions/runs/49462878335) ·
[Manual calibration](https://github.com/szTheory/muhtari/actions/runs/49471579094)
