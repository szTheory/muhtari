# Input-response measurements

## Maintenance decision

Keep the required jobs, coverage and current budgets. Read-only
`gh run view RUN --json jobs,createdAt` and event-filtered
`gh run list --workflow nightly.yml` queries exited 0.

| Run | Executed source | Queue and critical path |
| --- | --- | --- |
| [Gameplay CI](https://github.com/szTheory/muhtari/actions/runs/49675724248) | `e25ffbe8` | Initial jobs started within 3s, Windows ARM64 took 31m36s and then Wasm took 2m12s. RetroArch took 36s alongside Wasm and held the required check for no additional time. CI passed in 34m03s. |
| [Gameplay Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49675724577) | `e25ffbe8` | Initial job started in 3s, evaluation passed in 21s, publishing skipped. |
| [Archive CI](https://github.com/szTheory/muhtari/actions/runs/49681908070) and [Release](https://github.com/szTheory/muhtari/actions/runs/49681907612) | `2139923f` | First jobs started in 1–3s. Archive CI passed in 2m28s on the hygiene path and Release evaluation passed in 18s. |
| [Last pre-calibration schedule](https://github.com/szTheory/muhtari/actions/runs/49462878335) | `1c169e0d` | Property cancelled after 9m15s elapsed, the 24m28s equality job and report completed. |
| [Property calibration dispatch](https://github.com/szTheory/muhtari/actions/runs/49471579094) | `410e9d7a` | Property completed in 18m53s, behind a 32m28s equality job. Report passed. |

There were no cancellations in the reviewed delivery runs. Prior full
[v19.0 receipts](../../milestones/v19.0-phases/45-automate-and-deliver-the-qualified-supergame-replay/45-DELIVERY.md)
also place Windows ARM64 on the critical path. Archive runs exercise the
light path, so their durations cannot establish an improvement to full CI.
The first calibrated scheduled Nightly is pending and remains a follow-up.

## Guest input read

Fast boot, NTSC, scenario 0 of `tests/diag/controller-motion.a78`, with
two driving controllers and no motion or console switch presses. This
isolates the P2 trigger on D7 of INPT5 (`$000D`). SHA-256 of the A78 is
`8a5686a6f313ff3261f0399d754dcbcb90a17ca7af6662a01f1129b76a17a83c`.
Movie v2 binds the payload hash
`21d9ce34db4f8267c8ec640eba82addbfa9bb6696038fc221f70c2a79b07e19f`.

Submit the row `|driving:0,0,0|driving:0,0,1|...BB|` before runner call
3. Use released input in all other rows. Trace calls 1 through 3 in
fresh invocations with
`muhtari-run --movie FILE --trace FILE.jsonl --trace-frame N --trace-range 13:13 tests/diag/controller-motion.a78`.
All invocations exit 0 and all traces are complete. Frame 1 has no
INPT5 read. Frame 2 has a released read with D7 set. The first press
is read in **frame 3 at master tick 240561** (beam line 3, tick 395).
The CPU bus event has kind 1, address 13, rw 0, PC 49995, and value 13.
Master tick 0 precedes execution in the fast-boot timing coordinate;
the beam position uses the current scan origin. The runner's frames
are one-based and include the initial partial frame.

## First visible movement

Built the pinned SuperGame Motion A78 with
`ctest --test-dir BUILD -R '^built.supergame_motion$' --output-on-failure`
(exit 0). A78 SHA-256 is
`3ca708bbb9768e67ec8d00007845e16070fecfe16eaccae64f544f5f4301e773`.
Movie v1 binds the payload
`10c7f3926e432424ce8f3af357c7aea9255f526bbd164f194ac0ccd7af27bf16`.
Both devices are ProLine, with NTSC fast boot. Use the qualified
movie's 19 neutral rows, 9 P1 Right rows, and 6 neutral rows. Call
`muhtari-run --movie FILE` with a `--hash-frame N` for each of the
one-based output frames 19 through 34 and the built A78. The invocation
exited 0. Frame 19 matches the known initial square, and **frame 20**
matches the destination. Every output through frame 34 keeps that
destination hash. Row 20 submitted Right before the output-20 call.

The [independent ProSystem observation](../../milestones/v19.0-phases/44-tune-up-and-supergame-gameplay-qualification/44-MOTION-QUALIFICATION.md)
supports the direction and persistence of the movement. This runner trace and
hash sweep establish the two precise Muhtari timings.
