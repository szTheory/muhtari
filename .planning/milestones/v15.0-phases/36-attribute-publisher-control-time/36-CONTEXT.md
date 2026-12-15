# Phase 36 context

The existing Windows ARM64 publisher test is the unit of observation. Measure
elapsed wall time at its group boundaries, including setup. Keep the order,
fixtures and assertions of every passing and rejection case. Treat the optional
real SDK archive controls as a separate group, outside the standard Windows
sample.

Reuse the completed CTest report and the current/independent-base evidence step.
Keep role and built commit with each observation. Older sources can report
whole-test time and lack group observations. Use normal PR and main CI for
repeat samples. The local preflight checks format, group coverage and verdicts.

Compare candidate with candidate and independent base with independent base.
Runner image, tool versions, source and scheduling matter. Evaluate a proposed
change against whole-test elapsed time as well as its target group. Differences
within normal variation do not justify changing the harness.
