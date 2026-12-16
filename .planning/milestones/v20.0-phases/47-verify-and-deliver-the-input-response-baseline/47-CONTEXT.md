# Phase 47 context

Use the exact Phase 46 fixtures, movies and observed boundaries.
Run both tests via CTest on native and WASI. Each test repeats the
action and applies neutral and one-frame delayed input. Preserve
the existing SuperGame action, omission and post-release coverage.
Check the complete filtered CPU bus trace and the known frame hashes
rather than visual guesses, wall-clock time or full process stdout.
No core or runner behavior changes are required.

Both accepted observations occur on the call that submits the input.
No timing investigation is warranted without independent evidence of
an avoidable delay. Keep main CI and Release evaluation as delivery
gates and review any new scheduled Nightly while they run.
