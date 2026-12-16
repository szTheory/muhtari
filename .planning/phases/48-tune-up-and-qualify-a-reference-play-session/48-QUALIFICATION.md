# BOMB MAN 7800 reference qualification

Retrieved the creator's free v1.0 upload 20645663 through the download
page. The ZIP, the standard A78 and its payload matched the prior Phase 35
record. `shasum -a 256`, `tail -c +129` piped into `shasum -a 256` and
`muhtari-run --probe` exited 0. The A78 v3 header selects NTSC SuperGame,
128 KiB ROM, 16 KiB RAM, two ProLine ports, no cartridge sound or devices.
Use the standard image for TIA sound and fast boot without firmware.
[Creator download](https://loktar.itch.io/bombman7800) ·
[Prior hashes and input schedule](../../milestones/v14.0-phases/35-qualify-one-finite-gameplay-replay/35-QUALIFICATION.md)

The released macOS arm64 ProSystem dylib reported `1.3e 8a88014` and hashed
to `607e42e27c4b69bee4478473c498360ad31bb43edd33a96cd5f226881457e082`.
The archive hash was
`b0869b566b1487882a8e57e2929bec0ac4a117c5cc4af83414acefbe7f6f58a5`.
The disposable headless frontend loaded the whole A78 into ProSystem and
used empty system and save directories, default options, explicit RetroPad
ports and neutral console inputs. It asserted NTSC and observed the core
querying P1 buttons B and Right on every call. It returned the Phase 35 input
schedule and captured video at calls 245, 279, 280, 282, 290, 300, 310 and 315.
[Released binary directory](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)

`python3 reference.py RUN action` and `python3 reference.py RUN omit` each
exited 0 twice in fresh processes. `diff -qr` agreed for each pair of same-input
runs. `cmp` agreed between branches at call 279. At call 315 visual inspection
showed P1 had moved right in both runs. The action crop showed a bomb and lit
fuse on the vacated upper-left tile. The omission crop showed the empty floor.
Use this event as the replay oracle. Keep ROM and capture bytes local.

## Maintenance decision

`gh run view RUN --json createdAt,headSha,jobs` exited 0 for the v20.0 archive
main CI and Release runs on `8b5bc7f`. Required CI took 2m17s from creation,
with hygiene taking 2m08s and the final aggregate starting 3s later. Release
evaluation took 29s. Both queued promptly and had zero cancelled jobs. The
archive ran the intended planning-only path. The preceding full delivery still
supplies the most recent native-lane baseline. Preserve existing gates, job
limits and cache settings pending comparable evidence of removable work.
[Main CI](https://github.com/szTheory/muhtari/actions/runs/49701669033) ·
[Release](https://github.com/szTheory/muhtari/actions/runs/49701669027) ·
[Full delivery timings](../../milestones/v20.0-phases/47-verify-and-deliver-the-input-response-baseline/47-DELIVERY.md)

`gh run list --workflow Nightly --branch main` exited 0. The latest scheduled
run still used the former property cap. The first scheduled run with the new
cap remains a follow-up. The calibrated manual run is prior evidence, with a
passing property and report job.
[Prior schedule](https://github.com/szTheory/muhtari/actions/runs/49462878335) ·
[Calibration](https://github.com/szTheory/muhtari/actions/runs/49471579094)
