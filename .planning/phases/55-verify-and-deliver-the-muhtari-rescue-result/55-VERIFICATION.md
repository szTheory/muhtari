---
phase: 55
status: passed
score: 3/3
---

- Manifest-independent local source build. `cmake -S . -B WORK/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF` and `cmake --build WORK/native --target muhtari-run` exited 0. `git diff --exit-code 5df05367 -- src runner libretro include tests/compat/ledger.csv` exited 0. The baseline revision is `5df0536796e20575bb7f648ab3587515fcfbd406`.
- Used two fresh processes per branch of the [published recipe](../../../docs/choplifter-rescue.md) and repeated the recipe extracted from Markdown in a fresh working directory. Both invocations of `sh` exited 0, including `cmp` of repeated frames, terminal hashes and the matched prefix through call 1347. Muhtari records a loss at 754, boards four by 950 and credits zero by 1700 in both cases. The action returns to the post office but lands off the pad. The control remains airborne. ProSystem credits five in the action and zero in the control.
- `muhtari-run --movie MOVIE --frames 171` with captures at 168, 169 and 171 and the corresponding headless ProSystem call sequence both exited 0 for the minimal one-call fire input and the neutral control. The visible playfield first differs at 168. With the complete movie the HUD agrees through the landing approach to the barracks at 753 and first differs at 754. The short reproducer establishes a transition timing difference, with no causal diagnosis.
- `ctest --test-dir build/ci --output-on-failure -R '^(policy\.compat_doc_fresh(\.self_test)?|policy\.compat_ratchet\.controls|docs\.budgets(\.controls)?)$'` exited 0. The regenerated page differs solely by the guide link. Reviewed movie button mapping, HUD conditions, source pin and asset scope.

The local verification is complete. Required main CI and Release evaluation
are tracked at delivery before RESCUE-04 is closed.
