# Six-lane packaged-runner policy, run as
#   cmake -DROOT=<tree> -DWORK=<scratch> -P runner_lanes.cmake
# Fault prevented: a build lane silently dropped from the matrix, a lane that
# stops executing its own packaged archive, a diverged or commented-out call, a
# duplicated or moved step, an advisory step, or a fault control that accepts
# the fault it is meant to reject. Every assertion matches comment-stripped
# workflow text, so a commented-out line cannot satisfy a presence check, and
# each fault fixture below must be rejected by the assertion it breaks.
cmake_minimum_required(VERSION 3.25)

if("${ROOT}" STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: -DROOT is required")
endif()
if(NOT DEFINED CHECK_ONLY AND "${WORK}" STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: -DWORK is required")
endif()

set(workflow "${ROOT}/.github/workflows/ci.yml")
if(NOT EXISTS "${workflow}")
  message(FATAL_ERROR "runner_lanes policy: ${workflow} is missing")
endif()
file(READ "${workflow}" ci)

# Full-line comments carry none of the behaviour, so strip them before any
# matching. The prepend and substring drop a comment on the first line too. A
# trailing comment (such as '# provisional') is not line-leading and survives;
# tests/cmake/timeouts.cmake reads the raw file independently.
string(PREPEND ci "\n")
string(REGEX REPLACE "\n[ \t]*#[^\n]*" "\n" code "${ci}")
string(SUBSTRING "${code}" 1 -1 code)

# The body of one workflow job, from its header to the next key at two spaces.
function(runner_lanes_job text name out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${text}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# One step block, from its name to the next step at six spaces.
function(runner_lanes_step text name out)
  string(REGEX MATCH "\n      - name: ${name}\n((        [^\n]*\n|\n)*)" block "${text}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# Whitespace-collapsed text, so fragments match across line wrapping.
function(runner_lanes_flat text out)
  string(REGEX REPLACE "[ \t\r\n]+" " " flat "${text}")
  set(${out} "${flat}" PARENT_SCOPE)
endfunction()

function(runner_lanes_contains text fragment message)
  runner_lanes_flat("${text}" flat)
  runner_lanes_flat("${fragment}" needle)
  string(FIND "${flat}" "${needle}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "runner_lanes policy: ${message}")
  endif()
endfunction()

# 1. The matrix still names exactly the six platform lanes, pinned by each
# row's leading (runner, preset, os, arch) fields so the tool fields are free.
foreach(row
    "{\"runner\":\"ubuntu-26.04\",\"preset\":\"ci\",\"os\":\"linux\",\"arch\":\"x64\""
    "{\"runner\":\"ubuntu-26.04-arm\",\"preset\":\"ci\",\"os\":\"linux\",\"arch\":\"arm64\""
    "{\"runner\":\"macos-15\",\"preset\":\"ci\",\"os\":\"macos\",\"arch\":\"arm64\""
    "{\"runner\":\"macos-15-intel\",\"preset\":\"ci\",\"os\":\"macos\",\"arch\":\"x64\""
    "{\"runner\":\"windows-2025\",\"preset\":\"ci-msvc\",\"os\":\"windows\",\"arch\":\"x64\""
    "{\"runner\":\"windows-11-arm\",\"preset\":\"ci-msvc\",\"os\":\"windows\",\"arch\":\"arm64\"")
  string(FIND "${code}" "${row}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "runner_lanes policy: the six platform lanes are missing the row '${row}'")
  endif()
endforeach()

# 2. The build job carries the packaged-archive step exactly once, calls the
# shared script with the lane's own archive and platform, guards a missing
# archive, and is never advisory.
runner_lanes_job("${code}" build build)
if(build STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: ci.yml is missing the build job")
endif()

string(REGEX MATCHALL "\n      - name: The packaged runner executes on this platform\n" packaged_names "${build}")
list(LENGTH packaged_names packaged_count)
if(NOT packaged_count EQUAL 1)
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must appear exactly once in the build job, found ${packaged_count}")
endif()
runner_lanes_step("${build}" "The packaged runner executes on this platform" packaged_step)
if(packaged_step STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step block is missing")
endif()
runner_lanes_contains("${packaged_step}" "sh tests/release/check_runner_archive.sh"
  "the packaged-archive step must call check_runner_archive.sh")
runner_lanes_contains("${packaged_step}"
  [=[build/${{ matrix.preset }}/muhtari-runner-${{ matrix.os }}-${{ matrix.arch }}.zip]=]
  "the packaged-archive step must name its own lane archive")
runner_lanes_contains("${packaged_step}" [=["${{ matrix.os }}-${{ matrix.arch }}"]=]
  "the packaged-archive step must pass its own lane name")
runner_lanes_contains("${packaged_step}" [=["loads+draws+changes+sound" 0]=]
  "the packaged-archive step must expect loads+draws+changes+sound and exit 0")
runner_lanes_contains("${packaged_step}" [=[if [ ! -f "$archive" ]]=]
  "the packaged-archive step must fail when the lane packaged no archive")
if(packaged_step MATCHES "continue-on-error")
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must not use continue-on-error")
endif()
# Every lane must execute its own archive, so the step carries no `if:` of its
# own and cannot swallow a failure with `|| true` or `|| :`.
if(packaged_step MATCHES "\n        if:")
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must run on every lane")
endif()
if(packaged_step MATCHES "check_runner_archive\\.sh[^\n]*\\|\\|")
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must not swallow its failure")
endif()

# 3. The non-Linux fault step runs the same script with a wrong rung list and
# requires a named rejection, so the check cannot pass vacuously on a platform.
runner_lanes_step("${build}" "The check can fail on this platform" fault_step)
if(fault_step STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: the fault step is missing")
endif()
if(NOT fault_step MATCHES "\n        if: matrix\\.os != 'linux'\n")
  message(FATAL_ERROR "runner_lanes policy: the fault step must run unconditionally on every non-Linux lane")
endif()
runner_lanes_contains("${fault_step}" "tamper applied"
  "the fault step must assert tamper applied")
runner_lanes_contains("${fault_step}" "NOT REJECTED"
  "the fault step must assert NOT REJECTED")
runner_lanes_contains("${fault_step}" "check_sweep: rungs:"
  "the fault step must require a rejection that names the rungs")
runner_lanes_contains("${fault_step}" [=[wrong="${expected%+sound}"]=]
  "the fault step must derive the wrong rungs from the expected ones")
runner_lanes_contains("${fault_step}" "sh tests/release/check_runner_archive.sh"
  "the fault step must call the same check_runner_archive.sh")
if(fault_step MATCHES "continue-on-error")
  message(FATAL_ERROR "runner_lanes policy: the fault step must not use continue-on-error")
endif()

# 4. The Windows LF step reads the raw capture and compares it with the same
# bytes minus 0x0D, so a normalizing consumer cannot hide a carriage return.
runner_lanes_step("${build}" "The runner's standard output is LF on Windows" lf_step)
if(lf_step STREQUAL "")
  message(FATAL_ERROR "runner_lanes policy: the LF step is missing")
endif()
runner_lanes_contains("${lf_step}" "if: runner.os == 'Windows'"
  "the LF step must run on the Windows lanes")
runner_lanes_contains("${lf_step}" "test -s"
  "the LF step must fail on an empty capture")
runner_lanes_contains("${lf_step}" [=[tr -d '\r']=]
  "the LF step must strip carriage returns before comparing")
runner_lanes_contains("${lf_step}" [=[cmp -s "$capture" "$capture.no-cr"]=]
  "the LF step must compare the raw bytes with the CR-stripped copy")
if(lf_step MATCHES "continue-on-error")
  message(FATAL_ERROR "runner_lanes policy: the LF step must not use continue-on-error")
endif()

# 5. The three steps keep their order: after packaging, and before the
# archives upload the release consumes. A moved step fails by name.
string(FIND "${build}" "name: Build, test, package" build_at)
string(FIND "${build}" "name: The packaged runner executes on this platform" packaged_at)
string(FIND "${build}" [=[name: archives-${{ matrix.os }}-${{ matrix.arch }}]=] upload_at)
string(FIND "${build}" "name: The check can fail on this platform" fault_at)
if(build_at EQUAL -1 OR packaged_at EQUAL -1 OR upload_at EQUAL -1 OR fault_at EQUAL -1)
  message(FATAL_ERROR "runner_lanes policy: a build-job anchor is missing (build, packaged, upload or fault step)")
endif()
if(NOT build_at LESS packaged_at)
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must follow Build, test, package")
endif()
if(NOT packaged_at LESS upload_at)
  message(FATAL_ERROR "runner_lanes policy: the packaged-archive step must precede the artifact upload")
endif()
if(NOT fault_at LESS upload_at)
  message(FATAL_ERROR "runner_lanes policy: the fault step must precede the artifact upload")
endif()

# A fault fixture run stops here: it asserts the same tree and must be rejected.
if(DEFINED CHECK_ONLY)
  message(STATUS "runner_lanes policy: ${ROOT} accepted")
  return()
endif()

# Build the fixture root from the real workflow, then one mutation per control.
set(base "${WORK}/base")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${base}/.github/workflows")
file(COPY_FILE "${ROOT}/.github/workflows/ci.yml" "${base}/.github/workflows/ci.yml")

function(runner_lanes_variant name out)
  set(dir "${WORK}/${name}")
  file(REMOVE_RECURSE "${dir}")
  file(MAKE_DIRECTORY "${dir}")
  file(COPY "${base}/" DESTINATION "${dir}")
  set(${out} "${dir}" PARENT_SCOPE)
endfunction()

# A matrix with the windows-11-arm row dropped.
runner_lanes_variant(fault-row-dropped fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "{\"runner\":\"windows-11-arm\",\"preset\":\"ci-msvc\",\"os\":\"windows\",\"arch\":\"arm64\"" "" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A packaged-archive step that calls the wrong script.
runner_lanes_variant(fault-script-diverged fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0]=]
  [=[sh tests/release/check_sweep.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0]=]
  text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A packaged-archive step made advisory.
runner_lanes_variant(fault-continue-on-error fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "      - name: The packaged runner executes on this platform\n"
  "      - name: The packaged runner executes on this platform\n        continue-on-error: true\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A packaged-archive step that runs on one platform only.
runner_lanes_variant(fault-step-conditional fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "      - name: The packaged runner executes on this platform\n"
  "      - name: The packaged runner executes on this platform\n        if: matrix.os == 'linux'\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A packaged-archive call whose failure is swallowed.
runner_lanes_variant(fault-swallowed-failure fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0]=]
  [=[sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0 || true]=]
  text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A second packaged-archive step.
runner_lanes_variant(fault-step-duplicated fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "\n  asan:\n"
  "\n      - name: The packaged runner executes on this platform\n        run: echo duplicate\n  asan:\n"
  text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# The packaged-archive step moved before the build.
runner_lanes_variant(fault-check-before-build fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REGEX MATCH "\n      - name: The packaged runner executes on this platform\n((        [^\n]*\n|\n)*)" step "${text}")
string(REPLACE "${step}" "\n" text "${text}")
string(REPLACE "      - name: Build, test, package\n" "${step}      - name: Build, test, package\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# The packaged-archive step moved after the artifact upload.
runner_lanes_variant(fault-check-after-upload fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REGEX MATCH "\n      - name: The packaged runner executes on this platform\n((        [^\n]*\n|\n)*)" step "${text}")
string(REPLACE "${step}" "\n" text "${text}")
string(REPLACE "\n  asan:\n" "${step}\n  asan:\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A fault step that accepts the fault it is meant to reject.
runner_lanes_variant(fault-fault-step-not-rejected fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "NOT REJECTED" "accepted" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A fault step whose condition disables it on every platform.
runner_lanes_variant(fault-fault-step-conditional-extra fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE "        if: matrix.os != 'linux'\n"
  "        if: matrix.os != 'linux' && false\n" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A packaged-archive call commented out: a comment must not satisfy it.
runner_lanes_variant(fault-step-commented fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[          sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0]=]
  [=[          # sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "loads+draws+changes+sound" 0]=]
  text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A fault step that calls the wrong script.
runner_lanes_variant(fault-fault-script-diverged fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[sh tests/release/check_runner_archive.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "$wrong" 0]=]
  [=[sh tests/release/check_sweep.sh "$archive" "${{ matrix.os }}-${{ matrix.arch }}" "$wrong" 0]=]
  text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A LF step whose byte comparison is gutted.
runner_lanes_variant(fault-lf-step-gutted fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[cmp -s "$capture" "$capture.no-cr"]=] "true" text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

# A LF step that compares the capture with itself.
runner_lanes_variant(fault-lf-step-self-compare fault_dir)
file(READ "${fault_dir}/.github/workflows/ci.yml" text)
string(REPLACE [=[cmp -s "$capture" "$capture.no-cr"]=] [=[cmp -s "$capture" "$capture"]=] text "${text}")
file(WRITE "${fault_dir}/.github/workflows/ci.yml" "${text}")

foreach(case IN ITEMS
    "fault-row-dropped|the six platform lanes are missing the row"
    "fault-script-diverged|the packaged-archive step must call check_runner_archive.sh"
    "fault-continue-on-error|must not use continue-on-error"
    "fault-step-conditional|the packaged-archive step must run on every lane"
    "fault-swallowed-failure|the packaged-archive step must not swallow its failure"
    "fault-step-duplicated|exactly once"
    "fault-check-before-build|must follow Build, test, package"
    "fault-check-after-upload|must precede the artifact upload"
    "fault-fault-step-not-rejected|must assert NOT REJECTED"
    "fault-fault-step-conditional-extra|the fault step must run unconditionally on every non-Linux lane"
    "fault-step-commented|the packaged-archive step must call check_runner_archive.sh"
    "fault-fault-script-diverged|the fault step must call the same check_runner_archive.sh"
    "fault-lf-step-gutted|the LF step must compare the raw bytes with the CR-stripped copy"
    "fault-lf-step-self-compare|the LF step must compare the raw bytes with the CR-stripped copy")
  string(REPLACE "|" ";" fields "${case}")
  list(GET fields 0 name)
  list(GET fields 1 expected)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${WORK}/${name}" -DCHECK_ONLY=ON
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  runner_lanes_flat("${out}${err}" detail)
  if(rc STREQUAL "0" OR NOT detail MATCHES "${expected}")
    message(FATAL_ERROR "runner_lanes policy: the ${name} control was not rejected by name: exit ${rc}: ${out}${err}")
  endif()
endforeach()

message(STATUS "runner_lanes policy: six lanes, one check script, ordering and no continue-on-error passed")
