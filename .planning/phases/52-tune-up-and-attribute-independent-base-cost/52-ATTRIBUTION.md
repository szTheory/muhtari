# Windows ARM64 independent-base cost

## Delivery baseline

Times are from GitHub job and step timestamps, rounded to whole seconds.
Each run started in its creation second and had zero cancelled jobs. A
job's start delay includes its dependencies and runner wait. GitHub's
timestamps here do not break that interval into separate causes.

| Run | Built source or run head | Final contributing work |
| --- | --- | --- |
| [Full main CI](https://github.com/szTheory/muhtari/actions/runs/49733439377) | `3a9b46d4f60d` | Windows ARM64 started at +15 s and ran 41m40s. Its current build/test/package step took 16m05s and its independent-base step 24m57s. RetroArch began 8m46s after Windows completed, ran 45 s, and required CI finished at +51m31s. Wasm finished earlier. |
| [PR Release rehearsal](https://github.com/szTheory/muhtari/actions/runs/49726424186) | `8d8c545c8d02` | Called Windows ARM64 started at +19 s, ran 41m48s and took 25m10s for its comparison. After called CI, rehearsal took 6m15s, the installer started 7m15s later and took 11 s, then cleanup completed at +60m26s. Independent equality finished earlier. |
| [Main Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49733439570) | `3a9b46d4f60d` | Release Please and target selection completed at +24 s. Package jobs skipped. |
| [Scheduled Nightly](https://github.com/szTheory/muhtari/actions/runs/49717229759) | `67932bba8bd1` | Calibrated property job started at +3 s and passed in 19m47s, with 19m18s of property execution and a successful inventory check. Big-endian equality started at +6 s and took 31m24s. Reporting finished at +31m36s. |
| [Archive main CI](https://github.com/szTheory/muhtari/actions/runs/49742080940) and [Release evaluation](https://github.com/szTheory/muhtari/actions/runs/49742081065) | `a6e347dda817` | Planning-only CI ran hygiene and completed at +132 s. Release target selection finished at +17 s with package jobs skipped. |

Windows ARM64 is the longest native lane, while the downstream macOS
start gaps vary independently. On the two earlier main CI runs below,
RetroArch began 137 s and 8 s after Windows completed. These observations
support preserving current scheduling and the calibrated Nightly. For a
planning change, use `git diff --check`, the existing classifier and the
OpenGSD plan index before longer checks. `act` cannot reproduce the
Windows runner or the hosted wait and offers no extra evidence here.

## Isolate the comparison cost

The three first-attempt direct main jobs are all in northcentralus. The first
two share Windows image `20261207.238.1`, CMake 4.5.1, MSVC 19.52.37029.0,
the same fixture signatures and release inventory, and unchanged publisher,
quality producer, workflow, and preset files. All normal and release
inventories passed for each role. The serial bases are different commits,
with an added `runner.input_response` case in the second base, so compare the
unchanged publisher groups and treat whole-suite percentages as observed
shares. The third job used image `20261213.244.1` and MSVC 19.52.37032.0.
It corroborates the cost ordering outside the matched timing pair.

| Direct main Windows job | Candidate SHA / normal tests | Serial base SHA / normal tests | Candidate step / publisher case (s) | Comparison step / base normal CTest / base release CTest (s) |
| --- | --- | --- | ---: | ---: |
| [v20.0](https://github.com/szTheory/muhtari/actions/runs/49694011044/job/153074672267) | `daf9d149133c` / 740 | `2139923fce4f` / 739 | 983 / 911.661 | 1579 / 1525.74 / 28.86 |
| [v21.0](https://github.com/szTheory/muhtari/actions/runs/49710990856/job/153131275343) | `67932bba8bd1` / 740 | `8b5bc7f55168` / 740 | 985 / 915.032 | 1568 / 1515.18 / 28.71 |
| [v22.0](https://github.com/szTheory/muhtari/actions/runs/49733439377/job/153204846119) | `3a9b46d4f60d` / 741 | `17f3f4b73ea3` / 740 | 965 / 891.200 | 1497 / 1443.31 / 29.74 |

| Job | Serial base `policy.publish.controls` (s) | Rehearsal lifecycle (s) | Attestation (s) | Combined share of whole comparison |
| --- | ---: | ---: | ---: | ---: |
| v20.0 | 826.724 | 504.947 | 270.111 | 49.09% |
| v21.0 | 816.138 | 500.438 | 268.279 | 49.03% |
| v22.0 | 768.660 | 475.361 | 244.661 | 48.10% |

Base normal CTest accounted for about 97% of the comparison. Within it,
publisher controls took 54% in both comparable jobs. The two named groups
accounted for 94% of that publisher case and about 49% of the entire
comparison. The next longest base case, `policy.digest.controls`, took
120.02 s and 120.59 s. [v17.0](../../milestones/v17.0-phases/40-digest-minutes/40-VERIFICATION.md)
expanded its reporting assertions for missing timestamps. The existing
receipt does not isolate a removable digest operation. All eight release
tests ran on both sources in each of the three lanes, with three ZIPs built
for each base. Those tests consumed about 29 s of each comparison.

The [v15.0 publisher profile](../../milestones/v15.0-phases/36-attribute-publisher-control-time/36-PROFILE.md)
already measured the same leading groups on PR, main, and serial base.
The current direct main pair ties those groups to the entire comparison
step with a matching regional/toolchain baseline. An [earlier main job in
westus2](https://github.com/szTheory/muhtari/actions/runs/49675724248/job/153011561038)
using the same runner image and toolchain had a 575.595 s base publisher
case. Its source and suite differ, and it supplies runner context rather
than a speedup comparison. The same-image variance previously seen on an
identical base is a stronger control against a one-off speedup claim.

## Reproduction and limits

Use the [maintainer procedure](../../../docs/maintaining.md#measuring-windows-arm64-feedback).
For each selected full run, `gh run view --json`, `gh run view --job --log`,
and `gh run download --name quality-windows-arm64` exited 0. Check
`metrics["tests.native"]` in both JSON files for source URL, SHA and count.
Match the serial SHA to `quality-base-sha.txt` and the logged role. Compare
`environment`, the logged runner image and region, both CTest totals and
each `check_junit` inventory result. Group milliseconds are printed in the
`publish profile:` lines. Divide group seconds by the duration of the
quality/independent-base step from the run receipt. The quality artifact
checks producer/source and inventory, while logs provide the timed groups.

The first missing measurement for a change is per-case timing inside
rehearsal lifecycle or attestation that identifies a specific repeated
operation. The current groups cover distinct verdicts at real script
boundaries. An independent source review found no equivalent removable
case. Retain the existing check and use the measured group split to guide
any future narrow investigation.
