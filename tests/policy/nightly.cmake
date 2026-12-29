# Fault prevented: the slow, non-gating 10,000-case property report consuming
# pull-request runner time after required CI already runs the default 100 cases.
cmake_minimum_required(VERSION 4.3)

if("${WORK}" STREQUAL "")
  message(FATAL_ERROR "nightly: -DWORK is required")
endif()

file(READ "${ROOT}/.github/workflows/nightly.yml" workflow)
file(READ "${ROOT}/tests/prop.h" properties)

function(nightly_property_scope_valid content result)
  string(REGEX MATCH "\n  prop:\n((    [^\n]*\n|\n)*)" prop_job "${content}")
  set(valid TRUE)
  if(prop_job STREQUAL "" OR NOT prop_job MATCHES "\n    if: github.event_name != 'pull_request'\n")
    set(valid FALSE)
  endif()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_property_scope_valid("${workflow}" valid)
if(NOT valid)
  message(FATAL_ERROR "nightly: the 10,000-case property report must skip pull requests")
endif()

string(FIND "${properties}" "prop_env(PROP_ENV_CASES, 100u)" default_case_count)
if(default_case_count LESS 0)
  message(FATAL_ERROR "nightly: retain the default 100-case property coverage used by required CI")
endif()

string(REPLACE "    if: github.event_name != 'pull_request'\n" "" unguarded "${workflow}")
nightly_property_scope_valid("${unguarded}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject the unguarded property report")
endif()

# Fault prevented: a broken property job reported as a good night.
function(nightly_property_reported_valid content result)
  string(REGEX MATCH "\n  prop:\n((    [^\n]*\n|\n)*)" prop_job "${content}")
  string(REGEX MATCH "\n  report:\n((    [^\n]*\n|\n)*)" report_job "${content}")
  set(valid TRUE)
  if(NOT report_job MATCHES "\n    needs: \\[[^]\n]*prop\\]\n" OR prop_job MATCHES "continue-on-error")
    set(valid FALSE)
  endif()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_property_reported_valid("${workflow}" reported)
if(NOT reported)
  message(FATAL_ERROR "nightly: the report job must need prop and prop must not tolerate failure")
endif()

string(REPLACE ", prop]" "]" unneeded "${workflow}")
nightly_property_reported_valid("${unneeded}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a report that does not need prop")
endif()

string(REGEX REPLACE "(\n  prop:\n[^\n]*\n[^\n]*\n)" "\\1    continue-on-error: true\n" tolerant "${workflow}")
nightly_property_reported_valid("${tolerant}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a tolerated property failure")
endif()

# Fault prevented: pull requests build on Linux only, so a broken macOS or
# Windows build reported as a good night would surface first at release.
function(nightly_platforms_reported_valid content result)
  string(REGEX MATCH "\n  platforms:\n((    [^\n]*\n|\n)*)" platforms_job "${content}")
  string(REGEX MATCH "\n  report:\n((    [^\n]*\n|\n)*)" report_job "${content}")
  set(valid TRUE)
  if(NOT platforms_job MATCHES "uses: ./.github/workflows/ci.yml\n    with:\n      ref: " OR
      NOT report_job MATCHES "\n    needs: \\[[^]\n]*changed, platforms,[^]\n]*\\]\n")
    set(valid FALSE)
  endif()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_platforms_reported_valid("${workflow}" platforms)
if(NOT platforms)
  message(FATAL_ERROR "nightly: build every platform at a named commit and report the result")
endif()

string(REPLACE "changed, platforms, " "" unreported "${workflow}")
nightly_platforms_reported_valid("${unreported}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a report that omits the platform builds")
endif()

# Fault prevented: the qualification of libretro's compilers dropped from the
# nightly verdict, or made tolerant, so a divergence reads as a good night.
function(nightly_qualify_reported_valid content result)
  string(REGEX MATCH "\n  report:\n((    [^\n]*\n|\n)*)" report_job "${content}")
  set(valid TRUE)
  set(needs "")
  if(report_job MATCHES "\n    needs: \\[([^]\n]*)\\]\n")
    string(REPLACE " " "" needs ",${CMAKE_MATCH_1},")
  endif()
  foreach(job IN ITEMS qualify-linux qualify-windows-build qualify-windows)
    string(REGEX MATCH "\n  ${job}:\n((    [^\n]*\n|\n)*)" qualify_job "${content}")
    if(qualify_job STREQUAL "" OR NOT needs MATCHES ",${job}," OR
        qualify_job MATCHES "\n +(- )?(if|continue-on-error):")
      set(valid FALSE)
    endif()
  endforeach()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_qualify_reported_valid("${workflow}" qualified)
if(NOT qualified)
  message(FATAL_ERROR
    "nightly: the report must need the three qualify jobs, none conditional or tolerated")
endif()

string(REPLACE "qualify-windows-build, " "" unreported "${workflow}")
nightly_qualify_reported_valid("${unreported}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a report that omits a qualify job")
endif()

string(REPLACE "\n  qualify-windows:\n" "\n  qualify-windows:\n    continue-on-error: true\n"
  tolerant "${workflow}")
nightly_qualify_reported_valid("${tolerant}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a tolerated qualification failure")
endif()

# Fault prevented: a hollow qualification, so a night reads green while nothing
# is judged: a step deleted, or its exit status overridden. Each command must be
# the whole run value of its step, with nothing after it in that step.
set(judge "-DFOREIGN=build/foreign -P tests/libretro/foreign_core.cmake")
set(qualify "--qualify build/foreign")
set(qualify_runs
  "qualify-linux|sh scripts/libretro-linux.sh --target \"$TARGET\" ${qualify}"
  "qualify-linux|cmake -DCI=build/ci ${judge}"
  "qualify-windows-build|sh scripts/libretro-linux.sh --target windows-x64 ${qualify}"
  "qualify-windows|cmake -DCI=build/ci-msvc ${judge}")

function(nightly_qualify_judged_valid content result)
  set(valid TRUE)
  foreach(entry IN LISTS qualify_runs)
    string(REGEX REPLACE "[|].*" "" job "${entry}")
    string(REGEX REPLACE ".*[|]" "" command "${entry}")
    string(REGEX MATCH "\n  ${job}:\n((    [^\n]*\n|\n)*)" block "${content}")
    set(line "\n        run: ${command}\n")
    string(FIND "${block}" "${line}" at)
    set(rest "no such step")
    if(at GREATER_EQUAL 0)
      string(LENGTH "${line}" length)
      math(EXPR end "${at} + ${length}")
      string(SUBSTRING "${block}" ${end} -1 rest)
    endif()
    # Only the job's end or the next step may follow.
    if(NOT rest MATCHES "^\n*($|      [-#] )")
      set(valid FALSE)
    endif()
  endforeach()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_qualify_judged_valid("${workflow}" judged)
if(NOT judged)
  message(FATAL_ERROR "nightly: each qualify job must run its build and judging commands, "
    "their exit status untouched")
endif()

foreach(entry IN LISTS qualify_runs)
  string(REGEX REPLACE ".*[|]" "" command "${entry}")
  set(line "        run: ${command}\n")
  # Deleted, tolerated on its line, and tolerated on a folded next line.
  foreach(mutation IN ITEMS ""
      "        run: ${command} || true\n"
      "        run: ${command}\n          || true\n")
    string(REPLACE "${line}" "${mutation}" hollowed "${workflow}")
    nightly_qualify_judged_valid("${hollowed}" fault_detected)
    if(fault_detected)
      message(FATAL_ERROR "nightly: control failed to reject a hollowed '${command}': '${mutation}'")
    endif()
  endforeach()
endforeach()

# Fault prevented: a pull request that changes what libretro's compilers build
# merging without the qualification, which would first run the next night.
function(nightly_qualify_paths_valid content result)
  string(REGEX MATCH "\n  pull_request:\n    paths:\n((      - [^\n]*\n)*)" paths "${content}")
  set(valid TRUE)
  foreach(path IN ITEMS .gitlab-ci.yml CMakeLists.txt pins.txt scripts/libretro-linux.sh
      cmake/** host/** include/** libretro/** runner/** src/** tests/**)
    string(FIND "${paths}" "\n      - ${path}\n" at)
    if(at LESS 0)
      set(valid FALSE)
    endif()
  endforeach()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_qualify_paths_valid("${workflow}" triggered)
if(NOT triggered)
  message(FATAL_ERROR
    "nightly: a pull request must run the qualification for every file it builds or reads")
endif()

string(REPLACE "      - host/**\n" "" untriggered "${workflow}")
nightly_qualify_paths_valid("${untriggered}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a path filter that omits host/")
endif()

# Fault prevented: a cancelled property run reported as a good night. Runs the
# report step's own jq program on synthetic results of the jobs it needs.
find_program(NIGHTLY_JQ jq REQUIRED)

# The report job runs after any result of its needs, and its jq program alone
# picks the success path. Sets result to that program, or to "" otherwise.
function(nightly_report_verdict content result)
  string(REGEX MATCH "\n  report:\n((    [^\n]*\n|\n)*)" report_job "${content}")
  set(program "")
  if(report_job MATCHES "\n    if: always\\(\\) && github.event_name != 'pull_request'\n" AND
      report_job MATCHES "\n +if jq -e '([^']*)' <<< \"\\$NEEDS\" > /dev/null; then\n")
    set(program "${CMAKE_MATCH_1}")
  endif()
  set(${result} "${program}" PARENT_SCOPE)
endfunction()

nightly_report_verdict("${workflow}" verdict)
if(verdict STREQUAL "")
  message(FATAL_ERROR "nightly: the report must always run and be decided by its jq verdict alone")
endif()

string(REPLACE "> /dev/null; then" "> /dev/null || true; then" overridden "${workflow}")
nightly_report_verdict("${overridden}" fault_detected)
if(NOT fault_detected STREQUAL "")
  message(FATAL_ERROR "nightly: control failed to reject an overridden verdict")
endif()

string(REPLACE "if: always() && " "if: " unrun "${workflow}")
nightly_report_verdict("${unrun}" fault_detected)
if(NOT fault_detected STREQUAL "")
  message(FATAL_ERROR "nightly: control failed to reject a report skipped after a failed need")
endif()

string(REGEX MATCH "\n  report:\n((    [^\n]*\n|\n)*)" report_job "${workflow}")
if(NOT report_job MATCHES "\n    needs: \\[([^]\n]*)\\]\n")
  message(FATAL_ERROR "nightly: the report job names no needs")
endif()
string(REPLACE " " "" needs "${CMAKE_MATCH_1}")
string(REPLACE "," ";" needs "${needs}")

# Runs program with every needed job a success except <job>, which has <state>.
function(nightly_verdict name program job state result)
  set(entries "")
  foreach(need IN LISTS needs)
    set(value success)
    if(need STREQUAL job)
      set(value "${state}")
    endif()
    list(APPEND entries "\"${need}\":{\"result\":\"${value}\"}")
  endforeach()
  list(JOIN entries "," entries)
  file(WRITE "${WORK}/${name}.jq" "${program}\n")
  file(WRITE "${WORK}/${name}.json" "{${entries}}\n")
  execute_process(COMMAND ${NIGHTLY_JQ} -e -f "${WORK}/${name}.jq" "${WORK}/${name}.json"
    RESULT_VARIABLE code OUTPUT_QUIET)
  set(${result} "${code}" PARENT_SCOPE)
endfunction()

nightly_verdict(all_success "${verdict}" - - code)
if(NOT code STREQUAL "0")
  message(FATAL_ERROR "nightly: an all-success night was refused: ${code}")
endif()
# Only skipped platform builds (an unchanged commit) leave a night good.
foreach(need IN LISTS needs)
  foreach(state IN ITEMS failure cancelled skipped)
    set(want 1)
    if(need STREQUAL "platforms" AND state STREQUAL "skipped")
      set(want 0)
    endif()
    nightly_verdict("${need}_${state}" "${verdict}" "${need}" ${state} code)
    if(NOT code STREQUAL want)
      message(FATAL_ERROR "nightly: ${need} ${state}: want jq exit ${want}, got ${code}")
    endif()
  endforeach()
endforeach()

string(REPLACE ".value.result == \"success\"" ".value.result != \"failure\"" weakened "${verdict}")
if(weakened STREQUAL verdict)
  message(FATAL_ERROR "nightly: control failed to weaken the verdict")
endif()
nightly_verdict(weakened "${weakened}" prop cancelled code)
if(NOT code STREQUAL "0")
  message(FATAL_ERROR "nightly: control failed to see a weakened verdict accept a cancelled prop: ${code}")
endif()

# Fault prevented: a pull request queueing for a shared macOS runner.
function(nightly_bench_scope_valid content result)
  string(REGEX MATCH "\n  bench:\n((    [^\n]*\n|\n)*)" bench_job "${content}")
  set(valid FALSE)
  if(bench_job MATCHES "runner: \\$\\{\\{ fromJSON\\(github.event_name == 'pull_request' && '\\[\"ubuntu[^']*\\]' \\|\\|" AND
      NOT bench_job MATCHES "'pull_request' && '[^']*macos")
    set(valid TRUE)
  endif()
  set(${result} "${valid}" PARENT_SCOPE)
endfunction()

nightly_bench_scope_valid("${workflow}" bench)
if(NOT bench)
  message(FATAL_ERROR "nightly: pull-request bench must use Linux runners only")
endif()

string(REPLACE "&& '[\"ubuntu-26.04\"," "&& '[\"macos-15\"," mac_on_pr "${workflow}")
nightly_bench_scope_valid("${mac_on_pr}" fault_detected)
if(fault_detected)
  message(FATAL_ERROR "nightly: control failed to reject a macOS bench on pull requests")
endif()
