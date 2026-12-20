# The split wasm32 jobs, run as
#   cmake -DROOT=<source dir> -DWORK=<scratch dir> -P wasm32_split.cmake
# Fault prevented: the wasm build serializing behind the native matrix again,
# the split losing its heavy guard or its equality comparison, a report-only
# job entering the required roll-up, or the comparison accepting unequal
# hashes. The merged-job fixture proves the control can fail.
cmake_minimum_required(VERSION 3.25)
foreach(var ROOT WORK)
  if("${${var}}" STREQUAL "")
    message(FATAL_ERROR "wasm32_split: -D${var} is required")
  endif()
endforeach()
file(READ "${ROOT}/.github/workflows/ci.yml" workflow)

# One top-level job block: its header and every line indented four spaces or
# more, up to the next job or key.
function(wasm32_split_block name content out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${content}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# Every problem with the split in content, one per line; empty means it holds.
function(wasm32_split_problems content out)
  set(bad "")
  wasm32_split_block(wasm32-build "${content}" build_job)
  wasm32_split_block(wasm32-compare "${content}" compare_job)
  if(build_job STREQUAL "")
    list(APPEND bad "job wasm32-build is missing")
  endif()
  if(compare_job STREQUAL "")
    list(APPEND bad "job wasm32-compare is missing")
  endif()
  if(NOT build_job MATCHES "\n    needs: changes\n")
    list(APPEND bad "wasm32-build must need changes only")
  endif()
  if(NOT compare_job MATCHES "\n    needs: \\[changes, build, wasm32-build\\]\n")
    list(APPEND bad "wasm32-compare must need changes, build and wasm32-build")
  endif()
  foreach(job IN ITEMS build_job compare_job)
    # The release-push guard appends to this line; the heavy guard must stay.
    if(NOT "${${job}}" MATCHES "\n    if: needs.changes.outputs.heavy == 'true'")
      string(REGEX REPLACE "_job$" "" name "${job}")
      list(APPEND bad "wasm32-${name} must keep the heavy guard")
    endif()
  endforeach()
  if(NOT build_job MATCHES "cmake --workflow --preset wasm32")
    list(APPEND bad "wasm32-build must run the wasm32 preset")
  endif()
  if(NOT build_job MATCHES "-DINVENTORY=tests/inventory/wasm32.txt")
    list(APPEND bad "wasm32-build must check the wasm32 inventory")
  endif()
  if(NOT build_job MATCHES "name: hashes-wasm32\n")
    list(APPEND bad "wasm32-build must upload hashes-wasm32")
  endif()
  if(NOT compare_job MATCHES "name: hashes-linux-x64\n" OR
      NOT compare_job MATCHES "name: hashes-wasm32\n")
    list(APPEND bad "wasm32-compare must download hashes-linux-x64 and hashes-wasm32")
  endif()
  if(NOT compare_job MATCHES "cmp hashes-linux-x64/hashes.txt hashes-wasm32/hashes.txt")
    list(APPEND bad "wasm32-compare must compare both hash files")
  endif()
  wasm32_split_block(ci-required "${content}" required_job)
  if(required_job STREQUAL "")
    list(APPEND bad "job ci-required is missing")
  endif()
  foreach(name IN ITEMS wasm32-build wasm32-compare)
    string(FIND "${required_job}" "${name}" at)
    if(NOT at EQUAL -1)
      list(APPEND bad "${name} must stay out of CI required's needs")
    endif()
  endforeach()
  set(${out} "${bad}" PARENT_SCOPE)
endfunction()

wasm32_split_problems("${workflow}" problems)
if(problems)
  list(JOIN problems "\n  " problems)
  message(FATAL_ERROR "wasm32_split: the split is broken:\n  ${problems}")
endif()
message(STATUS "wasm32_split: build starts with changes; compare waits for build and the x64 hashes")

# The control can fail: merging the compare job back into one wasm32 job must
# be rejected by name.
string(REPLACE "\n  wasm32-compare:\n" "\n  wasm32:\n" merged "${workflow}")
if("${merged}" STREQUAL "${workflow}")
  message(FATAL_ERROR "wasm32_split: control failed to merge wasm32-compare back into wasm32")
endif()
wasm32_split_problems("${merged}" problems)
list(JOIN problems "\n  " problems)
if(NOT problems MATCHES "job wasm32-compare is missing")
  message(FATAL_ERROR "wasm32_split: control failed to reject the merged-job fixture:\n  ${problems}")
endif()
message(STATUS "wasm32_split: control rejects the merged-job fixture")

# The comparison the compare job runs, in a form every lane can execute:
# equal files compare equal and differing files do not.
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/matching-a.txt" "aa: 1\nbb: 2\n")
file(WRITE "${WORK}/matching-b.txt" "aa: 1\nbb: 2\n")
file(WRITE "${WORK}/differing-a.txt" "aa: 1\nbb: 2\n")
file(WRITE "${WORK}/differing-b.txt" "aa: 1\nbb: 3\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files
    "${WORK}/matching-a.txt" "${WORK}/matching-b.txt"
  RESULT_VARIABLE same)
execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files
    "${WORK}/differing-a.txt" "${WORK}/differing-b.txt"
  RESULT_VARIABLE different)
if(NOT same STREQUAL "0")
  message(FATAL_ERROR "wasm32_split: a matching pair must compare equal; observed exit ${same}")
endif()
if(NOT different STREQUAL "1")
  message(FATAL_ERROR "wasm32_split: a differing pair must compare unequal; observed exit ${different}")
endif()
message(STATUS "wasm32_split: matching pair exit ${same}, differing pair exit ${different}")
