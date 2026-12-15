# Phase 36 discussion

## Decided autonomously

[auto] [Instrumentation] — Q: "Where should profiling run?" → Selected: "At existing group boundaries in the CMake publisher fixture" (reversible technical — keeps each existing control and has no subprocess per boundary).

[auto] [Evidence] — Q: "How should maintainers collect completed profiles?" → Selected: "Read the completed fixture profile with the existing native quality producer" (reversible technical — binds to the checked source and the existing role without an extra job or run).

[auto] [Comparison] — Q: "Which elapsed times should drive a speedup decision?" → Selected: "Use repeated matched whole-test and per-group times within each source role" (reversible technical — excludes queue and distinguishes native candidate scheduling from the serial Windows independent base).
