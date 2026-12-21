# Published-release frontend placement, run as
#   cmake -DROOT=<tree> -DWORK=<scratch> -P frontend_linux.cmake
# Fault prevented: the release frontend check leaving its post-publish and
# weekly placement, or growing a pull-request lane. ci.yml must not call the
# reusable workflow; release.yml must keep the post-publish caller, the weekly
# schedule and the cleanup dependency; the workflow must keep the optional tag,
# the stable resolution, the gate before extraction, the single failure-only
# upload and the exact archive members. Each fault fixture below must be
# rejected by the assertion it breaks.
cmake_minimum_required(VERSION 3.25)

if("${ROOT}" STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: -DROOT is required")
endif()
if(NOT DEFINED CHECK_ONLY AND "${WORK}" STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: -DWORK is required")
endif()

foreach(relative .github/workflows/ci.yml .github/workflows/release.yml
    .github/workflows/frontend-linux.yml tests/cmake/archive_contents.cmake
    tests/release-linux/faults.sh tests/release-linux/check_checksums.sh
    tests/release-linux/check_members.sh tests/release-linux/check_release_bytes.sh
    tests/release/check_sweep.sh tests/release/check_runner_archive.sh)
  if(NOT EXISTS "${ROOT}/${relative}")
    message(FATAL_ERROR "frontend_linux policy: ${ROOT}/${relative} is missing")
  endif()
endforeach()
file(READ "${ROOT}/.github/workflows/ci.yml" ci)
file(READ "${ROOT}/.github/workflows/release.yml" release)
file(READ "${ROOT}/.github/workflows/frontend-linux.yml" frontend)
file(READ "${ROOT}/tests/cmake/archive_contents.cmake" archive)
file(READ "${ROOT}/tests/release-linux/faults.sh" faults)
file(READ "${ROOT}/tests/release-linux/check_release_bytes.sh" release_bytes)
file(READ "${ROOT}/tests/release/check_runner_archive.sh" archive_check)

# The body of one workflow job, from its header to the next key at two spaces.
function(frontend_linux_job text name out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${text}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# One input block under a trigger, so the two tag declarations stay distinct.
function(frontend_linux_input text trigger input out)
  string(REGEX MATCH "\n  ${trigger}:\n((    [^\n]*\n|\n)*)" trigger_block "${text}")
  if(trigger_block STREQUAL "")
    set(${out} "" PARENT_SCOPE)
    return()
  endif()
  string(REGEX MATCH "\n      ${input}:\n((        [^\n]*\n|\n)*)" input_block "${trigger_block}")
  set(${out} "${input_block}" PARENT_SCOPE)
endfunction()

# Whitespace-collapsed text, so fragments match across line wrapping.
function(frontend_linux_flat text out)
  string(REGEX REPLACE "[ \t\r\n]+" " " flat "${text}")
  set(${out} "${flat}" PARENT_SCOPE)
endfunction()

function(frontend_linux_contains text fragment)
  frontend_linux_flat("${text}" flat)
  frontend_linux_flat("${fragment}" needle)
  string(FIND "${flat}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "frontend_linux policy: ${ARGV2}")
  endif()
endfunction()

function(frontend_linux_regex_escape value out)
  string(REPLACE "." "[.]" value "${value}")
  set(${out} "${value}" PARENT_SCOPE)
endfunction()

# 1. No pull-request lane: ci.yml never mentions the reusable workflow.
string(FIND "${ci}" "frontend-linux" ci_mention)
if(NOT ci_mention EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: ci.yml must not call the reusable frontend workflow")
endif()

# 2. The post-publish caller keeps its shape and the release target's tag.
frontend_linux_job("${release}" "frontend-linux-latest" latest)
if(latest STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: release.yml is missing frontend-linux-latest")
endif()
foreach(fragment
    "needs: [release-target, publish]"
    "\${{ !cancelled() && needs.release-target.outputs.release_created == 'true' && needs.publish.result == 'success' }}"
    "uses: ./.github/workflows/frontend-linux.yml"
    "with: tag: \${{ needs.release-target.outputs.tag_name }}")
  frontend_linux_contains("${latest}" "${fragment}"
    "frontend-linux-latest is missing '${fragment}'")
endforeach()

# 3. The weekly trigger and caller: a cron exists (its cadence is the maintainer's),
# the job is schedule-gated, calls the same body and passes no tag.
string(REGEX MATCH "\n  schedule:\n((    [^\n]*\n|\n)*)" schedule_block "${release}")
if(schedule_block STREQUAL "" OR NOT schedule_block MATCHES "cron:")
  message(FATAL_ERROR "frontend_linux policy: release.yml must carry a weekly schedule cron")
endif()
frontend_linux_job("${release}" "frontend-linux-weekly" weekly)
if(weekly STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: release.yml is missing frontend-linux-weekly")
endif()
frontend_linux_contains("${weekly}" "if: github.event_name == 'schedule'"
  "frontend-linux-weekly must be gated to a scheduled event")
frontend_linux_contains("${weekly}" "uses: ./.github/workflows/frontend-linux.yml"
  "frontend-linux-weekly must call the reusable frontend workflow")
if(weekly MATCHES "with:")
  message(FATAL_ERROR "frontend_linux policy: frontend-linux-weekly must resolve the tag, not pass one")
endif()

# 4. Cleanup waits for the post-publish job, never for the weekly one.
frontend_linux_job("${release}" "cleanup" cleanup)
if(cleanup STREQUAL "" OR NOT cleanup MATCHES "needs: \\[rehearsal, install-line, frontend-linux-latest\\]")
  message(FATAL_ERROR "frontend_linux policy: cleanup must need frontend-linux-latest")
endif()
if(cleanup MATCHES "frontend-linux-weekly")
  message(FATAL_ERROR "frontend_linux policy: the weekly job must not be a cleanup dependency")
endif()

# 5. The tag is optional under both triggers, resolved from the stable releases
# collection with the pinned gh, and the moving alias is never named.
foreach(trigger workflow_call workflow_dispatch)
  frontend_linux_input("${frontend}" ${trigger} tag tag_block)
  if(tag_block STREQUAL "" OR NOT tag_block MATCHES "required: false")
    message(FATAL_ERROR "frontend_linux policy: tag input must be optional under both triggers")
  endif()
endforeach()
foreach(fragment
    "INPUT_TAG: \${{ inputs.tag }}"
    "repos/\$GITHUB_REPOSITORY/releases?per_page=100"
    "select(.draft == false and .prerelease == false)"
    "GITHUB_ENV"
    "frontend-linux: tag \$TAG, base"
    "frontend-linux: checker \$(git rev-parse HEAD), release \$TAG"
    "GITHUB_STEP_SUMMARY")
  frontend_linux_contains("${frontend}" "${fragment}"
    "the resolution step is missing '${fragment}'")
endforeach()
if(frontend MATCHES "releases/latest")
  message(FATAL_ERROR "frontend_linux policy: the workflow must not name the moving latest alias")
endif()
string(REGEX MATCH "\n[ \t]+TAG:" step_tag "${frontend}")
string(REGEX MATCH "\n[ \t]+BASE_URL:" step_base "${frontend}")
if(NOT step_tag STREQUAL "" OR NOT step_base STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: TAG and BASE_URL must come from the environment, not a step env")
endif()

# 6. The released-bytes gate runs before the first extraction: the released-bytes
# script (digest and attestation), the checksum comparison and the exact member
# comparison all precede the unzip, and each is still present. The released-bytes,
# checksum and member comparisons are the scripts the fault controls run too, so a
# gutted production gate fails here and in the fault suite. The workflow must not
# inline the digest loop or the attestation call the script owns.
string(FIND "${frontend}" "\n          sh tests/release-linux/check_release_bytes.sh" release_bytes_at)
if(release_bytes_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the released-bytes gate call is missing")
endif()
string(FIND "${frontend}" "gh attestation verify" inline_attest_at)
if(NOT inline_attest_at EQUAL -1)
  message(FATAL_ERROR "the workflow must not inline an attestation-verify call")
endif()
string(FIND "${frontend}" "asset digest:" inline_digest_at)
if(NOT inline_digest_at EQUAL -1)
  message(FATAL_ERROR "the workflow must not inline an asset-digest loop")
endif()
# The released-bytes script still owns the digest and attestation logic, and its
# attestation call keeps the release-provenance pins: the signer workflow and the
# main source ref that a rehearsal attestation cannot satisfy. Search the executed
# lines, not the comments: the header documents the same command, so a comment
# must not satisfy a presence check. The signer fragment is anchored to the
# call's literal argument, so dropping or drifting the pin fails here.
string(REGEX REPLACE "\n[ \t]*#[^\n]*" "\n" release_bytes_code "${release_bytes}")
foreach(fragment "attestation verify" "asset digest:" "sha256sum"
    "--source-ref refs/heads/main"
    "--signer-workflow \"\$repo/.github/workflows/release.yml\"")
  frontend_linux_contains("${release_bytes_code}" "${fragment}"
    "the released-bytes check is missing '${fragment}'")
endforeach()
# Anchored to the executed line, so a commented-out call does not count.
string(FIND "${frontend}" "\n          sh tests/release-linux/check_checksums.sh \"$RUNNER_TEMP/release\"\n" checksums_at)
if(checksums_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the checksum gate call is missing")
endif()
string(FIND "${frontend}" "\n          sh tests/release-linux/check_members.sh" members_at)
if(members_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the member comparison call is missing")
endif()
string(FIND "${frontend}" "unzip -q" extract_at)
if(release_bytes_at EQUAL -1 OR extract_at EQUAL -1 OR NOT release_bytes_at LESS extract_at)
  message(FATAL_ERROR "frontend_linux policy: the released-bytes gate must precede extraction")
endif()
if(checksums_at EQUAL -1 OR NOT checksums_at LESS extract_at)
  message(FATAL_ERROR "frontend_linux policy: the checksum gate must run before extraction")
endif()
if(members_at EQUAL -1 OR NOT members_at LESS extract_at)
  message(FATAL_ERROR "frontend_linux policy: the member comparison must run before extraction")
endif()

# 6b. The released-archive first-use check: the sweep step runs after
# extraction on the committed fixture with the exact rungs and exit, and its
# call is the shared archive script, so a moved, commented or drifted call
# fails here. The anchored call fragment rejects a commented-out line.
string(FIND "${frontend}" "name: The published runner's sweep judges a committed image" sweep_step_at)
if(sweep_step_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the sweep check step is missing")
endif()
string(FIND "${frontend}" "\n          sh tests/release/check_runner_archive.sh" sweep_call_at)
if(sweep_call_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the sweep check call is missing")
endif()
frontend_linux_contains("${frontend}"
  "sh tests/release/check_runner_archive.sh \"\$RUNNER_TEMP/release/muhtari-runner-linux-x64.zip\" linux-x64 \"loads+draws+changes+sound\" 0"
  "the sweep expectation must name the released runner archive, linux-x64, loads+draws+changes+sound and 0")
if(NOT extract_at LESS sweep_step_at)
  message(FATAL_ERROR "frontend_linux policy: the sweep check must run after extraction")
endif()

# 6c. The archive check is one script that extracts and delegates: its body must
# still make a temp dir, extract the expected binary through unzip or the
# cmake -E tar fallback, validate the platform, default to the committed image
# and call check_sweep.sh, and it must not carry check_sweep's own expectation
# strings, so a gutted, drifted or reimplemented check fails here. The header
# documents the same commands, so the fragments match the executed lines only:
# a full-line comment must not satisfy a presence check.
string(REGEX REPLACE "\n[ \t]*#[^\n]*" "\n" archive_check_code "${archive_check}")
foreach(fragment "unzip -q" "mktemp -d" "check_sweep.sh" "platform:"
    "fixture=\${FIXTURE:-tests/diag/pal.a78}" "cmake -E tar" "EXTRACTOR")
  frontend_linux_contains("${archive_check_code}" "${fragment}"
    "the archive check is missing '${fragment}'")
endforeach()
foreach(fragment "image done \$rungs - path \$fixture" "sweep: 1 files: 1 done, 0 fail")
  string(FIND "${archive_check}" "${fragment}" reimplemented_at)
  if(NOT reimplemented_at EQUAL -1)
    message(FATAL_ERROR "the archive check must not reimplement check_sweep's expectations ('${fragment}')")
  endif()
endforeach()

# 7. Exactly one upload, only on failure, carrying only the log and screenshot.
string(REGEX MATCHALL "uses: actions/upload-artifact" uploads "${frontend}")
list(LENGTH uploads upload_count)
if(NOT upload_count EQUAL 1)
  message(FATAL_ERROR "frontend_linux policy: exactly one upload-artifact step must exist")
endif()
string(REGEX MATCH "\n      - uses: actions/upload-artifact[^\n]*\n((        [^\n]*\n|\n)*)" upload_step "${frontend}")
if(upload_step STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: the upload-artifact step is malformed")
endif()
if(NOT upload_step MATCHES "if: failure\\(\\)")
  message(FATAL_ERROR "frontend_linux policy: the upload must run only on failure")
endif()
string(REGEX MATCH "path: [|]\n((            [^\n]*\n)*)" path_block "${upload_step}")
set(expected_paths "path: |\n            \${{ runner.temp }}/ra/retroarch.log\n            \${{ runner.temp }}/dma-shot.png\n")
if(NOT path_block STREQUAL expected_paths)
  message(FATAL_ERROR "frontend_linux policy: the failure upload must carry only the log and screenshot")
endif()

# 8. The member sets are the archive definition, compared exactly.
string(REGEX MATCH "set\\(notices ([^)\n]*)\\)" _ "${archive}")
set(notices "${CMAKE_MATCH_1}")
string(REGEX MATCH "set\\(core ([^)\n]*)\\)" _ "${archive}")
set(core "${CMAKE_MATCH_1}")
string(REGEX MATCH "set\\(exe ([^)\n]*)\\)" _ "${archive}")
set(exe "${CMAKE_MATCH_1}")
if(notices STREQUAL "" OR core STREQUAL "" OR exe STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: archive_contents.cmake member variables are missing")
endif()
# Confirm the parse found the Linux names this workflow loads, so a silently
# wrong match cannot make the comparison below pass vacuously.
if(NOT core STREQUAL "cores/muhtari_libretro.so" OR NOT exe STREQUAL "bin/muhtari-run")
  message(FATAL_ERROR "frontend_linux policy: archive_contents.cmake no longer defines the Linux member names")
endif()
string(REPLACE " " ";" notices_list "${notices}")
set(notices_regex "")
foreach(notice IN LISTS notices_list)
  frontend_linux_regex_escape("${notice}" notice_regex)
  string(APPEND notices_regex "${notice_regex} ")
endforeach()
string(STRIP "${notices_regex}" notices_regex)
frontend_linux_regex_escape("${core}" core_regex)
frontend_linux_regex_escape("${exe}" exe_regex)
# Join the continuation lines so the exact member list ends at the line end.
string(REGEX REPLACE "[ \t]*\\\\\n[ \t]*" " " frontend_flat "${frontend}")
string(REGEX MATCH "\n          sh tests/release-linux/check_members[.]sh \"\\$RUNNER_TEMP/release/muhtari-libretro-linux-x64[.]zip\" ${notices_regex} ${core_regex} info/muhtari_libretro[.]info \\| tee -a \"\\$RUNNER_TEMP/members[.]txt\"\n" libretro_members "${frontend_flat}")
if(libretro_members STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: the libretro member set does not match archive_contents.cmake")
endif()
string(REGEX MATCH "\n          sh tests/release-linux/check_members[.]sh \"\\$RUNNER_TEMP/release/muhtari-runner-linux-x64[.]zip\" ${notices_regex} ${exe_regex} \\| tee -a \"\\$RUNNER_TEMP/members[.]txt\"\n" runner_members "${frontend_flat}")
if(runner_members STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: the runner member set does not match archive_contents.cmake")
endif()
# The renamed-info control runs the same comparison with the same libretro
# member set, so a gutted production comparison or a drifted control fails.
string(REGEX REPLACE "[ \t]*\\\\\n[ \t]*" " " faults_flat "${faults}")
string(REGEX MATCH "sh \"\\$script_dir/check_members[.]sh\" \"\\$zip_path\" ${notices_regex} ${core_regex} info/muhtari_libretro[.]info >> \"\\$log\"" fault_members "${faults_flat}")
if(fault_members STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: the renamed-info control must run check_members.sh")
endif()
# Raw text, not the whitespace-flattened form: a commented-out call must fail.
if(NOT faults MATCHES "\n  sh \"\\$script_dir/check_checksums[.]sh\" \"\\$dir/release\"")
  message(FATAL_ERROR "the bad-release-digest control must run check_checksums.sh")
endif()

# 8b. The wrong-sweep control must be listed and must run the shared checker,
# so a removed or gutted control fails here.
string(REGEX MATCH "ALL_CONTROLS='([^']*)'" _ "${faults}")
set(all_controls "${CMAKE_MATCH_1}")
string(FIND "${all_controls}" "wrong-sweep" wrong_sweep_listed)
if(wrong_sweep_listed EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the wrong-sweep control must be listed")
endif()
string(FIND "${faults_flat}" "sh \"\$repo_root/tests/release/check_runner_archive.sh\"" wrong_sweep_run)
if(wrong_sweep_run EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the wrong-sweep control must run check_runner_archive.sh")
endif()

# 8c. The three released-bytes controls must be listed and must run the shared
# script, and the shim must travel by variable, never through GITHUB_PATH, so a
# removed or gutted control fails here and a PATH shim cannot leak into a later
# step.
foreach(control bad-asset-digest missing-asset-digest bad-attestation)
  string(FIND "${all_controls}" "${control}" control_at)
  if(control_at EQUAL -1)
    message(FATAL_ERROR "frontend_linux policy: the ${control} control must be listed")
  endif()
endforeach()
string(FIND "${faults_flat}" "sh \"\$script_dir/check_release_bytes.sh\"" release_bytes_run)
if(release_bytes_run EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the released-bytes controls must run check_release_bytes.sh")
endif()
string(FIND "${faults}" "GITHUB_PATH" gpath_at)
if(NOT gpath_at EQUAL -1)
  message(FATAL_ERROR "the released-bytes controls must not use GITHUB_PATH")
endif()

# 9. The fault step follows the failure-class controls, precedes failure
# evidence and actually runs the suite. A moved, removed, gutted or conditional
# fault step would make the check look green while proving nothing.
string(FIND "${frontend}" "name: Missing-core and refused-content failure classes" classes_at)
string(FIND "${frontend}" "name: The check's fault controls" faults_at)
string(FIND "${frontend}" "name: Failure evidence" evidence_at)
if(classes_at EQUAL -1 OR faults_at EQUAL -1 OR evidence_at EQUAL -1)
  message(FATAL_ERROR "frontend_linux policy: the failure-class, fault or evidence step is missing")
endif()
if(NOT classes_at LESS faults_at)
  message(FATAL_ERROR "frontend_linux policy: the fault step must follow the failure-class controls")
endif()
if(NOT faults_at LESS evidence_at)
  message(FATAL_ERROR "frontend_linux policy: the fault step must precede failure evidence")
endif()
# The step's own body, from its name to the next step at the same indentation.
string(REGEX MATCH "\n      - name: The check's fault controls\n((        [^\n]*\n|\n)*)" fault_step "${frontend}")
if(fault_step STREQUAL "")
  message(FATAL_ERROR "frontend_linux policy: the fault step block is missing")
endif()
if(NOT fault_step MATCHES "\n          sh tests/release-linux/faults[.]sh")
  message(FATAL_ERROR "the fault step must run the fault suite")
endif()
if(fault_step MATCHES "\n        if:")
  message(FATAL_ERROR "frontend_linux policy: the fault step must not be conditional")
endif()

# 10. No part of the check is advisory: neither the reusable workflow nor
# either release.yml caller may use continue-on-error, so a failing
# post-publish check turns the run red.
if(frontend MATCHES "continue-on-error")
  message(FATAL_ERROR "frontend_linux policy: the reusable workflow must not use continue-on-error")
endif()
if(latest MATCHES "continue-on-error")
  message(FATAL_ERROR "frontend_linux policy: frontend-linux-latest must not use continue-on-error")
endif()
if(weekly MATCHES "continue-on-error")
  message(FATAL_ERROR "frontend_linux policy: frontend-linux-weekly must not use continue-on-error")
endif()

# A fault fixture run stops here: it asserts the same tree and must be rejected.
if(DEFINED CHECK_ONLY)
  message(STATUS "frontend_linux policy: ${ROOT} accepted")
  return()
endif()

# Build the fixture root from the real files and one fault variant per control.
set(base "${WORK}/base")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${base}/.github/workflows" "${base}/tests/cmake"
  "${base}/tests/release-linux" "${base}/tests/release")
foreach(relative .github/workflows/ci.yml .github/workflows/release.yml
    .github/workflows/frontend-linux.yml tests/cmake/archive_contents.cmake
    tests/release-linux/faults.sh tests/release-linux/check_checksums.sh
    tests/release-linux/check_members.sh tests/release-linux/check_release_bytes.sh
    tests/release/check_sweep.sh tests/release/check_runner_archive.sh)
  file(COPY_FILE "${ROOT}/${relative}" "${base}/${relative}")
endforeach()

function(frontend_linux_variant name out)
  set(dir "${WORK}/${name}")
  file(REMOVE_RECURSE "${dir}")
  file(MAKE_DIRECTORY "${dir}")
  file(COPY "${base}/" DESTINATION "${dir}")
  set(${out} "${dir}" PARENT_SCOPE)
endfunction()

# A ci.yml that calls the reusable workflow.
frontend_linux_variant(fault-ci-call fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(APPEND text "\n  frontend-linux:\n    uses: ./.github/workflows/frontend-linux.yml\n")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A release.yml whose cleanup lacks the post-publish job.
frontend_linux_variant(fault-cleanup fault_dir)
file(READ "${fault_dir}/.github/workflows/release.yml" text)
string(REPLACE "needs: [rehearsal, install-line, frontend-linux-latest]"
  "needs: [rehearsal, install-line]" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/release.yml" "${text}")

# A workflow whose tag is required under both triggers.
frontend_linux_variant(fault-tag-required fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REGEX REPLACE "(\n      tag:\n(        [^\n]*\n)*        required: )false" "\\1true" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose resolve step no longer prints the checker commit beside the
# resolved tag.
frontend_linux_variant(fault-checker-summary-removed fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "echo \"frontend-linux: checker \$(git rev-parse HEAD), release \$TAG\" >> \"\$GITHUB_STEP_SUMMARY\"" "true" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose released-bytes call is moved after extraction.
frontend_linux_variant(fault-release-bytes-after-extract fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/check_release_bytes.sh \"\$TAG\" \"\$RUNNER_TEMP/release\" | tee -a \"\$RUNNER_TEMP/gate.txt\"\n" "\n" text "${text}")
string(APPEND text "\n      - name: Fault fixture\n        run: |\n          sh tests/release-linux/check_release_bytes.sh \"\$TAG\" \"\$RUNNER_TEMP/release\"\n")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow that re-inlines the attestation call the released-bytes script owns.
frontend_linux_variant(fault-release-bytes-inline-attest fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(APPEND text "\n      - name: Fault fixture\n        run: gh attestation verify\n")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow that re-inlines the asset-digest loop the released-bytes script owns.
frontend_linux_variant(fault-release-bytes-inline-digest fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(APPEND text "\n      - name: Fault fixture\n        run: echo 'asset digest:'\n")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose released-bytes call is commented out.
frontend_linux_variant(fault-release-bytes-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/check_release_bytes.sh" "\n          # sh tests/release-linux/check_release_bytes.sh" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose released-bytes call is removed.
frontend_linux_variant(fault-release-bytes-removed fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/check_release_bytes.sh \"\$TAG\" \"\$RUNNER_TEMP/release\" | tee -a \"\$RUNNER_TEMP/gate.txt\"\n" "\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A gutted released-bytes script.
frontend_linux_variant(fault-release-bytes-gutted fault_dir)
file(READ "${fault_dir}/tests/release-linux/check_release_bytes.sh" text)
string(REPLACE "attestation verify" "echo skipped" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/check_release_bytes.sh" "${text}")

# A released-bytes script that drops the main source-ref pin, so a rehearsal
# attestation could count as release provenance.
frontend_linux_variant(fault-release-bytes-source-ref-removed fault_dir)
file(READ "${fault_dir}/tests/release-linux/check_release_bytes.sh" text)
string(REPLACE "--source-ref refs/heads/main" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/check_release_bytes.sh" "${text}")

# A released-bytes script that drops the signer-workflow pin.
frontend_linux_variant(fault-release-bytes-signer-removed fault_dir)
file(READ "${fault_dir}/tests/release-linux/check_release_bytes.sh" text)
string(REPLACE "--signer-workflow" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/check_release_bytes.sh" "${text}")

# A released-bytes script that drops the signer pin from the executed call while
# leaving the header comment that documents it, so a comment cannot satisfy the
# presence check.
frontend_linux_variant(fault-release-bytes-signer-call-removed fault_dir)
file(READ "${fault_dir}/tests/release-linux/check_release_bytes.sh" text)
string(REPLACE "\n      --signer-workflow \"\$repo/.github/workflows/release.yml\" \\\n" "\n" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/check_release_bytes.sh" "${text}")

# A fault suite that no longer lists a released-bytes control.
frontend_linux_variant(fault-release-bytes-control-removed fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "wrong-sweep bad-asset-digest" "wrong-sweep" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# A released-bytes control that no longer runs the shared script.
frontend_linux_variant(fault-release-bytes-control-gutted fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "sh \"$script_dir/check_release_bytes.sh\"" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# A workflow whose fault step is moved after failure evidence.
frontend_linux_variant(fault-fault-step-moved fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "      - name: The check's fault controls" "      - name: Fault controls (moved)" text "${text}")
string(APPEND text "\n      - name: The check's fault controls\n        run: echo moved\n")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose fault step is advisory.
frontend_linux_variant(fault-continue-on-error fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "      - name: The check's fault controls\n" "      - name: The check's fault controls\n        continue-on-error: true\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose checksum gate no longer runs the shared script.
# A workflow whose checksum, member or fault-suite call is present but commented
# out: a presence check that ignores the leading comment would accept it.
frontend_linux_variant(fault-checksums-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/check_checksums.sh" "\n          # sh tests/release-linux/check_checksums.sh" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

frontend_linux_variant(fault-members-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/check_members.sh" "\n          # sh tests/release-linux/check_members.sh" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

frontend_linux_variant(fault-faults-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release-linux/faults.sh" "\n          # sh tests/release-linux/faults.sh" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

frontend_linux_variant(fault-checksums-removed fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "tests/release-linux/check_checksums.sh" "true" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose member comparison no longer runs the shared script.
frontend_linux_variant(fault-members-removed fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "tests/release-linux/check_members.sh" "true" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A bad-release-digest control that reimplements the checksum gate.
frontend_linux_variant(fault-control-checksums fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "sh \"$script_dir/check_checksums.sh\" \"$dir/release\"" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# A renamed-info control that reimplements the member comparison.
frontend_linux_variant(fault-control-members fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "sh \"$script_dir/check_members.sh\" \"$zip_path\"" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# A workflow whose fault step keeps its name but runs nothing.
frontend_linux_variant(fault-fault-step-gutted fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "sh tests/release-linux/faults.sh" "echo skipped" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose fault step is conditional.
frontend_linux_variant(fault-fault-step-if fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "      - name: The check's fault controls\n" "      - name: The check's fault controls\n        if: false\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A release caller that makes the post-publish gate advisory.
frontend_linux_variant(fault-caller-continue-on-error fault_dir)
file(READ "${fault_dir}/.github/workflows/release.yml" text)
string(REPLACE "  frontend-linux-latest:\n" "  frontend-linux-latest:\n    continue-on-error: true\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/release.yml" "${text}")

# A release caller that makes the weekly gate advisory.
frontend_linux_variant(fault-weekly-continue-on-error fault_dir)
file(READ "${fault_dir}/.github/workflows/release.yml" text)
string(REPLACE "  frontend-linux-weekly:\n" "  frontend-linux-weekly:\n    continue-on-error: true\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/release.yml" "${text}")

# A workflow whose sweep check call is commented out: a presence check that
# ignores the leading comment would accept it.
frontend_linux_variant(fault-sweep-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "\n          sh tests/release/check_runner_archive.sh" "\n          # sh tests/release/check_runner_archive.sh" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose sweep step is moved before extraction, so the first
# occurrence of the step is before the unzip.
frontend_linux_variant(fault-sweep-before-extract fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
set(sweep_step "      - name: The published runner's sweep judges a committed image\n        run: |\n          set -eu\n          sh tests/release/check_runner_archive.sh \"\$RUNNER_TEMP/release/muhtari-runner-linux-x64.zip\" linux-x64 \"loads+draws+changes+sound\" 0\n")
string(PREPEND text "${sweep_step}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A workflow whose sweep expectation names the wrong rungs.
frontend_linux_variant(fault-sweep-rungs fault_dir)
file(READ "${fault_dir}/.github/workflows/frontend-linux.yml" text)
string(REPLACE "loads+draws+changes+sound" "loads+draws+changes" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/frontend-linux.yml" "${text}")

# A fault suite whose wrong-sweep control is no longer listed.
frontend_linux_variant(fault-wrong-sweep-removed fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "wrong-sweep bad-asset-digest" "bad-asset-digest" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# A wrong-sweep control that no longer runs the shared archive checker.
frontend_linux_variant(fault-wrong-sweep-gutted fault_dir)
file(READ "${fault_dir}/tests/release-linux/faults.sh" text)
string(REPLACE "sh \"$repo_root/tests/release/check_runner_archive.sh\"" "true" text "${text}")
file(WRITE "${fault_dir}/tests/release-linux/faults.sh" "${text}")

# An archive check that reimplements check_sweep's expectations instead of
# delegating to it.
frontend_linux_variant(fault-archive-reimplemented fault_dir)
file(READ "${fault_dir}/tests/release/check_runner_archive.sh" text)
string(APPEND text "\nexpected_line=\"image done \$rungs - path \$fixture\"\n")
file(WRITE "${fault_dir}/tests/release/check_runner_archive.sh" "${text}")

# An archive check whose extraction is gutted.
frontend_linux_variant(fault-archive-gutted fault_dir)
file(READ "${fault_dir}/tests/release/check_runner_archive.sh" text)
string(REPLACE "unzip -q" "echo extract" text "${text}")
file(WRITE "${fault_dir}/tests/release/check_runner_archive.sh" "${text}")

# An archive check whose cmake -E tar fallback is gutted while the header
# comment still names it, so a comment cannot satisfy the presence check.
frontend_linux_variant(fault-archive-no-fallback fault_dir)
file(READ "${fault_dir}/tests/release/check_runner_archive.sh" text)
string(REPLACE "extractor=\"cmake -E tar\"" "extractor=\"true\"" text "${text}")
file(WRITE "${fault_dir}/tests/release/check_runner_archive.sh" "${text}")

# An archive check whose default fixture drifted from the committed image.
frontend_linux_variant(fault-archive-fixture fault_dir)
file(READ "${fault_dir}/tests/release/check_runner_archive.sh" text)
string(REPLACE "fixture=\${FIXTURE:-tests/diag/pal.a78}"
  "fixture=\${FIXTURE:-tests/diag/other.a78}" text "${text}")
file(WRITE "${fault_dir}/tests/release/check_runner_archive.sh" "${text}")

foreach(case IN ITEMS
    "fault-ci-call|ci.yml must not call the reusable frontend workflow"
    "fault-cleanup|cleanup must need frontend-linux-latest"
    "fault-tag-required|tag input must be optional under both triggers"
    "fault-checker-summary-removed|the resolution step is missing"
    "fault-release-bytes-after-extract|the released-bytes gate must precede extraction"
    "fault-release-bytes-inline-attest|the workflow must not inline an attestation-verify call"
    "fault-release-bytes-inline-digest|the workflow must not inline an asset-digest loop"
    "fault-release-bytes-commented|the released-bytes gate call is missing"
    "fault-release-bytes-removed|the released-bytes gate call is missing"
    "fault-release-bytes-gutted|the released-bytes check is missing"
    "fault-release-bytes-source-ref-removed|the released-bytes check is missing '--source-ref"
    "fault-release-bytes-signer-removed|'--signer-workflow"
    "fault-release-bytes-signer-call-removed|'--signer-workflow"
    "fault-release-bytes-control-removed|the bad-asset-digest control must be listed"
    "fault-release-bytes-control-gutted|the released-bytes controls must run"
    "fault-fault-step-moved|the fault step must precede failure evidence"
    "fault-continue-on-error|must not use continue-on-error"
    "fault-checksums-commented|the checksum gate call is missing"
    "fault-members-commented|the member comparison call is missing"
    "fault-faults-commented|the fault step must run the fault suite"
    "fault-checksums-removed|the checksum gate call is missing"
    "fault-members-removed|the member comparison call is missing"
    "fault-fault-step-gutted|the fault step must run the fault suite"
    "fault-fault-step-if|the fault step must not be conditional"
    "fault-caller-continue-on-error|frontend-linux-latest must not use continue-on-error"
    "fault-weekly-continue-on-error|frontend-linux-weekly must not use continue-on-error"
    "fault-control-checksums|the bad-release-digest control must run"
    "fault-control-members|the renamed-info control must run check_members.sh"
    "fault-sweep-commented|the sweep check call is missing"
    "fault-sweep-before-extract|the sweep check must run after extraction"
    "fault-sweep-rungs|the sweep expectation must name"
    "fault-wrong-sweep-removed|the wrong-sweep control must be listed"
    "fault-wrong-sweep-gutted|the wrong-sweep control must run"
    "fault-archive-reimplemented|the archive check must not reimplement"
    "fault-archive-gutted|the archive check is missing 'unzip -q'"
    "fault-archive-no-fallback|the archive check is missing 'cmake -E tar'"
    "fault-archive-fixture|'fixture=")
  string(REPLACE "|" ";" fields "${case}")
  list(GET fields 0 name)
  list(GET fields 1 expected)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${WORK}/${name}" -DCHECK_ONLY=ON
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(rc STREQUAL "0" OR NOT "${out}${err}" MATCHES "${expected}")
    message(FATAL_ERROR "frontend_linux policy: the ${name} control was not rejected by name: exit ${rc}: ${out}${err}")
  endif()
endforeach()

message(STATUS "frontend_linux policy: placement, schedule, resolution, ordering and member controls passed")
