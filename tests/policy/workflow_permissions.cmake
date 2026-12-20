# Derived caller permissions, run as
#   cmake -DROOT=<source dir> -P workflow_permissions.cmake
#   cmake -DROOT=<source dir> -DSELFTEST=ON -DWORK=<scratch dir>
#         -P workflow_permissions.cmake
# Fault prevented: a reusable-workflow call that grants less than the called
# workflow asks for. GitHub validates nested-job permissions at parse time,
# before any if:, so an under-granted call leaves the whole workflow
# un-dispatchable with startup_failure. For each called workflow (ci.yml,
# be-equality.yml, frontend-linux.yml) this computes the union of its top-level
# and every job-level permissions block per scope (none < read < write) and
# requires every uses: ./.github/workflows/<file> call job in release.yml and
# nightly.yml to grant at least that union, naming the caller, job and scope on
# failure. A call job with no explicit permissions block is rejected, and a
# scalar permissions form (read-all, write-all, {}) is a named fault rather
# than an empty union that a caller passes. The self-test drops actions: read
# and a whole block from a fixture caller, breaks a scalar form, and requires
# each to be named.
cmake_minimum_required(VERSION 3.25)

# rank(none)=0 < rank(read)=1 < rank(write)=2; anything else is the floor.
function(workflow_permissions_rank value out)
  if("${value}" STREQUAL "write")
    set(rank 2)
  elseif("${value}" STREQUAL "read")
    set(rank 1)
  else()
    set(rank 0)
  endif()
  set(${out} "${rank}" PARENT_SCOPE)
endfunction()

# The union of the top-level and every job-level permissions block in FILE,
# as scope=rank entries.
function(workflow_permissions_union file out)
  file(READ "${file}" raw)
  string(REPLACE ";" "<semicolon>" raw "${raw}")
  string(REPLACE "\n" ";" lines "${raw}")
  set(in_jobs FALSE)
  set(perm_indent -1)
  set(scopes "")
  set(scalars "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^[ ]*$")
      continue()
    endif()
    string(REGEX MATCH "^[ ]*" indent "${line}")
    string(LENGTH "${indent}" n)
    if(perm_indent GREATER_EQUAL 0 AND n LESS_EQUAL perm_indent)
      set(perm_indent -1)
    endif()
    if(n EQUAL 0)
      set(in_jobs FALSE)
      if(line MATCHES "^permissions:(.*)$")
        set(rest "${CMAKE_MATCH_1}")
        string(REGEX REPLACE "[ ]*#.*$" "" rest "${rest}")
        string(STRIP "${rest}" rest)
        if(rest STREQUAL "")
          set(perm_indent 0)
        else()
          list(APPEND scalars "${rest}")
        endif()
      elseif(line MATCHES "^jobs:[ ]*$")
        set(in_jobs TRUE)
      endif()
      continue()
    endif()
    if(perm_indent GREATER_EQUAL 0 AND n GREATER perm_indent)
      if(line MATCHES "^[ ]*([A-Za-z0-9_-]+):[ ]*([A-Za-z]+)[ ]*$")
        set(scope "${CMAKE_MATCH_1}")
        set(value "${CMAKE_MATCH_2}")
        workflow_permissions_rank("${value}" rank)
        if(NOT scope IN_LIST scopes)
          list(APPEND scopes "${scope}")
          set("max_${scope}" "${rank}")
          set("value_${scope}" "${value}")
        else()
          set(key "max_${scope}")
          if(rank GREATER "${${key}}")
            set("max_${scope}" "${rank}")
            set("value_${scope}" "${value}")
          endif()
        endif()
      endif()
      continue()
    endif()
    if(in_jobs AND n EQUAL 4 AND line MATCHES "^    permissions:(.*)$")
      set(rest "${CMAKE_MATCH_1}")
      string(REGEX REPLACE "[ ]*#.*$" "" rest "${rest}")
      string(STRIP "${rest}" rest)
      if(rest STREQUAL "")
        set(perm_indent 4)
      else()
        list(APPEND scalars "${rest}")
      endif()
    endif()
  endforeach()
  set(result "")
  # A scalar form (read-all, write-all, {}) is not expanded: its full scope set
  # is not enumerable here, so it is carried to the caller as a named fault
  # rather than yielding an empty union that a caller passes.
  foreach(scalar IN LISTS scalars)
    list(APPEND result "!scalar=${scalar}")
  endforeach()
  foreach(scope IN LISTS scopes)
    set(key "value_${scope}")
    list(APPEND result "${scope}=${${key}}")
  endforeach()
  set(${out} "${result}" PARENT_SCOPE)
endfunction()

# Every job in FILE as job|uses|called-workflow, with its permissions block
# flattened to comma-separated scope=value entries (empty when it has none).
function(workflow_permissions_calls file out)
  file(READ "${file}" raw)
  string(REPLACE ";" "<semicolon>" raw "${raw}")
  string(REPLACE "\n" ";" lines "${raw}")
  set(in_jobs FALSE)
  set(job "")
  set(uses "")
  set(perms "")
  set(perm_indent -1)
  set(captured "")
  set(records "")
  foreach(line IN LISTS lines)
    if(line MATCHES "^[ ]*$")
      continue()
    endif()
    string(REGEX MATCH "^[ ]*" indent "${line}")
    string(LENGTH "${indent}" n)
    if(perm_indent GREATER_EQUAL 0 AND n LESS_EQUAL perm_indent)
      list(JOIN captured "," perms)
      set(perm_indent -1)
    endif()
    if(n EQUAL 0)
      if(NOT job STREQUAL "")
        list(JOIN captured "," perms)
        list(APPEND records "${job}|${uses}|${perms}")
        set(job "")
      endif()
      set(in_jobs FALSE)
      if(line MATCHES "^jobs:[ ]*$")
        set(in_jobs TRUE)
      endif()
      continue()
    endif()
    if(perm_indent GREATER_EQUAL 0 AND n GREATER perm_indent)
      if(line MATCHES "^[ ]*([A-Za-z0-9_-]+):[ ]*([A-Za-z]+)[ ]*$")
        list(APPEND captured "${CMAKE_MATCH_1}=${CMAKE_MATCH_2}")
      endif()
      continue()
    endif()
    if(in_jobs AND n EQUAL 2 AND line MATCHES "^  ([A-Za-z0-9_-]+):[ ]*$")
      if(NOT job STREQUAL "")
        list(JOIN captured "," perms)
        list(APPEND records "${job}|${uses}|${perms}")
      endif()
      set(job "${CMAKE_MATCH_1}")
      set(uses "")
      set(captured "")
      continue()
    endif()
    if(in_jobs AND NOT job STREQUAL "" AND n EQUAL 4)
      if(line MATCHES "^    uses:[ ]+\\./\\.github/workflows/([A-Za-z0-9._-]+)[ ]*$")
        set(uses "${CMAKE_MATCH_1}")
      elseif(line MATCHES "^    permissions:[ ]*$")
        set(perm_indent 4)
        set(captured "")
      endif()
      continue()
    endif()
  endforeach()
  if(NOT job STREQUAL "")
    list(JOIN captured "," perms)
    list(APPEND records "${job}|${uses}|${perms}")
  endif()
  set(${out} "${records}" PARENT_SCOPE)
endfunction()

# Every under-granted call in ROOT; empty means every caller grants its
# called workflow's union.
function(workflow_permissions_check root out)
  set(bad "")
  foreach(called IN ITEMS ci.yml be-equality.yml frontend-linux.yml)
    set(path "${root}/.github/workflows/${called}")
    if(NOT EXISTS "${path}")
      list(APPEND bad "${called}: file is missing")
      continue()
    endif()
    workflow_permissions_union("${path}" union)
    set("union_${called}" "${union}")
  endforeach()
  foreach(caller IN ITEMS release.yml nightly.yml)
    set(path "${root}/.github/workflows/${caller}")
    if(NOT EXISTS "${path}")
      list(APPEND bad "${caller}: file is missing")
      continue()
    endif()
    workflow_permissions_calls("${path}" records)
    foreach(record IN LISTS records)
      string(REPLACE "|" ";" parts "${record}")
      list(GET parts 0 job)
      list(GET parts 1 uses)
      list(GET parts 2 perms)
      if(uses STREQUAL "")
        continue()
      endif()
      set(union_key "union_${uses}")
      if(NOT DEFINED "${union_key}")
        list(APPEND bad "${caller}: job ${job}: calls ${uses}, which is not a governed called workflow")
        continue()
      endif()
      if(perms STREQUAL "")
        list(APPEND bad "${caller}: job ${job}: no explicit permissions block for a call to ${uses}")
        continue()
      endif()
      string(REPLACE "," ";" got_scopes "${perms}")
      foreach(required_entry IN LISTS ${union_key})
        if(required_entry MATCHES "^!scalar=(.*)$")
          list(APPEND bad "${caller}: job ${job}: ${uses} must use the block form, not ${CMAKE_MATCH_1}")
          continue()
        endif()
        string(REPLACE "=" ";" required_pair "${required_entry}")
        list(GET required_pair 0 scope)
        list(GET required_pair 1 required)
        workflow_permissions_rank("${required}" required_rank)
        set(got "none")
        foreach(got_entry IN LISTS got_scopes)
          string(REPLACE "=" ";" got_pair "${got_entry}")
          list(GET got_pair 0 got_scope)
          list(GET got_pair 1 got_value)
          if(got_scope STREQUAL scope)
            set(got "${got_value}")
          endif()
        endforeach()
        workflow_permissions_rank("${got}" got_rank)
        if(got_rank LESS required_rank)
          list(APPEND bad "${caller}: job ${job}: ${scope} is ${got}, but ${uses} needs ${required}")
        endif()
      endforeach()
    endforeach()
  endforeach()
  set(${out} "${bad}" PARENT_SCOPE)
endfunction()

if(SELFTEST)
  foreach(var ROOT WORK)
    if("${${var}}" STREQUAL "")
      message(FATAL_ERROR "workflow_permissions: -D${var} is required with -DSELFTEST=ON")
    endif()
  endforeach()
  set(fixture "${WORK}/fixture")
  file(REMOVE_RECURSE "${fixture}")
  file(MAKE_DIRECTORY "${fixture}/.github/workflows")
  foreach(called IN ITEMS ci.yml be-equality.yml frontend-linux.yml)
    file(COPY "${ROOT}/.github/workflows/${called}" DESTINATION "${fixture}/.github/workflows")
  endforeach()
  file(WRITE "${fixture}/.github/workflows/nightly.yml" "jobs:\n")

  # A ci call job that drops actions: read is named by caller, job and scope.
  file(WRITE "${fixture}/.github/workflows/release.yml"
    "jobs:\n"
    "  ci:\n"
    "    uses: ./.github/workflows/ci.yml\n"
    "    permissions:\n"
    "      contents: read\n"
    "      pull-requests: read\n")
  workflow_permissions_check("${fixture}" bad)
  list(JOIN bad "\n  " bad)
  if(NOT bad MATCHES "release[.]yml: job ci: actions is none")
    message(FATAL_ERROR "workflow_permissions self-test: dropping actions: read was not named:\n  ${bad}")
  endif()

  # The same call granting the union passes.
  file(WRITE "${fixture}/.github/workflows/release.yml"
    "jobs:\n"
    "  ci:\n"
    "    uses: ./.github/workflows/ci.yml\n"
    "    permissions:\n"
    "      contents: read\n"
    "      pull-requests: read\n"
    "      actions: read\n")
  workflow_permissions_check("${fixture}" bad)
  if(bad)
    list(JOIN bad "\n  " bad)
    message(FATAL_ERROR "workflow_permissions self-test: the pass fixture failed:\n  ${bad}")
  endif()

  # A call job with no explicit permissions block is rejected.
  file(WRITE "${fixture}/.github/workflows/release.yml"
    "jobs:\n"
    "  ci:\n"
    "    uses: ./.github/workflows/ci.yml\n")
  workflow_permissions_check("${fixture}" bad)
  list(JOIN bad "\n  " bad)
  if(NOT bad MATCHES "release[.]yml: job ci: no explicit permissions block")
    message(FATAL_ERROR "workflow_permissions self-test: a missing block was not named:\n  ${bad}")
  endif()

  # A trailing comment on the permissions line keeps it a block form.
  file(WRITE "${fixture}/.github/workflows/ci.yml"
    "permissions:  # granted at the top level\n"
    "  contents: read\n"
    "jobs:\n"
    "  build:\n"
    "    runs-on: ubuntu-26.04\n")
  file(WRITE "${fixture}/.github/workflows/release.yml"
    "jobs:\n"
    "  ci:\n"
    "    uses: ./.github/workflows/ci.yml\n"
    "    permissions:\n"
    "      contents: read\n")
  workflow_permissions_check("${fixture}" bad)
  if(bad)
    list(JOIN bad "\n  " bad)
    message(FATAL_ERROR "workflow_permissions self-test: a trailing comment broke the block form:\n  ${bad}")
  endif()

  # A scalar permissions form is rejected rather than silently ignored.
  file(WRITE "${fixture}/.github/workflows/ci.yml"
    "permissions: read-all\n"
    "jobs:\n"
    "  build:\n"
    "    runs-on: ubuntu-26.04\n")
  workflow_permissions_check("${fixture}" bad)
  list(JOIN bad "\n  " bad)
  if(NOT bad MATCHES "release[.]yml: job ci: ci[.]yml must use the block form, not read-all")
    message(FATAL_ERROR "workflow_permissions self-test: a scalar permissions form was not named:\n  ${bad}")
  endif()

  message(STATUS "workflow_permissions self-test: an under-granted call, a missing block and a scalar form are named")
  return()
endif()

if("${ROOT}" STREQUAL "")
  message(FATAL_ERROR "workflow_permissions: -DROOT is required")
endif()
workflow_permissions_check("${ROOT}" bad)
if(bad)
  list(JOIN bad "\n  " bad)
  message(FATAL_ERROR "workflow_permissions:\n  ${bad}")
endif()
message(STATUS "workflow_permissions: every call grants its called workflow's union")
