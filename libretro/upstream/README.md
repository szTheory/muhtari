# libretro submission package

What is needed to ask libretro to build muhtari and list it in RetroArch's Core Downloader. Nothing here has been
opened or posted in any libretro repository.

## Contents

| File here | Goes to |
|---|---|
| `muhtari_libretro.info` | `libretro/libretro-super`, as `dist/info/muhtari_libretro.info` |
| `muhtari.md` | `libretro/docs`, as `docs/library/muhtari.md` |

The `ci` preset's tests check both files. `libretro.info_upstream` holds the info file to the built one.
`policy.libretro_page` compares only these parts of the page:

- option keys, value labels and defaults, and device names, with the core;
- the geometry and timing fractions with the core, not the rounded decimals;
- extensions, database, display name, licences, firmware names and their Optional mark with the info file, and the
  firmware MD5s with [ASSET_POLICY.md](../../ASSET_POLICY.md);
- the feature rows for Saves, States, Rewind, Netplay, Core Options, RetroArch Cheats, Disk Control and Subsystem;
- the BSD-3-Clause texts, and that no product version appears.

After a change, read the rest of the page against the core by hand: descriptions, controller tables, directories,
firmware behaviour, the other feature rows, limits and links.

## Pre-flight

Run these from the repository root just before posting. Stop at the first one that does not hold.

1. `main` CI is green, and the latest Nightly on `main` passed its four `qualify` jobs:

   ```sh
   gh run list --branch main --limit 5
   gh run list --workflow nightly.yml --branch main --limit 3
   gh run view <run id> --json headSha,jobs --jq '.headSha, (.jobs[] | select(.name|startswith("qualify")) | .name + " " + .conclusion)'
   ```

2. The latest release is published and no release pull request is open (the second command prints nothing):

   ```sh
   gh release view
   gh pr list --label 'autorelease: pending'
   ```

3. The sweep condition in [docs/sweep-results.md](../../docs/sweep-results.md) holds. Read two of its clauses there:
   the latest sweep judged at least two thirds of the pinned entries, and each failed entry has a recorded disposition
   with no known Muhtari fault. The command checks only the third: it exits 0 while the core sources are those of the
   latest recorded sweep.

   ```sh
   git fetch origin main
   git diff --quiet 3b2943612e39 origin/main -- src include host
   ```

   If a newer sweep is recorded there, use its commit. A non-zero exit means: sweep again before submitting.

4. The names are still free. Each command prints `404`:

   ```sh
   curl -s -o /dev/null -w '%{http_code}\n' https://raw.githubusercontent.com/libretro/libretro-super/master/dist/info/muhtari_libretro.info
   curl -s -o /dev/null -w '%{http_code}\n' https://raw.githubusercontent.com/libretro/docs/master/docs/library/muhtari.md
   curl -s -o /dev/null -w '%{http_code}\n' https://git.libretro.com/api/v4/projects/libretro%2Fmuhtari
   ```

5. The ruleset that blocks a force-push to `main` is in place (needs admin rights):

   ```sh
   scripts/apply-repo-settings.sh --check
   ```

## Steps, in order

| Step | Who | What |
|---|---|---|
| 1 | Owner | Authorize posting. |
| 2 | Maintainer, or an agent the owner authorizes | Run the pre-flight. |
| 3 | Same | Info pull request to `libretro/libretro-super`: add `muhtari_libretro.info` under `dist/info/`. |
| 4 | Same | As soon as step 3 is opened, merge a change here: in [README.md](../../README.md) and [docs/libretro.md](../../docs/libretro.md), "has not been submitted" becomes "has been submitted to libretro and is not yet listed", and the first paragraph of this file says what has been posted. |
| 5 | Same | Documentation pull request to `libretro/docs`: add `muhtari.md` under `docs/library/`, with the lines below. |
| 6 | Same | Registration issue on `libretro/libretro-super` linking both (draft at the end). |
| 7 | A libretro maintainer | Creates the mirror and pipeline on `git.libretro.com`. Outside our control; no date is promised. |
| 8 | Anyone | Check that the pipeline builds and that the core appears in the Core Downloader. |
| 9 | Maintainer, only after step 8 | Update what [README.md](../../README.md) and [docs/libretro.md](../../docs/libretro.md) say about the Core Downloader. |

## Lines for libretro/docs

Read at commit `6af93e1508a25f2b1ec3b6495250ec18682f7a96`; check the neighbouring lines again when making the pull
request.

`mkdocs.yml`, under "Atari Emulation", after the "Atari - 7800 (ProSystem)" line:

```yaml
        - 'Atari - 7800 (muhtari)': 'library/muhtari.md'
```

`docs/guides/core-list.md`, in the core table, between the "Mu" and "Mupen64Plus-Next" rows:

```markdown
| [muhtari](../library/muhtari.md) | Atari 7800             | An MIT-licensed Atari 7800 emulator core |
```

`docs/meta/see-also.md`, a new section between "Arcade" and "Atari ST":

```markdown
## Atari 7800

- [Atari - 7800 (muhtari)](../library/muhtari.md)
- [Atari - 7800 (ProSystem)](../library/prosystem.md)
```

`docs/development/licenses.md`, in the "Cores" table, between the "MrpEmu" and "Mupen64Plus" rows (non-commercial
column empty):

```markdown
| [muhtari](../library/muhtari.md)                                                 | [MIT](https://github.com/szTheory/muhtari/blob/main/LICENSE), [BSD-3-Clause and CC0-1.0](https://github.com/szTheory/muhtari/blob/main/THIRD-PARTY-NOTICES.md) |                |
```

`docs/library/bios.md`, after the "ProSystem" row:

```markdown
7800                          | muhtari            | [BIOS information](muhtari.md#bios)
```

No line is added for softpatching, which has not been observed, or for RetroAchievements, whose guide has no core list.

## Registration request draft

Title: **Register muhtari for the libretro buildbot**

```markdown
muhtari is an Atari 7800 emulator core written in C. Please add a buildbot mirror and pipeline for it.

- Repository: https://github.com/szTheory/muhtari
- Licence: MIT, with BSD-3-Clause and CC0-1.0 parts (THIRD-PARTY-NOTICES.md)
- Recipe: .gitlab-ci.yml on main
- Targets: Linux x64, Linux aarch64, Windows x64, macOS x64, macOS arm64
- Core name: muhtari
- Content: not required
- Info file: <info pull request URL>
- Documentation: <documentation pull request URL>

Checks we run:
- CI builds the recipe's Linux x64 job on each code change.
- A nightly run builds with libretro's Linux x64, Linux aarch64 and Windows compilers. Each build must give the same
  test hashes as CI's build and pass the libretro host checks.
- The macOS targets of the recipe have no recurring check.
- No libretro pipeline has run.

Compatibility: see the documentation page. Nothing beyond it is claimed.
```
