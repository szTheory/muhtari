---
phase: 36
status: clean
---

# Phase 36 review

Reviewed the plan against all three requirements, then compared the profiling
diff with the publisher fixture, native CTest registration and quality producer.

- Timing calls follow successful assertion groups. The fixture removes its
  work tree before running and writes the complete sample only after the last
  assertion. The original passing and negative paths run in the same order.
- The quality producer prints the result after checking built source and the
  native JUnit inventory. It uses the same collector for the independent
  source in its separately built tree. Missing legacy group output is explicit.
- CTest can truncate stdout on successful cases. The fixture writes its timing
  record to its existing build directory, preserving ordinary diagnostic output.
- The clock is observational. An unavailable clock produces an unavailable
  group and compares poorly with the CTest whole-test time. Fixed clocks are
  identified directly. Neither case overrides a publisher verdict.
- No workflow, inventory, timeout, signer, package or release check changed.
