# First-use follow-ups (v12.0 audit items 1-3)

Source: repository reading on `milestone/v16.0-nightly-signal`, 2026-12-15. Nothing was built or run.

## 1. Packaged `.info` matches the generated file

Today `release.archive_contents` only checks that the member exists. `emscripten.bundle` already compares
SHA-256 of `info/muhtari_libretro.info` with `<build>/libretro/muhtari_libretro.info`
(`tests/emscripten/bundle.cmake`, about lines 508-519). Do the same for native.

Edit:
- `tests/cmake/archive_contents.cmake`: in the component loop, when `component STREQUAL "libretro"`,
  `file(SHA256)` both `${out}/info/muhtari_libretro.info` and `${BINARY_DIR}/libretro/muhtari_libretro.info`;
  on mismatch `FATAL_ERROR "archive_contents: ${name}: info/muhtari_libretro.info differs from the build's"`.
  Add the fault to the header comment.
- `tests/release/tests.cmake`: new `release.archive_contents.self_test.info` (label `release`, TIMEOUT 10)
  using `expect_fail.cmake`, `CODE=1`, `REGEX=info/muhtari_libretro.info differs`.
- `tests/inventory/ci.txt` and `tests/inventory/wasm32.txt`: add the new name, sorted.
- `docs/testing.md`, "Release archives": extend the byte-identical bullet with "and `.info` to the build's".

Fault proof: the new fixture is complete (LICENSE, notices, core, `info`) and only the zipped `.info` differs
from `<fixture>/libretro/muhtari_libretro.info`. The real `release.archive_contents` is the pass case.

Traps:
- `docs/testing.md` is 40912 bytes against a 40960 budget (`docs.budgets`). There is room for 48 bytes, so do not
  add a table row or a new bullet without trimming.
- Use a separate fixture root and `zips` directory: the script rejects a second `muhtari-*.zip` in `DIR`, and
  `BINARY_DIR` is both the comparison source and the extraction root.
- Copy the real notices into the new fixture, or it fails on notices first.
- The existing self test stops at the member list, before the new comparison, so it needs no change.
- `quality_evidence.cmake` requires `release.archive_contents` by name; do not rename it.

## 2. Libretro Atari 2600 refusal log

The adapter logs `muhtari: content refused: unsupported: Atari 2600\n` (`libretro/libretro.c` about line 1289;
text from `host/status_text.c`). It sends no on-screen message for this status; adding one is out of scope.

Edit only `tests/libretro/host.c`, in `card()` after the junk-bytes refusal (about line 675):
- build a 4 KiB image with `images_2600` (`../cart/images.h`, already linked);
- reset `log_used` and `log_text[0]`, check `p_load_game` returns 0 and `pixel_format_calls` stays 0;
- `CHECK(strstr(log_text, "muhtari: content refused: unsupported: Atari 2600\n") != NULL)`.

`card()` already runs as `libretro.host.xrgb8888` and `.rgb565`, so there is no new test name or inventory change.

Fault proof: before the 2600 load, reset the log for the junk load and check it does not contain `Atari 2600`
(shows the assertion discriminates). Once, temporarily alter the log format in `libretro.c`, confirm
`ctest -R 'libretro\.host\.(xrgb8888|rgb565)'` fails, restore, and record command and exit status. Mutate the
adapter rather than `status_text.c`, which the runner tests also read.

## 3. Quickstart: get source at the package's tag

Edit only `docs/embedding-quickstart.md`. Derive the version from the extracted package, which ships
`lib/pkgconfig/muhtari.pc` on every OS with a `Version:` line (`cmake/muhtari.pc.in`). Tags are `v<version>`.
From `quickstart-work`, after extracting `library`:

```sh
version=$(sed -n 's/^Version: //p' library/lib/pkgconfig/muhtari.pc)
git clone --depth 1 --branch "v$version" https://github.com/szTheory/muhtari.git source
mkdir -p consumer
cp source/examples/embedding/CMakeLists.txt source/examples/embedding/quickstart.c consumer/
```

Give a PowerShell equivalent for Windows (`Select-String '^Version: (.+)$'`, `Copy-Item`). Mention git as a
prerequisite, add `source/` to the layout diagram, and reword "after saving the linked files". Keep the relative
links for browsing, but say they show `main`, which can be ahead of the download.

Staleness:
- No version literal and no release-please annotation. release-please edits only `version.txt` (no
  `extra-files`), and `release.single_version_source` plus `.next` reject the current or next version anywhere else.
- No test pins this page's text. `docs.budgets` (4381 of 40960 bytes) and `policy.claims_wording` apply.
- `README.md` line 88 already says "matching"; no change. `install_line` pins a different README line.

Verification: once, run both blocks against the latest published release (needs network) and record exit status.
No recurring test is recommended for a prose step.

Traps: on Windows `.pc` may have CRLF endings, so do not offer the `sed` line for Git Bash. The download URL is
`latest`, so never clone `main` or a hard-coded tag.

## Order

2 (test only), 1, then 3. They share no files. Run `docs.budgets`, `release.single_version_source*` and the
inventory check before the full `cmake --workflow --preset ci`.
