# Choplifter rescue delivery

## Replay publication and recovery

[PR #115](https://github.com/szTheory/muhtari/pull/115) squash-merged
`a0cd30787c9b99a2ee3e122843c234275a8fc6bc` as
`d98be390a3a986be7ef04de0fa252b99ea84fce6` with identical tree IDs.
[PR CI](https://github.com/szTheory/muhtari/actions/runs/49869326335) passed,
including Wasm. Its CI required aggregate finished at +44m16s. Windows
ARM64 started at +40s and took 42m46s, with 15m58s for candidate build,
test and package and 25m55s for the independent comparison. Wasm took
4m03s. The run started at creation and cancelled no jobs. The initial
[CI run](https://github.com/szTheory/muhtari/actions/runs/49869204101) was
superseded after fixing the roadmap completion field and cancelled 15
jobs. Both PR Nightly runs passed. Equality on the final head took
21m14s. [Final PR Nightly](https://github.com/szTheory/muhtari/actions/runs/49869325921)

[Initial main Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49878633117)
passed at +21s. The [initial main CI](https://github.com/szTheory/muhtari/actions/runs/49878633150)
failed. It started at creation, cancelled no jobs and its aggregate
failed at +21m54s. Windows ARM64 began at +18s and failed during the
candidate build/test/package at +12m37s. The publisher control ran
639.36s and reported that its copied Linux ARM64 ZIP had not changed
before the negative attestation. The quality join then rejected the
missing Windows artifact. The replay PR did not change the publisher.
[Primary failure job](https://github.com/szTheory/muhtari/actions/runs/49878633150/job/153708114714)

[PR #116](https://github.com/szTheory/muhtari/pull/116) constructs the
same-size copy directly from its original prefix and complemented final
byte. An injected writer that discarded its input reproduced the
unchanged-copy failure in the old script. The new script produced the
exact expected mutated bytes on local binary controls and continued to
refuse a verifier that accepts the changed copy. The local publisher
suite passed. Its stronger assertion rejected a fixture with an extra
byte. This reproduces the failure class without assigning a cause to the
original Windows write.

The first corrective head `7adc3885` introduced a byte-specific
fixture assertion that assumed LF on Windows. Hosted Windows x64 and
ARM64 hit that assertion. A synthetic CRLF fixture reproduced the
failure locally. CMake opens `file(WRITE)` in text mode; the revised
fixture has no newline. The full local publisher control passed again,
and a mismatched expected byte triggered the new hex diagnostic.
[First corrective CI](https://github.com/szTheory/muhtari/actions/runs/49882545508) ·
[First corrective Release](https://github.com/szTheory/muhtari/actions/runs/49882546597) ·
[CMake write implementation](https://github.com/Kitware/CMake/blob/v4.2.3/Source/cmFileCommand.cxx#L113-L134)

## Corrective merge

[PR #116](https://github.com/szTheory/muhtari/pull/116) squash-merged
`47d216ab818ffdc29f3a43aef3267d55d2133830` as
`a84d228b84d122cfd31a7481850dd77d7ff19f96` with identical trees.
The corrective merge differs from the original merge only in the
publisher script and test. The guide, emulation and ledger are identical.
[Corrected PR CI](https://github.com/szTheory/muhtari/actions/runs/49884910558)
passed source-bound CMake receipt validation with zero cancelled jobs.
Windows ARM64 started at +36s and took 33m01s: candidate 12m19s and
independent base 19m59s. RetroArch started at +1h06m08s, about 33 minutes
after queueing, and took 40s. The aggregate passed at +1h06m52s. Wasm
took 4m35s. [Corrected PR Nightly](https://github.com/szTheory/muhtari/actions/runs/49884910525)
also passed at +23m22s with no cancelled jobs.

[Corrective Release rehearsal](https://github.com/szTheory/muhtari/actions/runs/49884910714)
passed the same-head required build, equality, attestation, both
corruption controls and post-publication verification. Its first job
started at +15m29s, after the failed predecessor drained. The Windows
ARM64 job took 43m50s including 26m39s for the comparison. Runner
queueing for macOS and the downstream smoke pushed its required
aggregate to +1h17m40s. The rehearsal took 6m43s, including 2m22s for
attestations and 3m47s for verification. The run cancelled zero jobs.
Source-bound CMake validation exited 0. The cleanup job passed, and
both the rehearsal release lookup and tag lookup returned 404.
The public stable release remains v0.18.1.

[Corrective main Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49898859452)
passed on the merge commit. Release Please took 10s, target evaluation
took 4s and evaluation completed at +28s. It was a source evaluation,
with package work skipped and no job cancelled.

[Corrective main CI attempt 1](https://github.com/szTheory/muhtari/actions/runs/49898859386/attempts/1)
received HTTP 429 from Docker Hub at SDK token acquisition, before the
Linux x64 Emscripten observer ran. The exact same pin passed Emscripten
in the corrected PR CI and Release rehearsal. A read-only public token
request and manifest HEAD both returned HTTP 200 from the local
connection, and the digest matched. This establishes registry and pin
availability from that connection, with a fresh hosted attempt needed
for the affected lane. Linux x64 failed after 1m57s. Windows ARM64 passed in 44m02s,
with candidate build/test/package taking 17m10s and independent base
about 26 minutes. The quality join then failed for the missing Linux
artifact. Required CI failed at +44m31s with zero cancelled jobs.

`gh run rerun 49898859386 --failed` exited 0 after diagnoses and the
registry probe. The [same-source second attempt](https://github.com/szTheory/muhtari/actions/runs/49898859386/attempts/2)
reused the successful jobs. Linux x64, including Emscripten and the
offline Node checks, passed in 7m40s. RetroArch took 33s after a 50s
start delay, the aggregate passed 9m09s after Linux x64 started,
and Wasm finished at +10m41s. No job was cancelled. The trigger,
successful prior jobs and finished jobs all refer to the same merge
SHA. `cmake -DINPUT=RECEIPT -DEXPECTED_SHA=MERGE -P tools/check_ci_run.cmake`
exited 0 on the corrective PR, rehearsal and main receipts. The
original replay merge's failure and the corrective attempt-one failure
remain recorded as distinct evidence.

The work preserved source, inventory, attestation, equality and
corruption checks. The slower jobs and observed macOS queues suggest
measuring exact-head setup reuse or how to surface a terminal
prerequisite sooner before proposing a workflow change. The timings
do not support dropping a test or changing cache, deadline or
concurrency settings within this milestone.
[Docker Hub 429 guidance](https://docs.docker.com/docker-hub/troubleshoot/#too-many-requests-429-response-code)
