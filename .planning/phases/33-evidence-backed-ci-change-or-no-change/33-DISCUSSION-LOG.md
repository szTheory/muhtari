# Phase 33 discussion

Main CI and stable Release put Windows ARM64 on the path. The publisher test
is the single strongest lead. A narrow test harness improvement is a better
follow-up than parallelizing the independent base, provided profile data can
identify redundant work and the fault outcomes remain independently exercised.
Moving, reusing or skipping the base would change comparison provenance or
runner spend. Use the roadmap's no-change outcome for these measurements.
