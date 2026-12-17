# Rescue timing diagnosis

Source, binary and cartridge match the [phase 56 baseline](../56-tune-up-and-reestablish-the-startup-baseline/56-BASELINE.md).
The original action and matched omission ran twice per engine, with
startup, pickup, return, touchdown and terminal captures. Each run
started with fresh state and empty save and system directories.
The baseline movie uses Left button at 160–166 and the prior
[qualified route](../../../../docs/choplifter-rescue.md).

`bash run.sh diagnosis` exited 0. `diff -qr` matched repeats and
`cmp` matched action/omission frames through the branch point
(1347 original, 1345 shifted). The aligned Muhtari captures compare
observations two calls earlier after startup. At 168 and 169,
the same terrain and post-office landmarks appear as on the reference.
The dark sky at 168 shows that this is an alignment on observed
landmarks, not a complete match of the state or the rendered frame.

| Observation | ProSystem, original | Muhtari, original | Muhtari, shifted |
| --- | --- | --- | --- |
| Terrain / post office | 168 / 169 | 170 / 171 | 168 / 169 |
| Loss by corresponding call | 0 at 754 | 1 at 754 | 1 at 752 |
| Aboard at pickup | 6 at 950 | 4 at 950 | 4 at 948 |
| Return checkpoint | Approaching from left, airborne | Approaching from left, airborne | Approaching from left, airborne |
| Corresponding touchdown observation | On pad, 1 credited at 1469 | Right of pad, 0 at 1469 | Right of pad, 0 at 1467 |
| End, action | 0 aboard, 5 credited | 4 aboard, 0 credited | 4 aboard, 0 credited at 1698 |
| End, omission | Airborne, 6 aboard, 0 credited | Airborne, 4 aboard, 0 credited | Airborne, 4 aboard, 0 credited at 1698 |

The landing-only branch preserves the original startup and pickup. Two
fresh repeats of ending Right at 1343, 1339 and 1335 credited 0, 3 and 2
respectively at 1700. `bash run.sh landing-control 1339` and the same
command for 1335 exited 0. The action and omission were identical
through each Right release point. Both omissions held Up from the
following call, stayed airborne and ended with four aboard, zero
rescued. This isolates a route-sensitive touchdown result without
assigning a cause to the pickup difference or startup lag.

The independent binary is a behavioral comparison and cannot establish
console timing. A hardware-backed input read / visible transition
measurement, or a hardware-backed CPU/MARIA event difference before the
counter mismatch, should select a specific invariant. The proposed rule
requires an independently owned discriminating regression before any
core change. See the existing [bus timing reference](../../../../docs/hardware/bus.md).
No prohibited emulator source or persistent commercial bytes were used.
