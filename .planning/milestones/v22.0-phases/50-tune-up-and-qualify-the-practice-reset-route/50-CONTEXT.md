# Phase 50 context

Use the approved generated SuperGame Motion A78. Load the normal libretro
module in a disposable headless harness using fast boot, NTSC and P1 Right.
Read the position through the CPU-address descriptor without writing in this
phase. Observe the rendered movement independently of the descriptor value.
The earlier reference establishes the scene oracle and the runner replay
checks the same movement and omission.

Use the existing contiguous-map resolver for this profile, with a writable
cartridge-RAM shape check before access. Reject an absent, immutable or
ambiguous route. The flat system-RAM callback is a separate interface.
RetroArch needs its own route evidence. Existing host stops apply.

Review source-specific CI, Release and calibrated Nightly receipts. Keep
current gates unless repeated timings identify a coverage-preserving change.
