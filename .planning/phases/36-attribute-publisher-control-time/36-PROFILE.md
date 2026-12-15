# Publisher control profile

## Local preflight

In a fresh physical temporary directory on macOS ARM64, run the two harnesses
with separate work directories:

```sh
git show origin/main:tests/policy/publish.cmake > "$scratch/base.cmake"
cmake "-DROOT=$PWD" "-DWORK=$scratch/baseline" -P "$scratch/base.cmake" > "$scratch/base.log" 2>&1
cmake "-DROOT=$PWD" "-DWORK=$scratch/candidate" -P tests/policy/publish.cmake > "$scratch/candidate.log" 2>&1
diff -u "$scratch/base.log" "$scratch/candidate.log"
cat "$scratch/candidate/profile-ms.txt"
```

Both CMake calls and the verdict-transcript diff exited 0 using CMake 4.4.3.
The ten regular groups appeared exactly once in execution order with integer
millisecond durations. Their local sum was 73.094 s. The optional real SDK
archive checks ran only when a production ZIP was explicitly supplied.
The baseline command first failed its existing physical path check under the
macOS `/tmp` alias. Repeating from `/private/tmp` qualified the preflight.

A second invocation started with a stale profile and passed
`-DPRODUCTION_ARCHIVE` naming an absent file and `-DEXPECTED_SHA=fixture-sha`.
It exited 1 at the existing missing-archive assertion and left no completed
profile. This exercises both the original rejection and stale profile removal.

## Hosted evidence

Normal PR and main CI supply the comparable Windows ARM64 observations.
Group measurements are pending.
