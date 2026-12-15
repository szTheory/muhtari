# Phase 36 research

The v13.0 baseline and the v15.0 successor review establish the publisher
case as the largest measured part of the Windows ARM64 independent base.
Their receipts have whole-test times with no internal attribution.

The existing CTest JUnit output includes successful test stdout and a
whole-test elapsed value. The native quality producer reads the candidate and
serial Windows base reports in the same job after source and inventory checks.
Reporting there avoids an additional workflow step, build, artifact or CTest
run. A source-bound log line can also distinguish reports from older bases.

CMake TIMESTAMP supplies epoch seconds and a fractional component without
launching subprocesses at group boundaries. Timestamp output may be fixed by
SOURCE_DATE_EPOCH and may move backwards if the system clock is adjusted.
Exclude those samples rather than treating fixed or reversed time as a
speedup. Cross-check the sum against the independent CTest elapsed time.
See [CMake TIMESTAMP](https://cmake.org/cmake/help/v4.3/command/string.html#generation).

The harness has adjacent groups for setup, missing portable ZIP, valid and
repeat preparation, strict notice rejection, malformed inputs, optional
production archive checks, rehearsal lifecycle, attestation and version checks,
workflow lookup and permission checks, stable release target, and dispatch gates.
All assertion bodies can stay intact while timing these boundaries.
