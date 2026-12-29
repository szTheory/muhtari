# Maintaining muhtari

How a release is made, rehearsed, recovered and withdrawn, how the pinned downloads move, and how the repository's
settings, the release App and Dependabot are kept. Tests and CI are in `docs/testing.md`.

## How a release happens

Paths under `.planning/` cited in these docs are in the maintainer's private planning repository, cloned by
`scripts/planning.sh init`. Building, testing and CI do not need it.

Nobody tags or uploads by hand. `.github/workflows/release.yml` does every step:

1. A pull request is squash-merged into `main`. Its title becomes the commit subject, and release-please reads
   that Conventional Commit to decide the next version: before 1.0, `feat` and a breaking change bump the minor
   version, `fix` and `perf` bump the patch, and `docs`, `chore`, `ci`, `test`, `build`, `refactor` and `style` cut
   no release. Write `ci:`, not `fix(ci):`, for pipeline work. The owner-approved exception in
   [recovery PR #51](https://github.com/szTheory/muhtari/pull/51) applies only to that recovery; preserve its failed tag and draft.
   Milestone names in `.planning/` are planning labels, not release names, so a phase pull request keeps a
   neutral Conventional Commit title and release-please picks the next 0.x version; no `Release-As` override or
   package rename follows from a milestone.
2. The push to `main` runs the `release-please` job. It mints a token for the project's GitHub App, then opens or
   updates the release pull request, labelled `autorelease: pending`, which edits only `version.txt`,
   `.release-please-manifest.json` and `CHANGELOG.md`. When it creates that pull request, the same job turns on
   auto-merge for it with the App's token.
3. The release pull request keeps its hygiene, title and `CI required` checks. Because the exact release-please
   branch changes only the three generated version/changelog files, its pre-merge heavy matrix is skipped. Any
   extra, missing, renamed or ambiguous path restores full CI. The subsequent release workflow still runs
   full CI and equality on the exact release commit, and publication requires those gates to pass before
   attestation.
4. That merge's push runs `release.yml` again. release-please now tags the merge commit and creates a draft release
   for it. The first release is the first minor version, whatever the commit types.
5. `release-ci` runs the whole of CI again on the release's commit, the `sha` release-please reports, never the
   commit that started the run.
6. `publish` runs `scripts/publish.sh` on the draft, found by its release ID:
   - `prepare`: exactly the 19 zips, every build leg's recorded commit equal to the release commit, no firmware or
     known ROM in any zip (`tests/cmake/firmware_scan.cmake`), `SHA256SUMS`;
   - `upload`, then `actions/attest` over `SHA256SUMS`;
   - `attested`: each zip's attestation verifies from `refs/heads/main` and a copy with its last byte flipped does
     not;
   - publish the draft as the latest release;
   - `verify`: `attested` again, `gh release verify`, 20 non-empty assets, and every zip downloaded from the
     release's own `releases/download/<tag>/` URL matches `SHA256SUMS` and verifies as signed by `release.yml` from
     `refs/heads/main`.
7. `install-line-latest` runs the README's install line verbatim on `macos-15` against the latest release.
8. `frontend-linux-latest` runs the published-release frontend check after `publish`, and the same job body runs
   weekly against the newest stable release. It downloads the Linux x64 zips by immutable tag and checks
   `SHA256SUMS`, the GitHub asset digest and the attestation from `main` before executing, then loads the core in
   pinned RetroArch 1.22.2 with null video, audio and input drivers and requires the 320x242 screenshot to equal the
   published runner's frame 120. It gates the run, not the publication that already happened, and the job is never
   `continue-on-error`. A red run means the claim that the published x64 zip loads and renders the known frame is
   unproven, so the release is considered under [withdrawing a release](#withdrawing-a-release). It does not prove
   frontend audio, arm64, physical input, display output or game compatibility. The weekly run checks out the
   default branch's checker, not the release's, so a checker or fixture merge can make it red against an older
   release until the next release publishes; its step summary prints the checker commit beside the resolved tag.

### Version checks

Before pushing, stage new files so Git lists them. From the repository root, run both
checks against the working tree. They need no build.

```sh
cmake -P tests/cmake/single_version.cmake
cmake -DNEXT=ON -P tests/cmake/single_version.cmake
```

Hygiene and full CI reject duplicate product versions in tracked files. The first
command checks `version.txt`'s current version. The second checks the next patch and
minor. If a check names a file and version, remove the duplicate or link to the
release commit, then rerun both. To check one specific version, pass
`-DVERSION=<x.y.z>` before `-P` in the first command.

Root `PROVENANCE.md` is exempt because its citations identify upstream releases.

Both Ubuntu publisher jobs fetch the SHA-256-verified GitHub CLI pin before use. Every
attestation entrypoint rejects an unsupported or malformed version; stable gh 2.102.0
or later is required. Genuine and downloaded assets require the full repository/signer
workflow path and intended source ref before publication. Archive commit identity remains
a separate check: a later workflow trigger can publish an earlier release commit.

Only an attestation whose source ref is `refs/heads/main` is release provenance. A rehearsal signs with the same
`release.yml`, but from `refs/pull/<number>/merge`, so a check that a download is a release must pin the ref:

```sh
gh attestation verify muhtari-runner-linux-x64.zip --repo szTheory/muhtari \
  --signer-workflow szTheory/muhtari/.github/workflows/release.yml --source-ref refs/heads/main
```

The release workflow never cancels a run: runs on `main` queue behind each other.

A version moves to 1.0.0 only through a final `Release-As: 1.0.0` line in the body of the pull request that should
cut it.

## Local GitHub Actions preflight

Use `act` when a Docker-based local run can shorten feedback before hosted CI or
Release/CD. First list jobs, then run only a compatible job when it adds useful
evidence:

```sh
act -l -W .github/workflows/ci.yml
act pull_request -W .github/workflows/ci.yml -j hygiene
```

`act` reports local Docker behavior; it does not establish hosted Windows/macOS,
GitHub permissions, OIDC, artifact or release-publication behavior. The current
`act` parser also rejects `.github/workflows/release.yml`'s `concurrency.queue: max`,
which GitHub accepts. Keep that control and use hosted Release runs for
release evidence. The configured CMake workflow below is the direct local route
for Linux lanes. `ci.classify` covers the narrow release-please pre-merge skip;
the exact-source release gates remain hosted checks before anything is published.

## The rehearsal

A pull request from this repository that changes `release.yml`, `ci.yml`, `be-equality.yml`,
`scripts/publish.sh`, `release-please-config.json` or `cmake/packaging.cmake` runs the same publish steps before it can merge. The
rehearsal runs CI on the pull request's head, then publishes a prerelease named `rehearsal-<run id>-<attempt>` that
is never marked latest, verifies it and runs the install line against it, and an always-running `cleanup` job retains the draft ID, confirms release absence
before deleting its tag, and confirms both resources are absent. Failed reads or
deletions fail cleanup; they never count as proof of absence. Only the trigger, the token and the `latest` alias differ from a real
release.

A rehearsal stays tied to its pull request because it must build that PR's head and publish a throwaway tag.
The production workflow's `workflow_dispatch` recovery runs from `main` and requires the exact release ID, tag and
commit SHA; it validates that identity, reruns CI and native/PowerPC equality on that SHA, then follows the same
attestation, publication and latest-install checks.

There is no automatic draft-only fallback. Missing token permissions block the
rehearsal and leave publication/download acceptance unproved.

Every pushed commit on such a pull request rehearses again, and each rehearsal creates and deletes one public
prerelease.

### Rehearsal jobs

`.github/workflows/release.yml` selects pull requests changing release/SDK workflows, publisher/bundle checks or
host/provenance inputs. Each run gets a new immutable `rehearsal-<run id>-<attempt>` tag.

| Job | Runs |
|---|---|
| `ci` | `ci.yml` on the pull request's head commit |
| `equality` | full native/PowerPC normal and package inventories plus authenticated same-commit hash equality |
| `rehearsal` | prepare exactly 19 ZIPs from the head commit with no firmware; upload and attest; verify with digest-pinned gh>=2.102.0 and repository/signer/ref constraints, including changed-byte rejection; publish a non-latest prerelease; verify 20 assets, downloaded hashes and attestations. Rehearsals use the PR merge ref; real releases require main. [Commands](#the-rehearsal). |
| `install-line` | the README install line on `macos-15` against the rehearsal's download URL |
| `cleanup` | always, once `rehearsal` has started: `publish.sh rehearsal-delete TAG ID` confirms release absence before tag deletion, then exact-ID/tag and complete-list absence; API errors fail |

Recover with "Re-run all jobs" or a new push. Failed cleanup uses the retained draft ID and
[guarded cleanup](#re-running-a-failed-release). Only `rehearsal-*` tags are deleted;
Real releases on `main` are covered above.

`policy.publish.controls` tests real-script lifecycle and identity checks, including
actual workflow output blocks. Hosted rehearsal supplies cryptographic, publication
and install evidence; fake transport supplies argument and short-circuit controls.

## Re-running a failed release

- **A real release:** if CI or equality failed before `publish` started, resume the newest release workflow from
  `main` with the draft's exact identity. Get the ID, tag and target commit from the Releases API:

  ```sh
  gh api repos/szTheory/muhtari/releases --paginate \
    --jq '.[] | select(.draft == true and .tag_name == "vX.Y.Z") | [.id, .tag_name, .target_commitish] | @tsv'
  ```

  Use the three returned fields together:

  ```sh
  gh workflow run Release --ref main \
    --field release_id=<release-id> \
    --field tag_name=vX.Y.Z \
    --field sha=<release-commit-sha>
  ```

  Run the dispatch from `main`; other refs do not run the release jobs. It validates the ID, stable tag and commit
  SHA before running both checks. Draft lookup needs push access, so the validation job uses a short-lived App
  token with `contents: write` while its Actions token stays read-only. If the release commit's
  `.github/workflows` files differ from current `main`, publishing also uses the release App's `workflows: write`
  permission; Actions cannot grant that permission to `GITHUB_TOKEN`. `publish` is safe to re-run: uploads replace
  draft assets, and an already published release only runs `verify`. If only `publish` failed after
  CI and equality passed, choose "Re-run failed jobs" on that run. Do not choose "Re-run all jobs" on a failed
  pre-dispatch workflow: release-please may see the release pull request already tagged and skip `publish`.
  A draft whose tag predates the single-commit quality judge cannot be resumed
  this way: the current workflow runs that tree's older quality scripts, which
  write no base files without the removed flag. Recover with a new patch release.
  The existing drafts v0.8.0, v0.11.0, v0.13.0, v0.15.0 and v0.19.1 are such tags and can
  no longer be resumed by dispatch.
- **A failed rehearsal:** choose "Re-run all jobs", which takes a fresh `rehearsal-<run id>-<attempt>` tag, or push
  a new commit. A published tag that was deleted can never be reused under immutable releases. If `cleanup` itself
  failed, inspect its retained draft ID and rerun the guarded cleanup:
  `GITHUB_REPOSITORY=szTheory/muhtari sh scripts/publish.sh rehearsal-delete rehearsal-<run id>-<attempt> <release-id>`.

Cleanup requires a successful complete paginated release listing and fresh exact-ID
and exact-tag absence responses. Valid empty pages differ from missing, malformed or
failed evidence. A tag-only lookup cannot discover every draft. The rehearsal
selectors are conservative triggers, not proof that every archive input is unchanged.

Rehearsals retain called CI, full native/PowerPC equality, publication, install and
cleanup. The monthly maintenance digest includes failed, retried and cancelled job
time. Compare execution cost separately from queue/dependency latency, and keep
runner-image, verifier-version and workload cohorts separate; small cohorts remain
provisional. No rehearsal-reuse mechanism is enabled.

## Closing a phase

Before a phase or milestone is called done:

- no pull request labelled `autorelease: pending` is open (`gh pr list --label 'autorelease: pending'` prints
  nothing), so no release is stuck behind a red check;
- the latest release is the expected version with 20 assets:
  `gh release view --json tagName,assets --jq '.tagName, (.assets | length)'`;
- after a milestone close has written its archive, `scripts/planning.sh sync` has run and then
  `scripts/planning.sh check` exits 0, so no planning record is left uncommitted, stashed or unpushed.

Run local workflows in the background by default. An outer command deadline must cover the
whole workflow, including its longest permitted test; a 60s wrapper cannot cover
the publisher controls' 130s allowance. Measure complete expanded work before
reusing a deadline. The full lightgun NTSC/PAL/prefix/wrap matrix measured 2.1942s
alongside the complete CI workload on Apple Clang 21 arm64; its provisional 5s
deadline follows twice-complete-success calibration and retains lane scaling.
GSD's `workflow.test_gate_timeout` is deliberately 0 for this one-shot CMake
workflow: its supported no-timer mode keeps execution in the foreground while
each CTest test retains its enforced deadline. The outer watch-mode detector is
redundant here and can otherwise preempt valid tests; no replacement cap is inferred
from another timeout.

Runner targets select POSIX 2008 and X/Open 700 so strict C17 builds expose
glibc's `realpath`; keep the feature definitions aligned in tests that include
the runner. The save fault fixture pairs its stream allocators with its close
wrapper on GCC 11+ to prevent partial-inlining deallocation mismatches. Keep
compiler warnings fatal and exercise the existing save/state/trace fault cases
after changing these wrappers.

Focused CTest runs need a separate report, for example
`ctest --preset ci -R '^input[.]' --output-junit input-focused.xml`.
Keep `junit.xml` and `junit-release.xml` for complete inventory checks.
The presets explicitly set `jobs: ""`; `CTEST_PARALLEL_LEVEL` does not override
that choice. Use explicit `ctest --parallel N` when measuring worker limits.

For a local package check, run the producer on a committed `HEAD` after
`cmake --workflow --preset ci`. It takes the base commit from an event file, so
write one that names the base and pass it the way a push would:

```sh
printf '{"before":"%s"}\n' "$(git merge-base origin/main HEAD)" > build/ci/event.json
GITHUB_EVENT_NAME=push GITHUB_EVENT_PATH="$PWD/build/ci/event.json" \
  cmake -DROOT=. -DBUILD=build/ci -DOUT=build/ci/quality-current.json \
  -DSHA="$(git rev-parse HEAD)" -DCONFIG=ci -P tests/cmake/quality_evidence.cmake
```

Require exit 0, which covers the inventory, all three ZIPs and the manifest and
sample comparisons against that base. No base is built, and `quality.json` bounds
are not judged: CI's join does that. Without both variables the producer also
exits 0 but compares nothing with a base, and leaves any `quality-base-*` files
from an earlier run in place.

### Share of work

Each milestone audit states the share of work in source, verification, docs and
planning. Measure it from the milestone's change set:

```sh
sh scripts/share-of-work.sh CODE_RANGE [PLANNING_RANGE]
```

Changed lines (added plus deleted) are summed into `source` (`src/`,
`include/`, `runner/`, `libretro/`, `host/`, `examples/`), `verification`
(`tests/`), `docs` (`docs/` and the root `README.md`, `AGENTS.md`, `CLAUDE.md`,
`PROVENANCE.md`, `THIRD-PARTY-NOTICES.md`, `ASSET_POLICY.md`, `CHANGELOG.md`)
and `planning`; every other path prints in an explicit `other` row, so the rows
sum to `100.0%`. `PLANNING_RANGE` is a range in the private `.planning`
repository; without it the planning row is zero. An unreadable range or a
change set with no changed lines exits nonzero and prints no table. It is a
report, not a merge gate, and CI does not run it.

## Release archives

`release.archive_contents` checks the three native zips under `build/ci/release/extract` and requires:

- the names `muhtari-{library,runner,libretro}-<os>-<arch>.zip`, with no version and no other `muhtari-*.zip`;
- exactly the expected members at the root, with no top-level folder;
- `LICENSE` and `THIRD-PARTY-NOTICES.md` byte-identical to the source tree's, `.info` to the build's;
- no file containing the absolute source or build directory.

`muhtari-libretro-emscripten.zip` is another variant of the same three deliverables. `emscripten.bundle` checks its 14
members, identities, notices and loader/Wasm hashes. Preparation requires 18 native and one portable ZIP before
writing checksums: 19 ZIPs and 20 release assets including `SHA256SUMS`. Reproduce its pinned-SDK build,
Node/native comparison and package controls with:

```sh
sh scripts/emscripten.sh build/ci
```

JUnit uses `tests/inventory/emscripten.txt`. Core evidence omits browser, mobile, performance and physical-input
qualification; see the [bundle guide](emscripten-hosting.md).

On macOS arm64, the README link and install line are checked against the local build:

```sh
cmake -DREADME=README.md -DBASE_URL=file://$PWD/build/ci/ -P tests/cmake/install_line.cmake
```

The checker requires the exact portable ZIP URL and guide link, then runs the native line under a scratch `HOME` and
checks the core and `.info` paths. After publishing, CI uses the release URL as `BASE_URL`.

## Packaged runner check

Each of the six `build` lanes runs `sh tests/release/check_runner_archive.sh` on its own
`muhtari-runner-<os>-<arch>.zip` after `Build, test, package` and before the `archives-<os>-<arch>` upload. The
check extracts `bin/muhtari-run` (`.exe` on Windows) and runs `--sweep tests/diag/pal.a78`, requiring the rungs
`loads+draws+changes+sound` and exit 0; a mismatch fails the lane by name. The extractor prefers `unzip` and falls
back to `cmake -E tar xf` when `unzip` is absent (the `windows-2025` image ships none), prints which extractor
ran, and fails by name when the selected extractor does not yield the binary. A non-Linux lane passes a wrong rung
list and must reject it by name, so a platform-specific assertion cannot pass vacuously.

`scripts/publish.sh verify` compares every published asset's SHA-256 with its GitHub release asset digest, so the
served bytes are identical to the archive the lane executed.

The limits are the headless runner only, on one committed fixture: the check asserts the first four rungs (through
`sound`) and exit 0, not a playability or compatibility claim. It covers no frontend and no libretro core on any
platform, and pinned ledger rows stay not evaluated. Whether a release has yet been gated by this check is recorded
in the phase record, not here.

## Withdrawing a release

A published release cannot be edited, so a bad one is withdrawn and fixed forward:

1. Point `latest` back at the last good release: `gh release edit v<good> --latest`.
2. Edit the bad release's notes to "Withdrawn: <reason>; use v<good>".
3. Fix forward with a `fix:` pull request, which cuts the next patch release.
4. Delete a release only when its content must not be distributed. Its tag name is then gone for good.

## Pinned downloads

`pins.txt` lists every pinned download as `name version url sha256`, and `scripts/fetch-pin.sh` checks the SHA-256
before use. Take a long-term-support patch release when it fixes a security advisory, and move to the next
long-term-support line before the current one's end of life. Each bump is one `ci:` pull request whose digest comes
from the release API (the asset's `digest` field). Packages installed with apt stay unpinned: they are signed, and
drift fails loudly as a build failure or a hash change.

## libretro recipe

`.gitlab-ci.yml` is the recipe for libretro's buildbot. It builds the libretro core for five targets: Linux x64 and
aarch64, Windows x64 (MinGW), and macOS x64 and arm64. Each job extends a template from the GitLab project
`libretro-infrastructure/ci-templates` (read at commit `38f5c4574c657860e37c888fb029621f79a3656c`) and takes its
values from `.core-defs`; the macOS x64 job also names its architecture. The templates run no tests, and no copy of
them is kept here.

The CI job `libretro` checks the Linux x64 job, which has the oldest compiler. Run it locally with Docker:

```sh
sh scripts/libretro-linux.sh             # the recipe's build on GCC 9.4, then every default target
sh scripts/libretro-linux.sh --control   # broken recipes, bad arguments and a rejected flag must fail by name
```

The script reads `CORENAME`, `CORE_ARGS` and `EXTRA_PATH` from `.core-defs`, so keep them as plain `KEY: value`
lines. It refuses what it would not reproduce: the target's job holds only its two-name `extends`, `.core-defs`
only those three keys, `include` only template files, and no other top-level key is added. The macOS x64
`CORE_ARGS` must start with the shared value. The script repeats the template's build lines: when the template
changes them, update the script and the commit it cites. `--source DIR` builds another tree. The `hygiene` preset
also runs the broken-recipe cases, without Docker.

Two rows of `pins.txt` fix the Linux x64 toolchain:

- `libretro-linux-x64-image` is the digest of `reallibretroretroarch/libretro-build-amd64-ubuntu:xenial-gcc9`,
  libretro's image mirror on Docker Hub. To bump it, take the digest that
  `docker buildx imagetools inspect <image>:xenial-gcc9` prints. The script fails unless its `cc` is GCC 9.4.0.
- `cmake-libretro-linux-x86_64` is the CMake release that libretro's `Dockerfile.xenial-gcc9` installs; the
  mirror's own 3.20.5 is below our floor. It follows that Dockerfile, not the policy above. After a bump, remove
  `build/pins/cmake-libretro-linux-x86_64` so that the new release is fetched.

If the mirror image disappears, use the official image
`gcc@sha256:6cd30048f4fe0d0074ee62a3dae35f2937311b6e9f4793d5a2a30aadb5d94013` (GCC 9.4.0): put
`https://hub.docker.com/_/gcc` and that digest in the image row. It gave the same pass and fail results as the
mirror, but it is Debian 10 with glibc 2.28, so it checks the compiler only: not Ubuntu 16.04's headers or glibc
2.23. Do not re-host the mirror.

The nightly qualification judges what three of libretro's compilers build: Linux x64 (GCC 9.4), Linux aarch64
(GCC 12.4) and Windows x64 (MinGW GCC 16.2). `--qualify` builds the recipe's core with the tests off, then
`muhtari-run` and the hash drivers with the same compiler. `tests/libretro/foreign_core.cmake` requires their
`hashes.txt` to equal a ci build's byte for byte, and that core to pass the `libretro.host` cases in the ci core's
place, where the RGB565 core must fail. Windows is cross-built on Ubuntu and judged on a Windows runner against the
MSVC build. On a Linux x64 host with Docker and the ci build's pins fetched (on aarch64, the aarch64 target):

```sh
cmake --preset ci && cmake --build --preset ci
sh scripts/libretro-linux.sh --target linux-x64 --qualify build/foreign   # absent or empty directory
cmake -DCI=build/ci -DFOREIGN=build/foreign -P tests/libretro/foreign_core.cmake
```

The three `qualify` jobs in `nightly.yml` also run on pull requests that touch their paths. They are not required
checks. Their images are Docker Hub mirrors pinned in `pins.txt`; the Windows one is the gcc16 image Docker Hub
carries, under another name than the template's.

The `libretro-linux-aarch64-image` and `libretro-windows-x64-image` rows have no CMake row beside them, because
those images carry their own. To bump one, take the digest that `docker buildx imagetools inspect <image>:<tag>`
prints for the row's image and tag, then update that target's `compiler_want` and `cmake_want` in the script's
`case` block. The build fails until both match the image.

What this does not establish: the two macOS targets have no recurring check, and a mirror can differ from
libretro's live images; only a real libretro pipeline proves those.

### Once listed

muhtari is not listed now. These rules apply from the day it is:

- libretro builds the core from `main` with no release gate, so every merge can reach players. To withdraw a
  change, revert it on `main`.
- Never force-push `main`: libretro's mirror only fast-forwards and would stall. The ruleset
  `.github/rulesets/main.json` blocks it; keep it.
- A change to the state format or behaviour revision can stop players' save states loading as soon as it merges.
- A change to options, devices, firmware names or claims also needs pull requests to `libretro/libretro-super`
  (info file) and `libretro/docs` (page). `policy.libretro_page` compares only part of the tracked page;
  [libretro/upstream/README.md](../libretro/upstream/README.md) says which, with the files and steps.

## Repository settings

`scripts/apply-repo-settings.sh` holds the repository's settings as code, and `.github/rulesets/main.json` holds the
branch ruleset. The script applies, idempotently:

- squash merging only, with the pull request's title and body as the commit message, auto-merge, branch deletion
  on merge, branch updates, and no wiki or projects;
- secret scanning with push protection, private vulnerability reporting, Dependabot alerts and security updates;
- Actions pinned by full commit SHA, a read-only default token, and no pull request approval by Actions;
- immutable releases;
- the eight labels: `bug`, `compatibility`, `enhancement`, `docs`, `performance`, `needs-info`, `nightly`, `digest`;
- the ruleset, replaced by name: no deletion or force push on the default branch, linear history, pull requests
  with no required approval and squash merging only, and the `CI required` check from GitHub Actions, with no
  bypass.

The owner runs `scripts/apply-repo-settings.sh` with admin rights, once after creating the repository and again at
each milestone tune-up. The ruleset blocks a pull request until a run has reported `CI required`, so it is applied
only once CI does.

`scripts/apply-repo-settings.sh --check` only reads. It compares every setting above, each label's colour and
description, and the live ruleset with the committed file, prints one `drift:` line for each difference, and exits
1 if there was any (`no drift on <repository>` otherwise). Run it at each tune-up and after changing anything in
the repository's settings page. Change a setting in the script, not by hand, then apply it.

## Release App and secrets

The GitHub App `muhtari-release`, installed on this repository only, makes the tokens that open and merge release
pull requests and merge Dependabot updates. A merge with an App token starts the `push` runs on `main` that a
merge with `GITHUB_TOKEN` would not. Its repository permissions are Contents, Pull requests, Issues and Workflows
read and write, and Metadata read; each workflow narrows its token further.

CI holds one variable and one secret:

- `MUHTARI_APP_CLIENT_ID`, an Actions variable. It is not secret; `dependabot-automerge.yml` also writes it in,
  because Actions variables may not reach Dependabot-triggered runs.
- `MUHTARI_APP_PRIVATE_KEY`, stored twice: as an Actions secret and as a Dependabot secret, because a
  Dependabot-triggered run sees only Dependabot secrets.

To rotate the key, on the App's settings page generate a new private key, then run
`gh secret set MUHTARI_APP_PRIVATE_KEY < <key file>` and
`gh secret set MUHTARI_APP_PRIVATE_KEY --app dependabot < <key file>`, delete the old key on the settings page, and
delete the key file. Only the owner handles the key.

## Inspecting a CI run

Save the complete response before inspecting a run; a failed transport must stop the command:

```sh
gh run view RUN_ID --json attempt,status,conclusion,headSha,url,jobs > build/ci-run.json &&
cmake -DINPUT=build/ci-run.json -DEXPECTED_SHA=FULL_COMMIT_SHA -P tools/check_ci_run.cmake
```

The audit records the attempt and requires that exact source and a completed run with one successful `CI required` job. It prints every
failed, skipped or unfinished job before deciding, so one known failure cannot hide another. The existing
aggregate owns required versus advisory status: failed library/WASM reports remain visible without becoming
required gates. A passing audit establishes the required verdict, not that every report-only job passed. Inspect
every listed failure and its job log before claiming which checks failed. Keep prior attempts as failed evidence;
retry only a classified transient failure at the same source, using the existing targeted job rerun.

While CI or Release is running, and again after it completes, inspect queue delay,
the critical path, job durations and cancelled work. Run cheap relevant checks
before long suites. Keep required test, fault and release coverage intact; record
when the measurements support no safe improvement, and require comparable
evidence across runs before changing workflow structure, caches or deadlines.
See [Local GitHub Actions preflight](#local-github-actions-preflight) for when
`act` can shorten feedback and which hosted results it cannot establish.

Documentation edits still run full CI. The `hygiene` job runs the no-build documentation checks
for claims wording, public API names, licence notices, the API version and the libretro docs page.
Check that job first for errors while the build jobs run. Full CI also checks
the built runner and packaged content.

### Measuring Windows ARM64 feedback

Use successful full runs with the same trigger, Windows ARM64 image and
toolchain, test configuration, fixture signatures and test inventory. Keep PR,
direct main CI and stable Release measurements distinct, and record cancelled
or skipped work with its outcome. In a disposable directory, capture the run
and the Windows ARM64 job before comparing times:

```sh
gh run view "$RUN_ID" --json attempt,event,createdAt,startedAt,headSha,jobs,url,status,conclusion > run.json
gh run download "$RUN_ID" --name quality-windows-arm64 --dir arm64-quality
gh run view "$RUN_ID" --job "$ARM64_JOB_ID" --log > arm64-job.log
```

Check each command's exit status before reading its output. Take
`ARM64_JOB_ID` from the attempt's jobs, using `build (windows-arm64)` for
direct CI or `release-ci / build (windows-arm64)` for stable Release.
Check the quality artifact's producer URL, built SHA, `quality-base-sha.txt` and
environment. Use the artifact's built SHA for a
PR merge checkout or called Release job. For stable Release, corroborate it
with the immutable release tag. The run head alone may refer to another tree.

Record run creation to workflow start for the visible start delay, and record
job start and finish separately. Job start delay can include predecessor work.
Follow workflow dependencies when identifying the last contributing job.
For direct CI, use creation to successful `CI required`. Release waits for full
reusable CI and separate release equality before publication. Record the
publication job and latest-install completion separately.

On the ARM64 job, record `Build, test, package` and `Quality observations` as
distinct steps. Use the job log's CTest totals and named case timings to
attribute the expensive work. A six-run reference, measured while CI still built
the base, found about 43–45 minutes to direct CI required success and 51–52
minutes to stable latest-install. The base CI test pass then took about 24–26
minutes, including about 13–14 minutes in publisher fault controls. Those
measurements led to the publisher profiling below. Compare the same endpoint and
attributable stage over multiple matching runs before accepting a speedup.

Final source acceptance uses the pull request's genuine stable `main` base. Await the push, verify the
advertised branch SHA, and retain the run attempt, source head, tested merge commit and base separately.
A dispatch that repeats one source does not establish phase-versus-base performance. Complete tracked
acceptance changes before that run; its later planning receipt records the accepted source and does not
claim that a subsequent metadata commit was independently tested.

For final semantic acceptance, take a full run (a release or `ci.yml` dispatch), download all six `hashes-<os>-<arch>` artifacts and
`lane-equality` from that exact commit. Each native artifact contains exactly `commit.txt`, `hashes.txt`, `identity.txt`,
`sweep-share.txt`; each native/PowerPC lane contains exactly `commit.txt`, `hashes.txt`, `identity.txt`. The identity is
the source commit's existing fixture/configuration Git tree plus the full Release
options; both consumers reject matching forged identities. Native comparison uses
`cmake -DDIRECTORY=hashes -DEXPECTED_SHA=FULL_COMMIT_SHA -DMODE=compare -P tests/cmake/hashes.cmake`.
The full native/PowerPC workflow uses `tests/cmake/lane_equality.cmake` after both
normal and release inventories. Require all3088 observations:956 retained plus
82 declared BankSet/expansion groups. Their actual numeric/native/raw/PCM judges
run before writing, including under the PowerPC emulator. Fixture admission and
three-ZIP measurements remain separate authorities. Local schema
controls do not replace full hosted execution. WASM/property remain advisory;
the two existing RetroArch cases retain their own acceptance.

#### Profiling publisher controls

Run the existing harness from the repository root in a disposable physical
directory. On macOS, resolve the temporary path before passing it to CMake.

```sh
scratch=$(mktemp -d "${TMPDIR:-/tmp}/muhtari-publish.XXXXXXXX")
scratch=$(cd "$scratch" && pwd -P)
cmake "-DROOT=$PWD" "-DWORK=$scratch/publish" -P tests/policy/publish.cmake &&
  cat "$scratch/publish/profile-ms.txt"
```

A successful run writes one elapsed-millisecond value per group after the
last assertion passes. A standard run covers setup, missing and valid
preparation, strict notice rejection, malformed inputs, the rehearsal
lifecycle, attestation and version checks, workflow lookups and permissions,
stable release targets, and dispatch gates. The real SDK archive group
appears when production archive controls are enabled. Remove the temporary
directory after reading the results.

In the completed Windows ARM64 job log, find `publish profile:` under
`Quality observations`. Match its built SHA to
the quality artifacts. `ctest_s` is the whole-test elapsed time and
`group_ms` lists control-group elapsed times. Older sources have whole-test
time and unavailable group data. Treat a missing group, a fixed or reversed
clock, or a large discrepancy with the CTest total as unusable for comparison.
Retain the run, attempt, runner image, toolchain, inventory and pinned input
identities. Compare candidate with candidate.
Require repeated whole-test improvement beyond observed variation and the
same fault verdicts before accepting a speedup.

The v15.0 Windows ARM64 samples put about 93% of the test in the rehearsal
lifecycle and attestation groups, with a 43-second spread in whole-test time.
The measured cost supports investigating those groups if a specific,
coverage-preserving change emerges. The existing harness was retained.

## Weekly digest

`policy.digest.controls` uses CMake's native PATH modification so the same fake-API controls run on Windows
and POSIX hosts; its semicolon-path case prevents CMake list expansion from breaking executable lookup.
Output directories resolve through the shell so relative and Windows drive-rooted paths share one contract.
The controls also exercise native jq CRLF output; binary mode keeps its shell scalars and TSV records intact.

The Maintenance digest workflow previews one public report, with structured evidence as a downloadable artifact
and Markdown in its job summary. Mondays at 06:00 UTC it updates the one open issue labelled `digest`. Scheduling
is best effort; use **Run workflow** on `main` with **publish** selected to recover a missed report. Pin the issue
once if useful. Read its actionable triage at later phase discussions. PR and feature-branch previews cannot
publish, and the workflow uses no release App credentials. Publishers queue without cancellation.

For local inspection, run `sh scripts/digest.sh preview build/digest`; dates default to the preceding completed
UTC calendar month. Pass start and exclusive end timestamps to inspect another window. Manual dispatch also has
a current-partial-month option. Collection includes all pages and attempts, including cancelled/control cost;
rerun passes are candidates, not proven flakes. Runner minutes and minutes per merged PR sum the jobs that have both start and end times; the report counts as left out the non-skipped jobs that started in the window but have no completion time (a job with no start time is outside the window selection and is not counted). Both figures read unavailable when no job has both timestamps, and the per-PR figure also needs a merged PR in the window. Samples identify their window and run links. Queue/dependency,
compile share, CTest utilization and image/tool history remain explicitly unavailable without matching evidence.
A partial update preserves the prior monthly section; a newer complete month replaces it. Failed required reads
or issue writes fail visibly and leave the previously published success timestamp intact. Duplicate open digest
issues require consolidation before retrying; reports never close other work or change settings.

## Dependabot updates

`.github/dependabot.yml` updates the pinned GitHub Actions weekly; they are the project's only dependencies. Minor
and patch updates come as one grouped pull request and each major update as its own, so a major never holds the
group back. Their commits use the `ci` prefix, which cuts no release. A 7-day cooldown proposes a version only
once it is a week old, so a compromised release pulled within days never reaches the unattended merge; security
updates are not delayed.

`.github/workflows/dependabot-automerge.yml` runs on Dependabot's pull requests only, and only when Dependabot also
triggered the run. That initial eligibility check arms auto-merge; it does not revoke
auto-merge after every later human push. Its `decide` step reads the update type: a patch or minor update turns on squash auto-merge with an App token, which merges once `CI required`
passes; a major update waits for a person to read its release notes and merge it. `policy.dependabot` runs that
decision on synthetic events.


## YM updates

The OPM-only C17 specialization keeps the complete BSD-3 notice and exact
upstream pin. Before changing it, run the independent Yamaha numeric tests and
the receipt-bound sample-by-sample oracle; fixed hashes alone are insufficient.
Keep signed shifts/narrowing explicitly defined, caches and timing instance-owned,
and validation complete before restore. The [YM evidence recipe](hardware/ym2151.md#reproducing-the-evidence)
covers genuine old/new compatibility, real C/runner/loaded-module/Wasm and clean
package consumers. Do not substitute a regenerated current state for an old
producer or a producer loader for an extracted archive. Repeat complete ordinary
and adverse workload windows after a relevant product change; report their
identities and limits separately from structural bounds. No-YM vectors stay fixed.
