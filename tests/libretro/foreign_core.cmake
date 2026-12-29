# A core and programs built by one of libretro's compilers, judged against a
# built ci tree, run as
#   cmake -DCI=<ci build tree> -DFOREIGN=<libretro-linux.sh --qualify output>
#     -P foreign_core.cmake
# Fault prevented: a compiler libretro ships with turning the same source into
# other frames, audio or state, or into a core a frontend cannot use, while
# every CI lane stays green. The hashes.txt that the foreign runner and drivers
# write must equal the ci tree's byte for byte, the foreign core in the ci
# core's place must pass the libretro.host cases, and the RGB565 core in that
# place must fail libretro.host.xrgb8888. The ci core is put back afterwards.
# With -DCASE_LOG=<file> only the check of that ctest output runs.
cmake_minimum_required(VERSION 3.25)

set(here "${CMAKE_CURRENT_LIST_DIR}")

# Sets result to the first libretro.host case of the ci inventory, RGB565
# aside, that the ctest output log does not report as Passed, or to "".
function(foreign_unpassed log result)
  file(STRINGS "${here}/../inventory/ci.txt" rows REGEX "^libretro[.]host[.]")
  if(NOT rows)
    message(FATAL_ERROR "foreign_core: the ci inventory names no libretro.host case")
  endif()
  set(${result} "" PARENT_SCOPE)
  foreach(row IN LISTS rows)
    string(REGEX REPLACE "\t.*" "" name "${row}")
    string(REPLACE "." "[.]" pattern "${name}")
    if(NOT name STREQUAL "libretro.host.rgb565" AND
        NOT log MATCHES "Test +#[0-9]+: ${pattern} [.]+ +Passed")
      set(${result} "${name}" PARENT_SCOPE)
      return()
    endif()
  endforeach()
endfunction()

if(DEFINED CASE_LOG)
  file(READ "${CASE_LOG}" log)
  foreign_unpassed("${log}" unpassed)
  if(NOT unpassed STREQUAL "")
    message(FATAL_ERROR "foreign_core: ${unpassed} did not pass")
  endif()
  return()
endif()

foreach(var CI FOREIGN)
  if("${${var}}" STREQUAL "")
    message(FATAL_ERROR "foreign_core: -D${var} is required")
  endif()
  cmake_path(SET ${var} NORMALIZE "${${var}}")
  cmake_path(ABSOLUTE_PATH ${var} BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)
endforeach()

# Sets result to the foreign file <stem> as built for Linux or for Windows.
function(foreign_file stem linux windows result)
  set(path "${FOREIGN}/${stem}${linux}")
  if(NOT EXISTS "${path}")
    set(path "${FOREIGN}/${stem}${windows}")
  endif()
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "foreign_core: missing ${stem}")
  endif()
  set(${result} "${path}" PARENT_SCOPE)
endfunction()

foreign_file(libretro/muhtari_libretro .so .dll foreign_module)
foreign_file(runner/muhtari-run "" .exe foreign_run)
foreign_file(tests/muhtari-test-diag "" .exe foreign_diag)
foreign_file(tests/muhtari-test-state "" .exe foreign_state)
# hashes.cmake finds this one beside the runner.
foreign_file(tests/muhtari-test-ym2151 "" .exe foreign_ym)

file(GLOB module "${CI}/libretro/muhtari_libretro.so" "${CI}/libretro/muhtari_libretro.dll")
file(GLOB rgb565 "${CI}/libretro/muhtari_libretro_rgb565.so"
  "${CI}/libretro/muhtari_libretro_rgb565.dll")
list(LENGTH module modules)
list(LENGTH rgb565 rgb565_modules)
if(NOT modules EQUAL 1 OR NOT rgb565_modules EQUAL 1)
  message(FATAL_ERROR "foreign_core: ${CI}/libretro needs one core and one RGB565 core")
endif()
# A run killed between the swap and the restore below leaves another core in
# the ci tree, and this copy is then the only one of its own.
set(saved "${CI}/foreign-hashes/ci-core")
if(EXISTS "${saved}")
  message(FATAL_ERROR "foreign_core: an interrupted run left another core in place; delete "
    "${module} and ${CI}/foreign-hashes, then build again")
endif()
file(SHA256 "${module}" ci_digest)
file(SHA256 "${foreign_module}" foreign_digest)
if(ci_digest STREQUAL foreign_digest)
  # Nothing built by the other compiler would be under test.
  message(FATAL_ERROR "foreign_core: the foreign core equals the CI core")
endif()
# The hashes come from these programs, not from the core.
foreach(program IN ITEMS "${foreign_run}" "${foreign_diag}" "${foreign_state}" "${foreign_ym}")
  file(RELATIVE_PATH name "${FOREIGN}" "${program}")
  file(SHA256 "${program}" program_digest)
  file(SHA256 "${CI}/${name}" ci_program_digest)
  if(program_digest STREQUAL ci_program_digest)
    message(FATAL_ERROR "foreign_core: the foreign ${name} equals the CI tree's")
  endif()
endforeach()

file(REMOVE "${CI}/hashes.txt")
execute_process(COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${CI}" -R "^runner[.]hashes_file$"
  --no-tests=error --output-on-failure RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "foreign_core: runner.hashes_file failed in the ci tree: ${rc}")
endif()

set(work "${CI}/foreign-hashes")
file(REMOVE_RECURSE "${work}")
file(MAKE_DIRECTORY "${work}")
cmake_path(SET hashes NORMALIZE "${here}/../cmake/hashes.cmake")
cmake_path(SET diag NORMALIZE "${here}/../diag")
execute_process(COMMAND ${CMAKE_COMMAND} -DMODE=write "-DRUN=${foreign_run}"
    "-DDRIVER=${foreign_diag}" "-DSTATE_TEST=${foreign_state}" "-DDIAG=${diag}" "-DOUT=${work}"
    "-DSOUNDTEST=${CI}/built/soundtest/soundtest.bas.a78"
    "-DPOKEY=${CI}/built/pokey/pokey.bas.a78" -P "${hashes}"
  RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "foreign_core: the foreign programs did not write hashes.txt: ${rc}")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -DMODE=compare
    "-DFILES=${CI}/hashes.txt;${work}/hashes.txt" -DCOUNT=2 -P "${hashes}"
  RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
  message(FATAL_ERROR "foreign_core: the foreign hashes differ from the ci tree's")
endif()

# From here the ci tree holds another core, so failures are collected and
# raised only after its own core is back.
file(COPY_FILE "${module}" "${saved}")
set(fault "")
file(COPY_FILE "${foreign_module}" "${module}" RESULT copied)
if(NOT copied STREQUAL "0")
  set(fault "cannot put the foreign core in place: ${copied}")
endif()
if(fault STREQUAL "")
  execute_process(COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${CI}" -R "^libretro[.]host[.]"
      -E "[.]rgb565$" --no-tests=error --output-on-failure
    RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE log)
  message("${log}")
  foreign_unpassed("${log}" unpassed)
  file(SHA256 "${module}" tested_digest)
  if(NOT unpassed STREQUAL "")
    set(fault "${unpassed} did not pass")
  elseif(NOT rc STREQUAL "0")
    set(fault "a libretro.host case failed with the foreign core: ctest ${rc}")
  elseif(NOT tested_digest STREQUAL foreign_digest)
    set(fault "the core under test was replaced during the cases")
  endif()
endif()
# Control: a core known to be wrong in that place must be caught.
if(fault STREQUAL "")
  file(COPY_FILE "${rgb565}" "${module}" RESULT copied)
  execute_process(COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${CI}"
      -R "^libretro[.]host[.]xrgb8888$" --no-tests=error --output-on-failure
    RESULT_VARIABLE rc OUTPUT_VARIABLE log ERROR_VARIABLE log)
  if(NOT copied STREQUAL "0" OR rc STREQUAL "0" OR
      NOT log MATCHES "libretro[.]host[.]xrgb8888 [.]+[*][*][*]Failed")
    message("${log}")
    set(fault "control: the RGB565 core did not fail libretro.host.xrgb8888")
  endif()
endif()
file(COPY_FILE "${saved}" "${module}")
file(REMOVE "${saved}")
if(NOT fault STREQUAL "")
  message(FATAL_ERROR "foreign_core: ${fault}")
endif()

file(STRINGS "${CI}/hashes.txt" rows)
list(LENGTH rows count)
message(STATUS "foreign_core: ${count} hashes.txt rows identical, the libretro.host cases passed "
  "with the foreign core and the RGB565 control failed")
