# Lane test summary, run after a lane's tests as
#   cmake -DJUNIT=<file or quoted glob> -DSUMMARY=<file> -P junit_summary.cmake
# Fault prevented: a lane whose slow tests, failures or skips are invisible in
# the run summary, so a parallelization or timeout decision is a guess. It
# appends the five slowest testcases, the failure list and the skip count to
# SUMMARY. A missing JUnit file appends a note and exits 0, so a build that
# failed before its tests ran adds no second failure; the CI step is
# continue-on-error, so this never gates a job. A JUnit with no testcases or
# an unreadable file exits 1 naming the fault.
#
# Test names are rendered into markdown, so newlines and backticks are
# replaced and the length is capped before they are written.
cmake_minimum_required(VERSION 3.25)

function(junit_summary_name raw out)
  string(REPLACE "\n" " " name "${raw}")
  string(REPLACE "\r" " " name "${name}")
  string(REPLACE "`" "'" name "${name}")
  string(REPLACE ";" "," name "${name}")
  string(REPLACE "[" "(" name "${name}")
  string(REPLACE "]" ")" name "${name}")
  string(STRIP "${name}" name)
  string(LENGTH "${name}" length)
  if(length GREATER 120)
    string(SUBSTRING "${name}" 0 120 name)
    string(APPEND name "...")
  endif()
  set(${out} "${name}" PARENT_SCOPE)
endfunction()

# The lane name from the JUnit path: build/<lane>/junit*.xml -> <lane>.
function(junit_summary_lane spec out)
  if(spec MATCHES "([^/]+)/junit[^/]*$")
    set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
  else()
    set(${out} "tests" PARENT_SCOPE)
  endif()
endfunction()

# One top-level job block: its header and every line indented four spaces or
# more, up to the next job or key.
function(junit_summary_block name content out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${content}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# Every problem with the six always-on summary steps, one per line; empty
# means it holds. content is ci.yml's text so a fixture can pass a copy.
function(junit_summary_workflow_problems content out)
  set(bad "")
  set(dollar "$")
  set(build_spec "build/${dollar}{{ matrix.preset }}/junit*.xml")
  set(lanes
    "build|${build_spec}"
    "asan|build/asan/junit.xml"
    "nofp|build/nofp/junit.xml"
    "wasm32-build|build/wasm32/junit.xml"
    "library|build/library/junit.xml"
    "hygiene|build/hygiene/junit.xml")
  foreach(entry IN LISTS lanes)
    string(REPLACE "|" ";" pair "${entry}")
    list(GET pair 0 lane)
    list(GET pair 1 spec)
    junit_summary_block("${lane}" "${content}" block)
    if(block STREQUAL "")
      list(APPEND bad "job ${lane} is missing")
      continue()
    endif()
    # The summary step is the one that runs the script; its header, its two
    # non-gating keys and its JUNIT value sit in that step only.
    string(FIND "${block}" "tests/cmake/junit_summary.cmake" at)
    if(at EQUAL -1)
      list(APPEND bad "job ${lane} is missing the always-on test summary step")
      continue()
    endif()
    string(SUBSTRING "${block}" 0 ${at} head)
    string(FIND "${head}" "\n      - " step_at REVERSE)
    if(step_at EQUAL -1)
      list(APPEND bad "job ${lane} is missing the always-on test summary step")
      continue()
    endif()
    string(SUBSTRING "${head}" ${step_at} -1 step)
    string(FIND "${step}" "-DJUNIT=${spec}" spec_at)
    if(spec_at EQUAL -1)
      list(APPEND bad "job ${lane} summary step must read ${spec}")
    endif()
    if(NOT step MATCHES "if: always\\(\\)")
      list(APPEND bad "job ${lane} summary step must be if: always()")
    endif()
    if(NOT step MATCHES "continue-on-error: true")
      list(APPEND bad "job ${lane} summary step must be continue-on-error: true")
    endif()
    if(NOT block MATCHES "-P tests/cmake/junit_summary\\.cmake")
      list(APPEND bad "job ${lane} summary step must run tests/cmake/junit_summary.cmake")
    endif()
  endforeach()
  set(${out} "${bad}" PARENT_SCOPE)
endfunction()

if(SELFTEST)
  foreach(var ROOT WORK)
    if("${${var}}" STREQUAL "")
      message(FATAL_ERROR "junit_summary: -D${var} is required with -DSELFTEST=ON")
    endif()
  endforeach()

  # Every problem with the five slowest rows, in order; empty means they match.
  # The rows are one quoted argument so no list separator is inserted, and each
  # pipe is escaped so it is a literal table pipe, not regex alternation that
  # would make the pattern match every string.
  function(junit_summary_rows_problems observed out)
    set(expected "| slowest.one | 9.5 |\n| slowest.two | 8.25 |\n| slowest.three | 7 |\n| slowest.four | 6.5 |\n| slowest.five | 5 |\n")
    string(REPLACE "|" "[|]" expected "${expected}")
    set(bad "")
    if(NOT observed MATCHES "${expected}")
      list(APPEND bad "the five slowest rows are not in order")
    endif()
    set(${out} "${bad}" PARENT_SCOPE)
  endfunction()

  # Six testcases: one failure at 9.5 s, five more in known order, one skip.
  set(fixture "${WORK}/asan/junit.xml")
  file(WRITE "${fixture}" [=[
<?xml version="1.0" encoding="UTF-8"?>
<testsuite name="(empty)" tests="6" failures="1" disabled="0" skipped="1" hostname="" time="40.25" timestamp="2026-12-19T00:00:00">
	<testcase name="slowest.one" classname="slowest.one" time="9.5" status="fail">
		<failure message="Failed"/>
	</testcase>
	<testcase name="slowest.two" classname="slowest.two" time="8.25" status="run"/>
	<testcase name="slowest.three" classname="slowest.three" time="7" status="run"/>
	<testcase name="slowest.four" classname="slowest.four" time="6.5" status="run"/>
	<testcase name="slowest.five" classname="slowest.five" time="5" status="run"/>
	<testcase name="skipped.six" classname="skipped.six" time="4" status="notrun">
		<skipped message="Disabled"/>
	</testcase>
</testsuite>
]=])
  set(summary "${WORK}/summary.md")
  file(WRITE "${summary}" "")
  execute_process(COMMAND ${CMAKE_COMMAND} "-DJUNIT=${fixture}" "-DSUMMARY=${summary}"
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
  if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "junit_summary self-test: the fixture exited ${rc}:\n${out}")
  endif()
  file(READ "${summary}" observed)
  # The five slowest names in order, the failure name and the skip count.
  set(expected_rows "| slowest.one | 9.5 |\n| slowest.two | 8.25 |\n| slowest.three | 7 |\n| slowest.four | 6.5 |\n| slowest.five | 5 |\n")
  set(problems "")
  if(NOT observed MATCHES "\n\n[|] Test [|] Seconds [|]\n[|] --- [|] ---: [|]\n")
    list(APPEND problems "the table header is missing or malformed")
  endif()
  junit_summary_rows_problems("${observed}" row_problems)
  list(APPEND problems ${row_problems})
  if(NOT observed MATCHES "\nFailures: slowest.one\n")
    list(APPEND problems "the failure name is missing")
  endif()
  if(NOT observed MATCHES "\nSkipped: 1\n")
    list(APPEND problems "the skip count is missing")
  endif()
  if(observed MATCHES "[|] skipped.six [|]")
    list(APPEND problems "a sixth test was reported among the five slowest")
  endif()
  if(problems)
    list(JOIN problems "\n  " problems)
    message(FATAL_ERROR "junit_summary self-test: the fixture summary differs:\n  ${problems}\n"
      "expected rows:\n${expected_rows}\nobserved:\n${observed}")
  endif()

  # The row-order check can fail: a summary whose second and third rows are
  # swapped must be named, so a pattern that matches everything fails here.
  string(REPLACE "| slowest.two | 8.25 |\n| slowest.three | 7 |"
    "| slowest.three | 7 |\n| slowest.two | 8.25 |" reordered "${observed}")
  if(reordered STREQUAL observed)
    message(FATAL_ERROR "junit_summary self-test: reordering the fixture rows changed nothing")
  endif()
  junit_summary_rows_problems("${reordered}" reordered_problems)
  if(NOT reordered_problems MATCHES "the five slowest rows are not in order")
    message(FATAL_ERROR "junit_summary self-test: a reordered summary was not named:\n${reordered}")
  endif()

  # Equal times are broken by name, not encounter order: tie.beta is listed
  # first, but tie.alpha must be reported before it.
  set(tie_fixture "${WORK}/tie/junit.xml")
  file(WRITE "${tie_fixture}" [=[
<?xml version="1.0" encoding="UTF-8"?>
<testsuite name="(empty)" tests="3" failures="0" disabled="0" skipped="0" hostname="" time="7" timestamp="2026-12-19T00:00:00">
	<testcase name="tie.beta" classname="tie.beta" time="3" status="run"/>
	<testcase name="tie.alpha" classname="tie.alpha" time="3" status="run"/>
	<testcase name="tie.gamma" classname="tie.gamma" time="1" status="run"/>
</testsuite>
]=])
  file(WRITE "${summary}" "")
  execute_process(COMMAND ${CMAKE_COMMAND} "-DJUNIT=${tie_fixture}" "-DSUMMARY=${summary}"
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
  if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "junit_summary self-test: the tie fixture exited ${rc}:\n${out}")
  endif()
  file(READ "${summary}" observed)
  if(NOT observed MATCHES "[|] tie[.]alpha [|] 3 [|]\n[|] tie[.]beta [|] 3 [|]")
    message(FATAL_ERROR "junit_summary self-test: equal times are not broken by name:\n${observed}")
  endif()

  # A missing JUnit appends a note and exits 0, so a failed build adds no
  # second failure.
  set(missing "${WORK}/absent/junit.xml")
  file(WRITE "${summary}" "")
  execute_process(COMMAND ${CMAKE_COMMAND} "-DJUNIT=${missing}" "-DSUMMARY=${summary}"
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
  if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "junit_summary self-test: a missing JUnit exited ${rc}, want 0:\n${out}")
  endif()
  file(READ "${summary}" observed)
  string(FIND "${observed}" "No JUnit file at ${missing}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "junit_summary self-test: a missing JUnit did not print its note:\n${observed}")
  endif()

  # A JUnit with no testcases is a fault and is named.
  set(malformed "${WORK}/malformed/junit.xml")
  file(WRITE "${malformed}" "<testsuite name=\"(empty)\" tests=\"0\"></testsuite>\n")
  file(WRITE "${summary}" "")
  execute_process(COMMAND ${CMAKE_COMMAND} "-DJUNIT=${malformed}" "-DSUMMARY=${summary}"
      -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
  if(NOT rc STREQUAL "1")
    message(FATAL_ERROR "junit_summary self-test: a malformed JUnit exited ${rc}, want 1:\n${out}")
  endif()
  if(NOT out MATCHES "junit_summary:" OR NOT out MATCHES "malformed/junit[.]xml"
      OR NOT out MATCHES "no testcases")
    message(FATAL_ERROR "junit_summary self-test: the malformed JUnit was not named:\n${out}")
  endif()

  # Every lane that writes a JUnit carries the step with its non-gating keys.
  file(READ "${ROOT}/.github/workflows/ci.yml" workflow)
  junit_summary_workflow_problems("${workflow}" problems)
  if(problems)
    list(JOIN problems "\n  " problems)
    message(FATAL_ERROR "junit_summary self-test: the CI lanes are broken:\n  ${problems}")
  endif()

  # The control can fail: the asan step losing its if: always() must be named.
  junit_summary_block(asan "${workflow}" asan_block)
  set(gated "        if: always()\n        continue-on-error: true\n        run: >-\n          cmake \"-DJUNIT=build/asan/junit.xml\"")
  if(NOT asan_block MATCHES "if: always\\(\\)\n        continue-on-error: true\n        run: >-\n          cmake \"-DJUNIT=build/asan/junit.xml\"")
    message(FATAL_ERROR "junit_summary self-test: the asan summary step has no if: always() to remove")
  endif()
  string(REPLACE "${gated}" "        continue-on-error: true\n        run: >-\n          cmake \"-DJUNIT=build/asan/junit.xml\"" ungated "${asan_block}")
  if(ungated STREQUAL asan_block)
    message(FATAL_ERROR "junit_summary self-test: removing the asan if: always() changed nothing")
  endif()
  string(REPLACE "${asan_block}" "${ungated}" fixture "${workflow}")
  junit_summary_workflow_problems("${fixture}" problems)
  list(JOIN problems "\n  " problems)
  if(NOT problems MATCHES "job asan summary step must be if: always\\(\\)")
    message(FATAL_ERROR "junit_summary self-test: a removed if: always() was not named:\n  ${problems}")
  endif()

  message(STATUS "junit_summary self-test: five slowest, reordered rows, name tie-break, failure, skip, missing note, malformed fault and six lanes")
  return()
endif()

foreach(var JUNIT SUMMARY)
  if("${${var}}" STREQUAL "")
    message(FATAL_ERROR "junit_summary: -D${var} is required")
  endif()
endforeach()

junit_summary_lane("${JUNIT}" lane)
if(JUNIT MATCHES "[*?]")
  file(GLOB files LIST_DIRECTORIES false "${JUNIT}")
else()
  set(files "${JUNIT}")
endif()

if(NOT files)
  file(APPEND "${SUMMARY}"
    "\n### Lane test summary: ${lane}\n\nNo JUnit file at ${JUNIT}; the lane stopped before its tests ran.\n")
  return()
endif()
foreach(file IN LISTS files)
  if(NOT EXISTS "${file}")
    file(APPEND "${SUMMARY}"
      "\n### Lane test summary: ${lane}\n\nNo JUnit file at ${JUNIT}; the lane stopped before its tests ran.\n")
    return()
  endif()
endforeach()

set(entries "")
set(failures "")
set(skips 0)
foreach(file IN LISTS files)
  file(READ "${file}" xml)
  # One list element per testcase, after neutralising list syntax.
  string(REPLACE ";" "," xml "${xml}")
  string(REPLACE "[" "(" xml "${xml}")
  string(REPLACE "]" ")" xml "${xml}")
  string(REPLACE "<testcase " ";" cases "${xml}")
  if(cases)
    list(POP_FRONT cases)
  endif()
  set(file_cases 0)
  foreach(case IN LISTS cases)
    if(NOT case MATCHES "^name=\"([^\"]*)\"[^>]*time=\"([^\"]*)\"")
      continue()
    endif()
    junit_summary_name("${CMAKE_MATCH_1}" name)
    list(APPEND entries "${CMAKE_MATCH_2}\t${name}")
    if(case MATCHES "<(failure|error)")
      list(APPEND failures "${name}")
    endif()
    if(case MATCHES "<skipped")
      math(EXPR skips "${skips} + 1")
    endif()
    math(EXPR file_cases "${file_cases} + 1")
  endforeach()
  if(file_cases EQUAL 0)
    message(FATAL_ERROR "junit_summary: ${file}: no testcases")
  endif()
endforeach()

# The five slowest by numeric time, ties broken by name so the output is
# deterministic.
set(slowest "")
foreach(round RANGE 1 5)
  set(best "")
  set(best_time "")
  set(best_name "")
  set(best_index -1)
  set(index 0)
  foreach(entry IN LISTS entries)
    string(REGEX MATCH "^([^\t]*)\t(.*)$" unused "${entry}")
    set(time "${CMAKE_MATCH_1}")
    set(name "${CMAKE_MATCH_2}")
    set(better FALSE)
    if(best_index EQUAL -1)
      set(better TRUE)
    elseif(time GREATER best_time)
      set(better TRUE)
    elseif(time EQUAL best_time AND name STRLESS best_name)
      set(better TRUE)
    endif()
    if(better)
      set(best "${entry}")
      set(best_time "${time}")
      set(best_name "${name}")
      set(best_index "${index}")
    endif()
    math(EXPR index "${index} + 1")
  endforeach()
  if(best_index EQUAL -1)
    break()
  endif()
  list(APPEND slowest "${best}")
  list(REMOVE_AT entries "${best_index}")
endforeach()

set(text "\n### Lane test summary: ${lane}\n\nFive slowest tests (seconds):\n\n")
string(APPEND text "| Test | Seconds |\n| --- | ---: |\n")
foreach(entry IN LISTS slowest)
  string(REGEX MATCH "^([^\t]*)\t(.*)$" unused "${entry}")
  string(APPEND text "| ${CMAKE_MATCH_2} | ${CMAKE_MATCH_1} |\n")
endforeach()
if(failures)
  list(JOIN failures ", " failed)
else()
  set(failed "none")
endif()
string(APPEND text "\nFailures: ${failed}\nSkipped: ${skips}\n")
file(APPEND "${SUMMARY}" "${text}")
