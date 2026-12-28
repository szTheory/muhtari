# Hygiene tests, registered only by the hygiene preset (MUHTARI_HYGIENE).

# No personal data, unlisted binary, game image or GPL text in any file git
# would track.
muhtari_add_test(NAME hygiene.tree
  COMMAND ${MUHTARI_SH} ${CMAKE_SOURCE_DIR}/scripts/hygiene.sh --tree
  LABELS hygiene TIMEOUT 60)

# The history scan passes a commit that deletes a listed binary with its row
# and fails one that adds an unlisted binary.
muhtari_add_test(NAME hygiene.history.self_test
  COMMAND ${MUHTARI_SH} ${CMAKE_CURRENT_LIST_DIR}/history_control.sh
    ${CMAKE_SOURCE_DIR}/scripts/hygiene.sh ${CMAKE_BINARY_DIR}/hygiene/history_fixture
  LABELS hygiene TIMEOUT 30)

# scripts/planning.sh check refuses a planning clone that is missing, dirty,
# holding a stash or ahead of origin/main, over throwaway repositories.
muhtari_add_test(NAME hygiene.planning_check.self_test
  COMMAND ${MUHTARI_SH} ${CMAKE_CURRENT_LIST_DIR}/planning_control.sh
    ${CMAKE_SOURCE_DIR}/scripts/planning.sh ${CMAKE_BINARY_DIR}/hygiene/planning_fixture
  LABELS hygiene TIMEOUT 30)

# The share-of-work report prints all five buckets for a known change set,
# totals 100.0%, counts only the supplied planning range, and refuses an empty
# range or an unreadable ref without printing a bucket row.
muhtari_add_test(NAME hygiene.share_of_work.self_test
  COMMAND ${MUHTARI_SH} ${CMAKE_CURRENT_LIST_DIR}/share_of_work_control.sh
    ${CMAKE_SOURCE_DIR}/scripts/share-of-work.sh ${CMAKE_BINARY_DIR}/hygiene/share_of_work_fixture
  LABELS hygiene TIMEOUT 30)

# The libretro recipe check, without Docker: each broken recipe and refused
# --qualify is rejected by name and the committed recipe passes, up to a source
# tree that does not exist.
string(CONCAT libretro_recipe_regex
  "control: rejected: the macOS x64.*"
  "control: rejected: job libretro-build-windows-x64 must be exactly.*"
  "control: rejected: missing build/pins/wasmtime.*"
  "libretro-linux: no source tree")
muhtari_add_test(NAME hygiene.libretro_recipe.self_test
  COMMAND ${CMAKE_COMMAND}
    "-DCMD=${MUHTARI_SH}$<SEMICOLON>${CMAKE_SOURCE_DIR}/scripts/libretro-linux.sh$<SEMICOLON>--control$<SEMICOLON>--source$<SEMICOLON>${CMAKE_BINARY_DIR}/hygiene/no_source"
    -DCODE=1 "-DREGEX=${libretro_recipe_regex}"
    -P ${CMAKE_CURRENT_LIST_DIR}/../cmake/expect_fail.cmake
  LABELS hygiene TIMEOUT 30)

# Every tracked C file but the vendored libretro.h is formatted as
# .clang-format says.
muhtari_add_test(NAME hygiene.format
  COMMAND ${MUHTARI_SH} -c "cd \"$1\" && ${GIT_EXECUTABLE} ls-files -z '*.c' '*.h' \
':!:libretro/libretro.h' | xargs -0 \"$2\" --dry-run --Werror" sh
    ${CMAKE_SOURCE_DIR} ${MUHTARI_CLANG_FORMAT}
  LABELS hygiene TIMEOUT 60)

# No floating point in the core's text. The self test scans a fixture with
# seven float lines beside three lines that only look like them; the SPDX
# pair shows a licence expression is passed over and the code after it is
# not.
set(hygiene_scripts ${CMAKE_CURRENT_LIST_DIR}/../cmake)
muhtari_add_test(NAME hygiene.no_float
  COMMAND ${CMAKE_COMMAND} "-DROOTS=${CMAKE_SOURCE_DIR}/src$<SEMICOLON>${CMAKE_SOURCE_DIR}/include"
    -P ${hygiene_scripts}/no_float.cmake
  LABELS hygiene TIMEOUT 30)
set(hygiene_fixture ${CMAKE_BINARY_DIR}/hygiene/no_float_fixture)
file(WRITE ${hygiene_fixture}/sample.c "int y = 0x1E5;\nint double_free = 2;\nx = 1.5;\n"
  "z = 0x1p3;\nw = 1e3;\ndouble d;\n#include <math.h>\n#include <float.h>\n"
  "/* SPDX-License-Identifier: MIT AND CC0-1.0 */\n/* SPDX-License-Identifier: MIT */ double e;\n")
set(hygiene_cmd ${CMAKE_COMMAND} -DROOTS=${hygiene_fixture} -P ${hygiene_scripts}/no_float.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME hygiene.no_float.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=sample.c:3: x = 1.5.*sample.c:8: #include <float.h>.*sample.c:10: .*no_float: 7 lines"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene TIMEOUT 30)

# The clang static analyzer finds nothing in the core. The Annex K check is
# off: the core may call only the C memory functions (abi.undefined), and the
# _s variants it asks for are optional in C11 and absent from glibc.
muhtari_add_test(NAME hygiene.analyzer
  COMMAND ${MUHTARI_SH} -c "cd \"$1\" && \"$2\" -p \"$3\" --quiet \
-checks='-*,clang-analyzer-*,-clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling' \
--warnings-as-errors='*' src/*.c" sh
    ${CMAKE_SOURCE_DIR} ${MUHTARI_CLANG_TIDY} ${CMAKE_BINARY_DIR}
  LABELS hygiene TIMEOUT 120)

# Every pins.txt row is well formed, and scripts/fetch-pin.sh bounds its
# download with --connect-timeout 10 and --max-time 120. The self test drops
# each flag from a copy and must name it. The separate self test runs
# scripts/fetch-pin.sh on a row whose digest is wrong for its file, which must
# stop before DEST is touched.
muhtari_add_test(NAME policy.pins
  COMMAND ${CMAKE_COMMAND} -DPINS=${CMAKE_SOURCE_DIR}/pins.txt
    -DSCRIPT=${CMAKE_SOURCE_DIR}/scripts/fetch-pin.sh -DSELFTEST=ON
    -DWORK=${CMAKE_BINARY_DIR}/hygiene/pins_script_fixture
    -P ${hygiene_scripts}/pins.cmake
  LABELS hygiene policy TIMEOUT 10)
set(hygiene_pins ${CMAKE_BINARY_DIR}/hygiene/pins_fixture)
file(WRITE ${hygiene_pins}/payload.txt "not the pinned bytes\n")
string(REPEAT "0" 64 hygiene_zeros)
file(WRITE ${hygiene_pins}/pins.txt "payload 1 file://${hygiene_pins}/payload.txt ${hygiene_zeros}\n")
set(hygiene_cmd ${CMAKE_COMMAND} -E env PINS=${hygiene_pins}/pins.txt
  ${MUHTARI_SH} ${CMAKE_SOURCE_DIR}/scripts/fetch-pin.sh payload ${hygiene_pins}/dest)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.pins.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1 "-DREGEX=payload: sha256 mismatch"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# Every manifest row matches its file and every fixture has a row. The self
# test runs the check on a copy of the manifest whose sample digest is zeros,
# which must name the sample.
set(hygiene_manifest ${CMAKE_SOURCE_DIR}/tests/roms/manifest.txt)
muhtari_add_test(NAME policy.rom_hash_coverage
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DMANIFEST=${hygiene_manifest}
    -P ${hygiene_scripts}/rom_hash_coverage.cmake
  LABELS hygiene policy TIMEOUT 30)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${hygiene_manifest})
file(READ ${hygiene_manifest} hygiene_rows)
string(REGEX REPLACE "(\ntests/vectors/6502-sample\\.n65v\t[^\t\n]*\t[^\t\n]*\t[^\t\n]*\t)[0-9a-f]+"
  "\\1${hygiene_zeros}" hygiene_bad_rows "${hygiene_rows}")
if(hygiene_bad_rows STREQUAL hygiene_rows)
  message(FATAL_ERROR "policy.rom_hash_coverage.self_test: no sample row in ${hygiene_manifest}")
endif()
set(hygiene_bad_manifest ${CMAKE_BINARY_DIR}/hygiene/rom_hash_fixture/manifest.txt)
file(WRITE ${hygiene_bad_manifest} "${hygiene_bad_rows}")
set(hygiene_cmd ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DMANIFEST=${hygiene_bad_manifest}
  -P ${hygiene_scripts}/rom_hash_coverage.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.rom_hash_coverage.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=tests/vectors/6502-sample\\.n65v: sha256 is [0-9a-f]+, the manifest says 0+"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# Pull-request titles and bodies. Each fixture line is want|title|body, the
# body with \n escapes; scripts/check-title.sh must give every want, and the
# fixtures must hold both kinds, so a check that passes or fails everything
# fails here.
set(hygiene_titles [=[
script=$1
passes=0
fails=0
while IFS='|' read -r want title body
do
  if [ -z "$want" ]
  then continue
  fi
  if printf '%b\n' "$body" | sh "$script" "$title" > /dev/null 2>&1
  then got=pass
  else got=fail
  fi
  if [ "$got" != "$want" ]
  then
    echo "policy.title: want $want, got $got: $title|$body"
    exit 1
  fi
  if [ "$want" = pass ]
  then passes=$((passes + 1))
  else fails=$((fails + 1))
  fi
done < "$2"
echo "policy.title: $passes pass and $fails fail fixtures"
[ "$passes" -gt 0 ] && [ "$fails" -gt 0 ]
]=])
muhtari_add_test(NAME policy.title
  COMMAND ${MUHTARI_SH} -c "${hygiene_titles}" sh ${CMAKE_SOURCE_DIR}/scripts/check-title.sh
    ${CMAKE_CURRENT_LIST_DIR}/fixtures/titles.txt
  LABELS hygiene policy TIMEOUT 30)

# The CI required roll-up, run on synthetic needs. The self test runs it on a
# copy of ci.yml whose program ignores heavy, which must let a skipped build
# through and so fail the case that names it.
set(hygiene_ci ${CMAKE_SOURCE_DIR}/.github/workflows/ci.yml)
muhtari_add_test(NAME policy.ci_required
  COMMAND ${CMAKE_COMMAND} -DCI_YML=${hygiene_ci} -DJQ=${MUHTARI_JQ} -DREPORT_ONLY=wasm32-build,wasm32-compare
    -P ${hygiene_scripts}/ci_required.cmake
  LABELS hygiene policy TIMEOUT 30)
file(READ ${hygiene_ci} hygiene_yml)
string(REPLACE "$heavy == \"false\" and " "" hygiene_yml "${hygiene_yml}")
file(WRITE ${CMAKE_BINARY_DIR}/hygiene/ci_required_fixture/ci.yml "${hygiene_yml}")
set(hygiene_cmd ${CMAKE_COMMAND} -DCI_YML=${CMAKE_BINARY_DIR}/hygiene/ci_required_fixture/ci.yml
  -DJQ=${MUHTARI_JQ} -DREPORT_ONLY=wasm32-build,wasm32-compare -P ${hygiene_scripts}/ci_required.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.ci_required.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=build skipped when heavy=true: want fail, got exit 0"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# Missing compilation or quality dependencies must fail the actual roll-up audit.
foreach(omitted be32 quality library libretro)
  file(READ ${hygiene_ci} hygiene_yml)
  string(REGEX REPLACE ", ${omitted}([] ,])" "\\1" hygiene_yml "${hygiene_yml}")
  file(WRITE ${CMAKE_BINARY_DIR}/hygiene/ci_required_omission/${omitted}.yml "${hygiene_yml}")
  set(hygiene_cmd ${CMAKE_COMMAND} -DCI_YML=${CMAKE_BINARY_DIR}/hygiene/ci_required_omission/${omitted}.yml
    -DJQ=${MUHTARI_JQ} -DREPORT_ONLY=wasm32-build,wasm32-compare -P ${hygiene_scripts}/ci_required.cmake)
  execute_process(COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=job ${omitted} is not in CI required" -P ${hygiene_scripts}/expect_fail.cmake
    COMMAND_ERROR_IS_FATAL ANY)
endforeach()

# The Dependabot auto-merge decision, run on synthetic events. The self test
# runs it on a copy of the workflow whose program merges majors, which must
# fail the case that names them.
set(hygiene_dependabot ${CMAKE_SOURCE_DIR}/.github/workflows/dependabot-automerge.yml)
muhtari_add_test(NAME policy.dependabot
  COMMAND ${CMAKE_COMMAND} -DWORKFLOW=${hygiene_dependabot} -DJQ=${MUHTARI_JQ}
    -P ${hygiene_scripts}/dependabot.cmake
  LABELS hygiene policy TIMEOUT 30)
file(READ ${hygiene_dependabot} hygiene_yml)
string(REPLACE "else \"wait\" end" "else \"merge\" end" hygiene_yml "${hygiene_yml}")
file(WRITE ${CMAKE_BINARY_DIR}/hygiene/dependabot_fixture/dependabot-automerge.yml "${hygiene_yml}")
set(hygiene_cmd ${CMAKE_COMMAND}
  -DWORKFLOW=${CMAKE_BINARY_DIR}/hygiene/dependabot_fixture/dependabot-automerge.yml
  -DJQ=${MUHTARI_JQ} -P ${hygiene_scripts}/dependabot.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.dependabot.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=semver-major: want wait, got 'merge'"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# The changes job's classifier: heavy=false for planning-only paths, or for
# exactly the three release-please metadata files when its caller confirms the
# same-repository release branch; release_push=true only for a release-please
# merge whose diff is those three files. Mismatches fail closed.
set(hygiene_classify [=[
script=$1
workflow=$2
jq_filter=$3
jq=$4
cases=0
check() {
  cases=$((cases + 1))
  got=$(printf '%b' "$2" | sh "$script" "${3-2}" "${4-}")
  if [ "$got" != "heavy=$1" ]
  then
    echo "ci.classify: want heavy=$1, got $got for: $2"
    exit 1
  fi
}
check_release() {
  cases=$((cases + 1))
  got=$(printf '%b' "$2" | sh "$script" "$3" false "$4")
  want="heavy=${5-true}
release_push=$1"
  if [ "$got" != "$want" ]
  then
    echo "ci.classify: want heavy=${5-true} release_push=$1, got $got for: $2 subject: $4"
    exit 1
  fi
}
check true '.planning/STATE.md\nsrc/core.c\n'
check true 'src/core.c\n.planning/core.c\n'
# Documentation-path fallbacks. A documentation edit, deletion, rename or
# mode-only change never takes a lighter route than full CI, and an incomplete
# listing or a listing/count mismatch still fails closed to heavy=true. These
# pin the rules a docs-only heavy-skip route would have relied on.
check true 'README.md\nsrc/core.c\n'
check true 'docs/runner.md\nsrc/core.c\n'
check true 'docs/runner.md\n'
check true 'docs/old.md\ndocs/new.md\n'
check true 'include/muhtari.h\n'
check true 'libretro/muhtari_libretro.info.in\n'
check true 'docs/status.md\n' 0
check true 'docs/status.md\n' 3001
check true ''
check true '\n\n'
check true '(listing failed)\n'
check true '.planning-notes/a.md\n'
check true 'docs/.planning/a.md\n'
check false '.planning/STATE.md\n.planning/phases/01/a.md\n'
check false '.planning/STATE.md'
check false '.planning/STATE.md\n' 3000
check true '.planning/STATE.md\n' 3001
check true '.planning/STATE.md\n' ''
check true '.planning/STATE.md\n' 'x'
check false '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\n' 3 true
check false 'version.txt\n.release-please-manifest.json\nCHANGELOG.md\n' 3 true
check true '.release-please-manifest.json\nCHANGELOG.md\n' 2 true
check true '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\nsrc/core.c\n' 4 true
check true '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\nversion.txt\n' 3 true
check true '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\n' 4 true
check true '.planning/STATE.md\n' 1 true
check true '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\n' 3 false
check_release true '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\n' 3 'chore(main): release 9.9.9'
check_release true 'version.txt\n.release-please-manifest.json\nCHANGELOG.md\n' 3 'chore(main): release 9.9.9'
check_release false '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\n' 3 'chore(main): update the ladder'
check_release false '.release-please-manifest.json\nCHANGELOG.md\n' 2 'chore(main): release 9.9.9'
check_release false '.release-please-manifest.json\nCHANGELOG.md\nversion.txt\nsrc/core.c\n' 4 'chore(main): release 9.9.9'
check_release false '.release-please-manifest.json\n.release-please-manifest.json\nversion.txt\n' 3 'chore(main): release 9.9.9'
check_release false '.planning/STATE.md\n' 1 'chore(main): release 9.9.9' false
check_release false '.release-please-manifest.json\nCHANGELOG.md\nsrc/core.c\n' 3 'chore(main): release 9.9.9'
check_release false '(listing failed)\n' 1 'chore(main): release 9.9.9'
paths=$(printf '%s' '[{"filename":".release-please-manifest.json\n"},{"filename":"CHANGELOG.md"},{"filename":"version.txt"}]' | "$jq" -r -f "$jq_filter")
check true "$paths" 3 true
paths=$(printf '%s' '[{"filename":".release-please-manifest.json\nCHANGELOG.md"},{"filename":"version.txt"},{"filename":"\n"}]' | "$jq" -r -f "$jq_filter")
check true "$paths" 3 true
paths=$(printf '%s' '[{"filename":".release-please-manifest.json","previous_filename":"CHANGELOG.md\nversion.txt"},{"filename":"CHANGELOG.md"},{"filename":"version.txt"}]' | "$jq" -r -f "$jq_filter")
check true "$paths" 3 true
paths=$(printf '%s' '[{"filename":"docs/new.md","previous_filename":"docs/old.md"}]' | "$jq" -r -f "$jq_filter")
check true "$paths" 2
check true '.planning/STATE.md\n' 3001 false
check false '.planning/STATE.md\n' 1 false
check true 'src/core.c\n' 1 false
echo "ci.classify: $cases lists"
if ! grep -F 'RELEASE_METADATA_PR: ${{ github.event.pull_request.head.repo.full_name == github.repository && github.event.pull_request.head.ref == '\''release-please--branches--main'\'' && github.event.pull_request.base.ref == '\''main'\'' }}' "$workflow" > /dev/null
then
  echo "ci.classify: trusted release guard missing"
  exit 1
fi
if ! grep -F 'sh scripts/classify-changes.sh "$CHANGED" "$RELEASE_METADATA_PR"' "$workflow" > /dev/null
then
  echo "ci.classify: release flag is not connected to the classifier"
  exit 1
fi
if ! grep -F 'jq -r -f scripts/classify-pr-paths.jq' "$workflow" > /dev/null
then
  echo "ci.classify: line-safe API path filter is not connected to the classifier"
  exit 1
fi
if ! grep -F 'sh scripts/classify-changes.sh "$CHANGED" false' "$workflow" > /dev/null
then
  echo "ci.classify: push classification is not connected to the classifier"
  exit 1
fi
if ! grep -F "github.event_name == 'push' && !inputs.ref" "$workflow" > /dev/null
then
  echo "ci.classify: push classification does not exclude release calls"
  exit 1
fi
echo "ci.classify: trusted release guard present"
]=])
muhtari_add_test(NAME ci.classify
  COMMAND ${MUHTARI_SH} -c "${hygiene_classify}" sh ${CMAKE_SOURCE_DIR}/scripts/classify-changes.sh
    ${hygiene_ci} ${CMAKE_SOURCE_DIR}/scripts/classify-pr-paths.jq ${MUHTARI_JQ}
  LABELS hygiene TIMEOUT 30)
file(READ ${hygiene_ci} hygiene_yml)
string(REPLACE "github.event.pull_request.head.repo.full_name == github.repository"
  "github.event.pull_request.head.repo.full_name != github.repository" hygiene_bad_yml "${hygiene_yml}")
if(hygiene_bad_yml STREQUAL hygiene_yml)
  message(FATAL_ERROR "ci.classify.workflow_guard.self_test: trusted-branch guard fixture was unchanged")
endif()
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/hygiene/classifier_guard_fixture)
file(WRITE ${CMAKE_BINARY_DIR}/hygiene/classifier_guard_fixture/ci.yml "${hygiene_bad_yml}")
set(hygiene_cmd ${MUHTARI_SH} -c "${hygiene_classify}" sh
  ${CMAKE_SOURCE_DIR}/scripts/classify-changes.sh
  ${CMAKE_BINARY_DIR}/hygiene/classifier_guard_fixture/ci.yml
  ${CMAKE_SOURCE_DIR}/scripts/classify-pr-paths.jq ${MUHTARI_JQ})
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME ci.classify.workflow_guard.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=ci.classify: trusted release guard missing"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene TIMEOUT 30)

# Every workflow timeout names a run ID or says provisional. The self test
# scans a fixture with two good lines and two bad ones.
muhtari_add_test(NAME hygiene.timeout_comments
  COMMAND ${CMAKE_COMMAND} -DDIR=${CMAKE_SOURCE_DIR}/.github/workflows -P ${hygiene_scripts}/timeouts.cmake
  LABELS hygiene TIMEOUT 30)
set(hygiene_timeouts ${CMAKE_BINARY_DIR}/hygiene/timeouts_fixture)
file(WRITE ${hygiene_timeouts}/sample.yml "jobs:\n  a:\n    timeout-minutes: 5  # provisional\n"
  "  b:\n    timeout-minutes: 30\n  c:\n    timeout-minutes: 8  # 2 x 3 min, run 38935647258\n"
  "  d:\n    timeout-minutes: 15  # a guess\n")
set(hygiene_cmd ${CMAKE_COMMAND} -DDIR=${hygiene_timeouts} -P ${hygiene_scripts}/timeouts.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME hygiene.timeout_comments.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=sample.yml: timeout-minutes: 30.*sample.yml: timeout-minutes: 15 .*a guess.*timeout_comments: 2 lines"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene TIMEOUT 30)

# The wasm32 build starts with `changes` while the compare job waits for the
# native build; the same comparison rejects a differing hash pair and the
# merged-job fixture is rejected by name.
muhtari_add_test(NAME policy.wasm32_split.controls
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
    -DWORK=${CMAKE_BINARY_DIR}/policy/wasm32_split_fixture
    -P ${CMAKE_SOURCE_DIR}/tests/policy/wasm32_split.cmake
  LABELS hygiene policy TIMEOUT 10)

# A release-please merge must not run the direct heavy jobs twice: release_push
# guards every direct job, a call that names a commit is never guarded, and
# Release and Nightly stay enabled. The control rejects a removed build guard
# and a lost inputs.ref bypass by name.
muhtari_add_test(NAME policy.release_push.controls
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DSELFTEST=ON
    -DWORK=${CMAKE_BINARY_DIR}/policy/release_push_fixture
    -P ${CMAKE_SOURCE_DIR}/tests/policy/release_push.cmake
  LABELS hygiene policy TIMEOUT 10)

# The test-inventory ratchet: a test cannot leave an inventory, a count cannot
# grow past its cap, and a row cannot be unsorted or duplicated, without a
# named failure. The control runs the real ci.yml assertion and both of its
# fault copies, then nine fixture cases over a throwaway git repository.
muhtari_add_test(NAME policy.inventory_ratchet.controls
  COMMAND ${CMAKE_COMMAND} -DCI_YML=${hygiene_ci} -DGIT=${GIT_EXECUTABLE}
    -DSELFTEST=ON -DWORK=${CMAKE_BINARY_DIR}/policy/inventory_ratchet_fixture
    -P ${CMAKE_SOURCE_DIR}/tests/cmake/inventory_ratchet.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local

# The ratchet itself over the live inventories: a row that leaves a cap, loses
# its sort or repeats a name fails locally, before a push reaches hosted
# hygiene. The base-diff half (added and removed rows against the pull
# request's base) still needs a git base and stays hosted.
muhtari_add_test(NAME policy.inventory_ratchet
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/tests/cmake/inventory_ratchet.cmake
  LABELS hygiene policy TIMEOUT 10)

# A lane's JUnit summary names its five slowest tests, its failures and its
# skip count without gating the job; a missing JUnit is a note and a JUnit
# with no testcases is a named fault. The control proves the fixture content
# and, from ci.yml, that every lane that writes a JUnit carries the step.
muhtari_add_test(NAME policy.junit_summary.controls
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DSELFTEST=ON
    -DWORK=${CMAKE_BINARY_DIR}/policy/junit_summary_fixture
    -P ${hygiene_scripts}/junit_summary.cmake
  LABELS hygiene policy TIMEOUT 10)  # provisional, n=1, local

# A reusable-workflow call must grant at least the called workflow's union of
# permissions; GitHub validates nested-job permissions at parse time, so an
# under-granted call makes the whole workflow un-dispatchable. The self test
# drops actions: read and a whole permissions block from a fixture caller.
muhtari_add_test(NAME policy.workflow_permissions.controls
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DSELFTEST=ON
    -DWORK=${CMAKE_BINARY_DIR}/policy/workflow_permissions_fixture
    -P ${CMAKE_SOURCE_DIR}/tests/policy/workflow_permissions.cmake
  LABELS hygiene policy TIMEOUT 10)

# The real release.yml and nightly.yml callers must grant the real called
# workflows' unions. The controls above prove the check can fail; this runs it
# on the repository, so an under-granted real call is caught here rather than
# at GitHub's parse-time startup_failure.
muhtari_add_test(NAME policy.workflow_permissions
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/tests/policy/workflow_permissions.cmake
  LABELS hygiene policy TIMEOUT 10)

# A workflow that calls a scripts/*.sh file committed 100644 fails at its
# first hosted step. The self test's fixture must name the bare calls in a
# literal and a folded block, ignore a sh-prefixed call and a paths: entry,
# and fail closed on an export with no .git.
muhtari_add_test(NAME policy.workflow_scripts
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DGIT=${GIT_EXECUTABLE}
    -P ${CMAKE_SOURCE_DIR}/tests/policy/workflow_scripts.cmake
  LABELS hygiene policy TIMEOUT 30)
muhtari_add_test(NAME policy.workflow_scripts.self_test
  COMMAND ${CMAKE_COMMAND} -DGIT=${GIT_EXECUTABLE} -DSELFTEST=ON
    -DWORK=${CMAKE_BINARY_DIR}/policy/workflow_scripts_fixture
    -P ${CMAKE_SOURCE_DIR}/tests/policy/workflow_scripts.cmake
  LABELS hygiene policy TIMEOUT 30)

# The release's asset set. The native ZIPs each hold LICENSE; the portable ZIP
# is a valid synthetic source-bound package with matching producer evidence.
# Keep the real firmware scan and six build legs' commit.txt receipts in the
# required positive path. The self test omits one native ZIP and must report it.
set(hygiene_publish ${CMAKE_BINARY_DIR}/hygiene/publish_set)
file(REMOVE_RECURSE ${hygiene_publish})
file(COPY ${CMAKE_SOURCE_DIR}/LICENSE DESTINATION ${hygiene_publish}/stage)
execute_process(
  COMMAND ${CMAKE_COMMAND} -E tar cf ${hygiene_publish}/one.zip --format=zip LICENSE
  WORKING_DIRECTORY ${hygiene_publish}/stage
  COMMAND_ERROR_IS_FATAL ANY)
file(MAKE_DIRECTORY ${hygiene_publish}/full ${hygiene_publish}/short)
foreach(c library runner libretro)
  foreach(o linux macos windows)
    foreach(a x64 arm64)
      file(COPY_FILE ${hygiene_publish}/one.zip ${hygiene_publish}/full/muhtari-${c}-${o}-${a}.zip
        INPUT_MAY_BE_RECENT)
      if(NOT "${c}-${o}-${a}" STREQUAL "runner-windows-x64")
        file(COPY_FILE ${hygiene_publish}/one.zip
          ${hygiene_publish}/short/muhtari-${c}-${o}-${a}.zip INPUT_MAY_BE_RECENT)
      endif()
    endforeach()
  endforeach()
endforeach()
foreach(leg RANGE 1 6)
  file(WRITE ${hygiene_publish}/full/legs/${leg}/commit.txt "fixture\n")
  file(WRITE ${hygiene_publish}/short/legs/${leg}/commit.txt "fixture\n")
endforeach()

include("${CMAKE_SOURCE_DIR}/tests/emscripten/bundle.cmake")
_muhtari_bundle_synthetic_inputs("${CMAKE_SOURCE_DIR}" "${hygiene_publish}/portable-control"
  hygiene_bundle_build hygiene_bundle_archive hygiene_bundle_commit hygiene_bundle_notices
  hygiene_bundle_native hygiene_bundle_fixture)
foreach(leg RANGE 1 6)
  file(WRITE "${hygiene_publish}/full/legs/${leg}/commit.txt" "${hygiene_bundle_commit}\n")
  file(WRITE "${hygiene_publish}/short/legs/${leg}/commit.txt" "${hygiene_bundle_commit}\n")
endforeach()
foreach(dist IN ITEMS full short)
  set(evidence "${hygiene_publish}/${dist}/emscripten-evidence")
  file(MAKE_DIRECTORY "${evidence}/emscripten" "${evidence}/ci/tests/emscripten")
  file(COPY "${hygiene_bundle_build}/libretro" DESTINATION "${evidence}/emscripten")
  file(COPY_FILE "${hygiene_bundle_native}" "${evidence}/ci/tests/emscripten/native.json")
  file(COPY_FILE "${hygiene_bundle_archive}"
    "${hygiene_publish}/${dist}/muhtari-libretro-emscripten.zip")
endforeach()

set(hygiene_publish_driver "${hygiene_publish}/validator-driver.cmake")
set(hygiene_notice_lines "")
foreach(record IN LISTS hygiene_bundle_notices)
  string(APPEND hygiene_notice_lines "  \"${record}\"\n")
endforeach()
file(WRITE "${hygiene_publish_driver}"
  "include(\"${CMAKE_SOURCE_DIR}/tests/emscripten/bundle.cmake\")\n"
  "set(notice_digests\n${hygiene_notice_lines})\n"
  "muhtari_bundle_validate(\"\${ARCHIVE}\" \"\${ROOT}\" \"\${BUILD}\" \"\${WORK}\" \"\${EXPECTED_SHA}\" \"\${notice_digests}\" \"\${NATIVE}\")\n")
file(WRITE "${hygiene_publish}/cmake" [=[#!/bin/sh
set -eu
if [ "$#" -eq 10 ]; then
  [ "$1" = "-DMODE=validate" ] || exit 91
  [ "$2" = "-DROOT=$PUBLISH_EXPECTED_ROOT" ] || exit 91
  [ "$3" = "-DBUILD=$PUBLISH_EXPECTED_BUILD" ] || exit 91
  [ "$4" = "-DWORK=$PUBLISH_EXPECTED_WORK" ] || exit 91
  [ "$5" = "-DEXPECTED_SHA=$PUBLISH_EXPECTED_SHA" ] || exit 91
  [ "$6" = "-DARCHIVE=$PUBLISH_EXPECTED_ARCHIVE" ] || exit 91
  [ "$7" = "-DNATIVE=$PUBLISH_EXPECTED_NATIVE" ] || exit 91
  [ "$8" = "-DFIXTURE=$PUBLISH_EXPECTED_FIXTURE" ] || exit 91
  [ "$9" = "-P" ] || exit 91
  [ "${10}" = "$PUBLISH_EXPECTED_CHECKER" ] || exit 91
  printf 'validate\n' >> "$PUBLISH_WORK/calls"
  exec "$PUBLISH_REAL_CMAKE" "-DARCHIVE=${6#-DARCHIVE=}" \
    "-DROOT=${2#-DROOT=}" "-DBUILD=${3#-DBUILD=}" \
    "-DWORK=${4#-DWORK=}" "-DEXPECTED_SHA=$PUBLISH_EXPECTED_SHA" \
    "-DNATIVE=${7#-DNATIVE=}" -P "$PUBLISH_VALIDATOR_DRIVER"
fi
if [ "$#" -eq 6 ] && [ "${1#-DZIPS=}" != "$1" ]; then
  [ "$2" = "-DFIRMWARE=$PUBLISH_EXPECTED_ROOT/tests/release/firmware.txt" ] || exit 92
  [ "$3" = "-DEXPECTED=$PUBLISH_EXPECTED_ROOT/tests/built/expected.txt" ] || exit 92
  [ "$4" = "-DCARTDB=$PUBLISH_EXPECTED_ROOT/src/cartdb.c" ] || exit 92
  [ "$5" = "-P" ] || exit 92
  [ "$6" = "$PUBLISH_EXPECTED_ROOT/tests/cmake/firmware_scan.cmake" ] || exit 92
  actual=$(printf '%s\n' "${1#-DZIPS=}" | tr ';' '\n' | sed "s|^$PUBLISH_EXPECTED_DIST/||" | LC_ALL=C sort)
  expected=$(
    for c in library runner libretro; do
      for o in linux macos windows; do
        for a in x64 arm64; do printf 'muhtari-%s-%s-%s.zip\n' "$c" "$o" "$a"; done
      done
    done
    echo muhtari-libretro-emscripten.zip
  )
  expected=$(printf '%s\n' "$expected" | LC_ALL=C sort)
  [ "$actual" = "$expected" ] || { echo "firmware scan did not receive exact 19 ZIPs" >&2; exit 93; }
  printf 'firmware\n' >> "$PUBLISH_WORK/calls"
  exec "$PUBLISH_REAL_CMAKE" "$@"
fi
echo "unexpected cmake call: $*" >&2
exit 94
]=])
file(CHMOD "${hygiene_publish}/cmake" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
set(hygiene_publish_check [=[
EXPECTED_SHA="$PUBLISH_EXPECTED_SHA" sh "$1" prepare "$2" || exit 1
names=$(awk '{ print $2 }' "$2/SHA256SUMS")
count=$(printf '%s\n' "$names" | grep -c '^muhtari-.*\.zip$')
if [ "$count" -ne 19 ]
then
  echo "policy.publish_set: $count archives in SHA256SUMS, want 19"
  exit 1
fi
if ! printf '%s\n' "$names" | LC_ALL=C sort -c -u
then
  echo "policy.publish_set: SHA256SUMS is not in C-locale name order"
  exit 1
fi
echo "policy.publish_set: 19 archives in C-locale name order"
]=])
set(hygiene_publish_expected_root "${CMAKE_SOURCE_DIR}/scripts/..")
set(hygiene_publish_expected_build "${hygiene_publish}/full/emscripten-evidence/emscripten")
muhtari_add_test(NAME policy.publish_set
  COMMAND ${CMAKE_COMMAND} -E env
    "CMAKE=${hygiene_publish}/cmake" "PUBLISH_WORK=${hygiene_publish}"
    "PUBLISH_EXPECTED_SHA=${hygiene_bundle_commit}"
    "PUBLISH_REAL_CMAKE=${CMAKE_COMMAND}" "PUBLISH_VALIDATOR_DRIVER=${hygiene_publish_driver}"
    "PUBLISH_EXPECTED_ROOT=${hygiene_publish_expected_root}"
    "PUBLISH_EXPECTED_BUILD=${hygiene_publish_expected_build}"
    "PUBLISH_EXPECTED_WORK=${hygiene_publish_expected_build}/publish-validation"
    "PUBLISH_EXPECTED_ARCHIVE=${hygiene_publish}/full/muhtari-libretro-emscripten.zip"
    "PUBLISH_EXPECTED_NATIVE=${hygiene_publish}/full/emscripten-evidence/ci/tests/emscripten/native.json"
    "PUBLISH_EXPECTED_FIXTURE=${CMAKE_SOURCE_DIR}/scripts/../tests/roms/manifest.txt"
    "PUBLISH_EXPECTED_CHECKER=${CMAKE_SOURCE_DIR}/scripts/../tests/emscripten/bundle.cmake"
    "PUBLISH_EXPECTED_DIST=${hygiene_publish}/full"
    ${MUHTARI_SH} -c "${hygiene_publish_check}" sh ${CMAKE_SOURCE_DIR}/scripts/publish.sh
    ${hygiene_publish}/full
  LABELS hygiene policy TIMEOUT 30)
set(hygiene_cmd ${CMAKE_COMMAND} -E env "EXPECTED_SHA=${hygiene_bundle_commit}"
  "PUBLISH_EXPECTED_SHA=${hygiene_bundle_commit}"
  "CMAKE=${hygiene_publish}/cmake" "PUBLISH_WORK=${hygiene_publish}"
  "PUBLISH_REAL_CMAKE=${CMAKE_COMMAND}" "PUBLISH_VALIDATOR_DRIVER=${hygiene_publish_driver}"
  "PUBLISH_EXPECTED_ROOT=${hygiene_publish_expected_root}"
  "PUBLISH_EXPECTED_BUILD=${hygiene_publish}/short/emscripten-evidence/emscripten"
  "PUBLISH_EXPECTED_WORK=${hygiene_publish}/short/emscripten-evidence/emscripten/publish-validation"
  "PUBLISH_EXPECTED_ARCHIVE=${hygiene_publish}/short/muhtari-libretro-emscripten.zip"
  "PUBLISH_EXPECTED_NATIVE=${hygiene_publish}/short/emscripten-evidence/ci/tests/emscripten/native.json"
  "PUBLISH_EXPECTED_FIXTURE=${CMAKE_SOURCE_DIR}/scripts/../tests/roms/manifest.txt"
  "PUBLISH_EXPECTED_CHECKER=${CMAKE_SOURCE_DIR}/scripts/../tests/emscripten/bundle.cmake"
  "PUBLISH_EXPECTED_DIST=${hygiene_publish}/short"
  ${MUHTARI_SH} ${CMAKE_SOURCE_DIR}/scripts/publish.sh prepare ${hygiene_publish}/short)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.publish_set.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=publish: missing muhtari-runner-windows-x64.zip"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)
# Fault prevented: a release verifies against a pull request's attestation.
# verify on a release tag with a pull request's ref must refuse before any
# network call.
set(hygiene_cmd ${CMAKE_COMMAND} -E env GITHUB_REPOSITORY=fixture/fixture SOURCE_REF=refs/pull/1/merge
  ${MUHTARI_SH} ${CMAKE_SOURCE_DIR}/scripts/publish.sh verify fixture-release ${hygiene_publish}/full)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.publish_ref
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=publish: fixture-release verifies only from refs/heads/main, not refs/pull/1/merge"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# Fault prevented: a cartridge table edited by hand, or left behind by a
# change to its generator. The generator runs over the pinned MAME lists
# (fetched before configure, see CMakeLists.txt) into the build directory, and
# its output must equal src/cartdb.c byte for byte. The self test compares
# against a copy of src/cartdb.c with one byte changed, which must fail.
set(hygiene_cartdb [=[
"$1" "-DA7800=$3" "-DA2600=$4" "-DOUT=$5" -P "$2" || exit 1
if ! "$1" -E compare_files "$6" "$5"
then
  echo "policy.cartdb_generated: src/cartdb.c differs from the generator output. Regenerate it with"
  echo "  cmake -DA7800=$3 -DA2600=$4 -DOUT=src/cartdb.c -P tools/cartdb.cmake"
  exit 1
fi
echo "policy.cartdb_generated: src/cartdb.c equals the generator output"
]=])
set(hygiene_cartdb_args ${CMAKE_COMMAND} ${CMAKE_SOURCE_DIR}/tools/cartdb.cmake
  ${MUHTARI_MAME_PINS}/a7800.xml ${MUHTARI_MAME_PINS}/a2600.xml)
muhtari_add_test(NAME policy.cartdb_generated
  COMMAND ${MUHTARI_SH} -c "${hygiene_cartdb}" sh ${hygiene_cartdb_args}
    ${CMAKE_BINARY_DIR}/hygiene/cartdb/cartdb.c ${CMAKE_SOURCE_DIR}/src/cartdb.c
  LABELS hygiene policy TIMEOUT 30)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/cartdb.c)
file(READ ${CMAKE_SOURCE_DIR}/src/cartdb.c hygiene_rows)
string(FIND "${hygiene_rows}" "{{0x" hygiene_at)
if(hygiene_at EQUAL -1)
  message(FATAL_ERROR "policy.cartdb_generated.self_test: no key row in src/cartdb.c")
endif()
string(SUBSTRING "${hygiene_rows}" 0 ${hygiene_at} hygiene_head)
math(EXPR hygiene_at "${hygiene_at} + 4")
string(SUBSTRING "${hygiene_rows}" ${hygiene_at} -1 hygiene_tail)
file(WRITE ${CMAKE_BINARY_DIR}/hygiene/cartdb_fixture/cartdb.c "${hygiene_head}{{1x${hygiene_tail}")
set(hygiene_cmd ${MUHTARI_SH} -c "${hygiene_cartdb}" sh ${hygiene_cartdb_args}
  ${CMAKE_BINARY_DIR}/hygiene/cartdb_fixture/generated.c
  ${CMAKE_BINARY_DIR}/hygiene/cartdb_fixture/cartdb.c)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.cartdb_generated.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=src/cartdb\\.c differs from the generator output"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)

# Fault prevented: a ledger whose pinned-list rows are edited by hand, left
# behind by a pin bump, or claim a pass that only metadata supports. The
# generator regenerates every row whose id has no "/" from the pinned MAME list
# into the build directory, the committed ledger must equal that output, and
# each row must be unknown, skipped or unsupported with no evidence.
set(hygiene_softlist ${CMAKE_COMMAND} -DXML=${MUHTARI_MAME_PINS}/a7800.xml
  -DLEDGER=${CMAKE_SOURCE_DIR}/tests/compat/ledger.csv -DCARTDB=${CMAKE_SOURCE_DIR}/src/cartdb.c)
muhtari_add_test(NAME policy.softlist_ledger
  COMMAND ${hygiene_softlist} -DOUT=${CMAKE_BINARY_DIR}/hygiene/softlist/ledger.csv
    -DCHECK=${CMAKE_SOURCE_DIR}/tests/compat/ledger.csv
    -P ${CMAKE_SOURCE_DIR}/tools/softlist_ledger.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/tests/compat/ledger.csv ${MUHTARI_MAME_PINS}/a7800.xml)

# The text of FILE with the first NEEDLE replaced by REPLACEMENT, written to
# DEST. A replacement that changes nothing stops the configure, so a control
# can never compare equal inputs.
function(hygiene_softlist_edit file needle replacement dest)
  file(READ ${file} text)
  string(FIND "${text}" "${needle}" at)
  if(at EQUAL -1 OR needle STREQUAL replacement)
    message(FATAL_ERROR "policy.softlist_ledger: '${needle}' does not change ${file}")
  endif()
  string(SUBSTRING "${text}" 0 ${at} head)
  string(LENGTH "${needle}" length)
  math(EXPR at "${at} + ${length}")
  string(SUBSTRING "${text}" ${at} -1 tail)
  file(WRITE ${dest} "${head}${replacement}${tail}")
  set(hygiene_softlist_head "${head}" PARENT_SCOPE)
endfunction()

set(hygiene_slfix ${CMAKE_BINARY_DIR}/hygiene/softlist_fixture)
set(hygiene_sl_ledger ${CMAKE_SOURCE_DIR}/tests/compat/ledger.csv)
set(hygiene_pinned_xml ${MUHTARI_MAME_PINS}/a7800.xml)
file(READ ${hygiene_pinned_xml} hygiene_sl_xml)
string(REGEX MATCH "<software name=\"([^\"]*)\"" hygiene_unused "${hygiene_sl_xml}")
set(hygiene_first_entry "${CMAKE_MATCH_1}")
if(hygiene_first_entry STREQUAL "")
  message(FATAL_ERROR "policy.softlist_ledger: no <software> entry in ${hygiene_pinned_xml}")
endif()

# A pinned-list row set to pass must be named.
hygiene_softlist_edit(${hygiene_sl_ledger} ",unknown,local,-,-,-,-\n" ",pass,local,-,-,-,-\n"
  ${hygiene_slfix}/pass/ledger.csv)
string(REGEX REPLACE "^.*\n" "" hygiene_row "${hygiene_softlist_head}")
string(REGEX REPLACE ",.*$" "" hygiene_row_id "${hygiene_row}")
set(hygiene_cmd ${hygiene_softlist} -DOUT=${hygiene_slfix}/pass/out.csv
  -DCHECK=${hygiene_slfix}/pass/ledger.csv -P ${CMAKE_SOURCE_DIR}/tools/softlist_ledger.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.softlist_ledger.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=${hygiene_row_id}: a pinned-list row is pass"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local

# An entry renamed by a pin bump must be named.
hygiene_softlist_edit(${hygiene_pinned_xml} "<software name=\"${hygiene_first_entry}\""
  "<software name=\"${hygiene_first_entry}renamed\"" ${hygiene_slfix}/rename/a7800.xml)
set(hygiene_cmd ${CMAKE_COMMAND} -DXML=${hygiene_slfix}/rename/a7800.xml -DLEDGER=${hygiene_sl_ledger}
  -DCARTDB=${CMAKE_SOURCE_DIR}/src/cartdb.c -DOUT=${hygiene_slfix}/rename/out.csv
  -DCHECK=${hygiene_sl_ledger} -P ${CMAKE_SOURCE_DIR}/tools/softlist_ledger.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.softlist_ledger.rename.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=${hygiene_first_entry}: row has no entry in the pinned list"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local

# A slot the generator does not know must be named.
hygiene_softlist_edit(${hygiene_pinned_xml} "<feature name=\"slot\" value=\"a78_"
  "<feature name=\"slot\" value=\"a78_fixture_" ${hygiene_slfix}/slot/a7800.xml)
set(hygiene_cmd ${CMAKE_COMMAND} -DXML=${hygiene_slfix}/slot/a7800.xml -DLEDGER=${hygiene_sl_ledger}
  -DCARTDB=${CMAKE_SOURCE_DIR}/src/cartdb.c -DOUT=${hygiene_slfix}/slot/out.csv
  -P ${CMAKE_SOURCE_DIR}/tools/softlist_ledger.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.softlist_ledger.slot.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=unknown slot.*a78_fixture_"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local

# A cartridge table whose first entry disagrees with the slot table must be
# named by that entry's id. The board digit follows the array's first brace.
file(READ ${CMAKE_SOURCE_DIR}/src/cartdb.c hygiene_cartdb_text)
string(FIND "${hygiene_cartdb_text}" "muhtari__cartdb_7800_entries[] = {\n{" hygiene_at)
if(hygiene_at EQUAL -1)
  message(FATAL_ERROR "policy.softlist_ledger.board.self_test: no entries array in src/cartdb.c")
endif()
string(SUBSTRING "${hygiene_cartdb_text}" ${hygiene_at} -1 hygiene_sl_tail)
string(REGEX MATCH "^[^\n]*\n[{][0-9]+, ([0-9]+)" hygiene_unused "${hygiene_sl_tail}")
set(hygiene_board "${CMAKE_MATCH_1}")
math(EXPR hygiene_other "${hygiene_board} % 5 + 1")
string(LENGTH "${CMAKE_MATCH_0}" hygiene_len)
string(LENGTH "${hygiene_board}" hygiene_digits)
math(EXPR hygiene_len "${hygiene_len} - ${hygiene_digits}")
string(SUBSTRING "${hygiene_sl_tail}" 0 ${hygiene_len} hygiene_before)
string(SUBSTRING "${hygiene_sl_tail}" ${hygiene_len} -1 hygiene_after)
string(SUBSTRING "${hygiene_after}" ${hygiene_digits} -1 hygiene_after)
string(SUBSTRING "${hygiene_cartdb_text}" 0 ${hygiene_at} hygiene_sl_head)
file(WRITE ${hygiene_slfix}/board/cartdb.c
  "${hygiene_sl_head}${hygiene_before}${hygiene_other}${hygiene_after}")
set(hygiene_cmd ${CMAKE_COMMAND} -DXML=${hygiene_pinned_xml} -DLEDGER=${hygiene_sl_ledger}
  -DCARTDB=${hygiene_slfix}/board/cartdb.c -DOUT=${hygiene_slfix}/board/out.csv
  -P ${CMAKE_SOURCE_DIR}/tools/softlist_ledger.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME policy.softlist_ledger.board.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=${hygiene_first_entry}: board is ${hygiene_other} in"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 30)  # provisional, n=1, local

# No tracked file is firmware, a built sample or a known ROM. The self test
# tracks a synthetic 256-byte A78 file in a fixture repository and lists the
# SHA-1 of its last 128 bytes, which must be found once the header is
# stripped.
set(hygiene_scan_lists -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/built/expected.txt
  -DCARTDB=${CMAKE_SOURCE_DIR}/src/cartdb.c -DGIT=${GIT_EXECUTABLE} -DTRACKED=1)
muhtari_add_test(NAME hygiene.firmware_scan
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}
    -DFIRMWARE=${CMAKE_SOURCE_DIR}/tests/release/firmware.txt ${hygiene_scan_lists}
    -P ${hygiene_scripts}/firmware_scan.cmake
  LABELS hygiene TIMEOUT 60)  # provisional, 9 samples
set(hygiene_scan ${CMAKE_BINARY_DIR}/hygiene/firmware_scan_fixture)
file(REMOVE_RECURSE ${hygiene_scan})
string(REPEAT "h" 118 hygiene_pad)
string(REPEAT "synthetic payload, not a ROM. " 5 hygiene_body)
string(SUBSTRING "${hygiene_body}" 0 128 hygiene_body)
file(WRITE ${hygiene_scan}/tree/synthetic.a78 "xATARI7800${hygiene_pad}${hygiene_body}")
string(SHA1 hygiene_sha1 "${hygiene_body}")
file(WRITE ${hygiene_scan}/firmware.txt "sha1 ${hygiene_sha1} synthetic\n")
execute_process(COMMAND ${GIT_EXECUTABLE} init -q WORKING_DIRECTORY ${hygiene_scan}/tree
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${GIT_EXECUTABLE} add synthetic.a78 WORKING_DIRECTORY ${hygiene_scan}/tree
  COMMAND_ERROR_IS_FATAL ANY)
set(hygiene_cmd ${CMAKE_COMMAND} -DROOT=${hygiene_scan}/tree -DFIRMWARE=${hygiene_scan}/firmware.txt
  ${hygiene_scan_lists} -P ${hygiene_scripts}/firmware_scan.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_cmd "${hygiene_cmd}")
muhtari_add_test(NAME hygiene.firmware_scan.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_cmd}" -DCODE=1
    "-DREGEX=synthetic.a78: matches synthetic \\(header stripped\\)"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene TIMEOUT 30)  # provisional, 9 samples

# A stale compatibility page or an oversized document fails here, without
# waiting for a native build.
include(${CMAKE_CURRENT_LIST_DIR}/../policy/version.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../policy/docs.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../abi/api_version.cmake)

# The four no-build documentation checks and their three self tests stay in the
# hygiene inventory. The configure-time equality check catches a name leaving
# only the registration or only the inventory; this pin catches a push that
# drops a name from both.
muhtari_add_test(NAME policy.docs_hygiene
  COMMAND ${CMAKE_COMMAND} -DINVENTORY=${CMAKE_SOURCE_DIR}/tests/inventory/hygiene.txt
    -P ${hygiene_scripts}/hygiene_docs.cmake
  LABELS hygiene policy TIMEOUT 10)
set(hygiene_docs_fixture ${CMAKE_BINARY_DIR}/hygiene/hygiene_docs_fixture)
file(MAKE_DIRECTORY ${hygiene_docs_fixture})
file(WRITE ${hygiene_docs_fixture}/hygiene.txt
  "abi.api_version\tabi,hygiene\ndocs.api_names\thygiene,policy\npolicy.claims_wording\thygiene,policy\npolicy.notices\thygiene,policy\n")
set(hygiene_docs_cmd ${CMAKE_COMMAND} -DINVENTORY=${hygiene_docs_fixture}/hygiene.txt
  -P ${hygiene_scripts}/hygiene_docs.cmake)
string(REPLACE ";" "$<SEMICOLON>" hygiene_docs_cmd "${hygiene_docs_cmd}")
muhtari_add_test(NAME policy.docs_hygiene.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${hygiene_docs_cmd}" -DCODE=1
    "-DREGEX=no longer lists: policy[.]claims_wording[.]self_test"
    -P ${hygiene_scripts}/expect_fail.cmake
  LABELS hygiene policy TIMEOUT 10)
