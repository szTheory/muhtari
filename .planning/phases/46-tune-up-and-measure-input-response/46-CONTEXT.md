# Phase 46 context

**Locked 2026-12-15 under the approved autonomous milestone.**

Use the owned NTSC controller-motion diagnostic with two driving controllers,
no motion, and P2 fire submitted before runner call 3. Its scenario 0 reads
INPT5 with a known active-low trigger bit. Trace only that address and require
a complete CPU bus trace. Include the preceding frame so an earlier visible
press would invalidate the result. Identify one-based runner frames and
absolute emulated master ticks from fast-boot scan origin.

Use the exact qualified SuperGame Motion ROM and unchanged action schedule.
Check every output from the established neutral frame 19 through the existing
post-release frame 34 against the known starting and destination image hashes.
A different hash before destination is insufficient evidence of the movement.
The independent ProSystem run qualifies the effect. The precise transition
frame is a Muhtari observation.

An analysis of host timestamps or released-emulator source would add no
authority to these emulation-boundary facts. A new diagnostic or public timing
interface would duplicate the existing observation path. Keep Nightly follow-up
independent and preserve the current workflow settings unless comparable
measurements establish a specific improvement.
