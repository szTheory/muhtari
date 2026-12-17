# Fault prevented: the slow, non-gating 10,000-case property report consuming
# pull-request runner time after required CI already runs the default 100 cases.
cmake_minimum_required(VERSION 4.3)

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
