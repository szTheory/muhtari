# Test-inventory ratchet, run as
#   cmake -DROOT=<source dir> [-DGIT=<git>] [-DBASE=<commit>]
#         -P inventory_ratchet.cmake
#   cmake -DCI_YML=<ci.yml> -P inventory_ratchet.cmake
#   cmake -DROOT=<source dir> -DGIT=<git> -DCI_YML=<ci.yml>
#         -DSELFTEST=ON -DWORK=<scratch dir> -P inventory_ratchet.cmake
# Fault prevented: a pull request removing a test from its registration and
# its inventory together, or growing an inventory past its reviewed cap, with
# nothing noticing. The ratchet reads tests/inventory/caps.txt (one
# "name<TAB>cap" line per inventory) and for each listed inventory asserts the
# file exists, every data line is sorted with no duplicate name, and the live
# count is at or below the cap. With BASE it also requires every name present
# at BASE:tests/inventory/<name> to stay present unless
# tests/inventory/allow.txt has "<name> <test> <expiry YYYY-MM-DD> <reason>"
# expiring from today (UTC, or SOURCE_DATE_EPOCH) through 60 days on; a base
# file it cannot read fails closed. It prints additions (live names absent at
# BASE). With CI_YML it asserts the hygiene job runs this script with the pull
# request base SHA; SELFTEST proves both that assertion and the inventory
# checks can fail, on throwaway copies.
cmake_minimum_required(VERSION 3.25)

set(inventory_ratchet_self "${CMAKE_CURRENT_LIST_FILE}")
set(inventory_ratchet_ci_message
  "ci.yml: hygiene job does not run tests/cmake/inventory_ratchet.cmake with the pull request base SHA")

# The text of FILE split into lines, with list syntax neutralised so a
# semicolon in a comment cannot split a line.
function(inventory_ratchet_lines file out)
  file(READ "${file}" text)
  string(REPLACE ";" "<semicolon>" text "${text}")
  string(REPLACE "\n" ";" lines "${text}")
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# One top-level job block of a workflow: its header and every line indented
# four spaces or more, up to the next job or key.
function(inventory_ratchet_block name content out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${content}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# True when the hygiene job runs the ratchet with the pull request base SHA.
function(inventory_ratchet_ci_ok content out)
  set(ok FALSE)
  inventory_ratchet_block(hygiene "${content}" block)
  if(NOT block STREQUAL "")
    string(REPLACE "\n" ";" lines "${block}")
    set(command "-P tests/cmake/inventory_ratchet.cmake")
    set(base [[-DBASE="${{ github.event.pull_request.base.sha }}"]])
    foreach(line IN LISTS lines)
      string(FIND "${line}" "${command}" at_command)
      string(FIND "${line}" "${base}" at_base)
      if(NOT at_command EQUAL -1 AND NOT at_base EQUAL -1)
        set(ok TRUE)
      endif()
    endforeach()
  endif()
  set(${out} "${ok}" PARENT_SCOPE)
endfunction()

# Every fault in the inventories named by caps.txt; empty means they hold.
# Additions are printed as STATUS lines.
function(inventory_ratchet_check root git base out)
  set(bad "")
  set(notes "")
  set(caps_file "${root}/tests/inventory/caps.txt")
  if(NOT EXISTS "${caps_file}")
    message(FATAL_ERROR "inventory_ratchet: ${caps_file} is missing")
  endif()
  inventory_ratchet_lines("${caps_file}" caps_lines)
  set(names "")
  foreach(line IN LISTS caps_lines)
    if(line MATCHES "^[ \t]*(#|$)")
      continue()
    endif()
    if(NOT line MATCHES "^([^ \t]+)\t([0-9]+)$")
      list(APPEND bad "tests/inventory/caps.txt: malformed line '${line}'")
      continue()
    endif()
    set(name "${CMAKE_MATCH_1}")
    set(cap "${CMAKE_MATCH_2}")
    list(APPEND names "${name}")
    set("cap_${name}" "${cap}")
  endforeach()
  if(NOT names)
    list(APPEND bad "tests/inventory/caps.txt: no inventories")
  endif()

  set(allowed "")
  set(allow_file "${root}/tests/inventory/allow.txt")
  if(EXISTS "${allow_file}")
    string(TIMESTAMP now "%s" UTC)
    string(TIMESTAMP today "%Y-%m-%d" UTC)
    math(EXPR later "${now} + 60 * 86400")
    set(ENV{SOURCE_DATE_EPOCH} ${later})
    string(TIMESTAMP limit "%Y-%m-%d" UTC)
    inventory_ratchet_lines("${allow_file}" allow_lines)
    foreach(line IN LISTS allow_lines)
      if(line MATCHES "^([^# ][^ ]*) ([^ ]+) ([0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]) [^ ]")
        if(NOT CMAKE_MATCH_3 STRLESS today AND NOT CMAKE_MATCH_3 STRGREATER limit)
          list(APPEND allowed "${CMAKE_MATCH_1} ${CMAKE_MATCH_2}")
        endif()
      elseif(NOT line MATCHES "^(#|$)")
        list(APPEND bad "tests/inventory/allow.txt: malformed line '${line}'")
      endif()
    endforeach()
  endif()

  foreach(name IN LISTS names)
    set(file "tests/inventory/${name}.txt")
    set(path "${root}/${file}")
    if(NOT EXISTS "${path}")
      list(APPEND bad "${file}: file is missing")
      continue()
    endif()
    inventory_ratchet_lines("${path}" lines)
    set(rows "")
    set(row_names "")
    foreach(line IN LISTS lines)
      if(line MATCHES "^[ \t]*(#|$)")
        continue()
      endif()
      if(NOT line MATCHES "^([^\t]+)\t(.+)$")
        list(APPEND bad "${file}: malformed row '${line}'")
        continue()
      endif()
      list(APPEND rows "${line}")
      list(APPEND row_names "${CMAKE_MATCH_1}")
    endforeach()

    set(sorted_rows ${rows})
    list(SORT sorted_rows)
    if(NOT sorted_rows STREQUAL rows)
      list(APPEND bad "${file}: rows are not sorted")
    endif()

    set(unique_names ${row_names})
    list(REMOVE_DUPLICATES unique_names)
    list(LENGTH row_names row_count)
    list(LENGTH unique_names unique_count)
    if(NOT row_count EQUAL unique_count)
      set(seen "")
      set(duplicate "")
      foreach(row_name IN LISTS row_names)
        if(row_name IN_LIST seen)
          set(duplicate "${row_name}")
          break()
        endif()
        list(APPEND seen "${row_name}")
      endforeach()
      list(APPEND bad "${file}: duplicate name ${duplicate}")
    endif()

    list(LENGTH rows count)
    set(cap_key "cap_${name}")
    if(DEFINED "${cap_key}")
      set(cap "${${cap_key}}")
      if(count GREATER cap)
        list(APPEND bad "${file}: ${count} rows, cap ${cap}")
      endif()
    endif()

    if(NOT "${base}" STREQUAL "")
      if("${git}" STREQUAL "")
        message(FATAL_ERROR "inventory_ratchet: -DGIT is required with -DBASE")
      endif()
      execute_process(COMMAND ${git} -C "${root}" show "${base}:${file}"
        RESULT_VARIABLE show_rc OUTPUT_VARIABLE base_text ERROR_QUIET)
      if(NOT show_rc STREQUAL "0")
        list(APPEND bad "${file}: cannot read it at BASE ${base}")
      else()
        string(REPLACE ";" "<semicolon>" base_text "${base_text}")
        string(REPLACE "\n" ";" base_lines "${base_text}")
        set(base_names "")
        foreach(base_line IN LISTS base_lines)
          if(base_line MATCHES "^([^\t]+)\t")
            list(APPEND base_names "${CMAKE_MATCH_1}")
          endif()
        endforeach()
        foreach(base_name IN LISTS base_names)
          if(NOT base_name IN_LIST row_names)
            if(NOT "${name} ${base_name}" IN_LIST allowed)
              list(APPEND bad "${file}: ${base_name} removed from BASE with no allow line")
            endif()
          endif()
        endforeach()
        foreach(row_name IN LISTS row_names)
          if(NOT row_name IN_LIST base_names)
            list(APPEND notes "${file}: added ${row_name}")
          endif()
        endforeach()
      endif()
    endif()
  endforeach()

  set(${out} "${bad}" PARENT_SCOPE)
  foreach(note IN LISTS notes)
    message(STATUS "inventory_ratchet: ${note}")
  endforeach()
endfunction()

if(SELFTEST)
  foreach(var CI_YML GIT WORK)
    if("${${var}}" STREQUAL "")
      message(FATAL_ERROR "inventory_ratchet: -D${var} is required with -DSELFTEST=ON")
    endif()
  endforeach()
  file(READ "${CI_YML}" raw)
  string(REPLACE ";" "<semicolon>" safe "${raw}")
  inventory_ratchet_ci_ok("${safe}" ok)
  if(NOT ok)
    message(FATAL_ERROR "inventory_ratchet self-test: the real ci.yml failed the hygiene check")
  endif()

  set(base_arg [[-DBASE="${{ github.event.pull_request.base.sha }}"]])
  string(REPLACE "${base_arg}" "" fault_no_base "${raw}")
  if(fault_no_base STREQUAL raw)
    message(FATAL_ERROR "inventory_ratchet self-test: could not drop the base argument")
  endif()
  string(REPLACE "-P tests/cmake/inventory_ratchet.cmake"
    "-P tests/cmake/check_junit.cmake" fault_no_step "${raw}")
  if(fault_no_step STREQUAL raw)
    message(FATAL_ERROR "inventory_ratchet self-test: could not drop the ratchet step")
  endif()
  file(MAKE_DIRECTORY "${WORK}")
  foreach(fault IN ITEMS fault_no_base fault_no_step)
    file(WRITE "${WORK}/${fault}.yml" "${${fault}}")
    execute_process(COMMAND ${CMAKE_COMMAND} "-DCI_YML=${WORK}/${fault}.yml"
      -P "${inventory_ratchet_self}"
      RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
    if(rc STREQUAL "0")
      message(FATAL_ERROR "inventory_ratchet self-test: ${fault} passed:\n${out}")
    endif()
    # CMake wraps a long FATAL_ERROR across lines; flatten before matching.
    string(REPLACE "\n" " " flat "${out}")
    if(NOT flat MATCHES "hygiene job does not run tests/cmake/inventory_ratchet[.]cmake with +the pull request base SHA")
      message(FATAL_ERROR "inventory_ratchet self-test: ${fault} was not rejected by name:\n${out}")
    endif()
  endforeach()
  message(STATUS "inventory_ratchet self-test: both ci.yml faults are named")

  # One throwaway repository whose first commit is the base.
  set(repo "${WORK}/inventory_repo")
  file(REMOVE_RECURSE "${repo}")
  file(MAKE_DIRECTORY "${repo}/tests/inventory")
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.one\ta\na.three\ta\na.two\ta\n")
  file(WRITE "${repo}/tests/inventory/beta.txt" "b.one\tb\nb.two\tb\n")
  file(WRITE "${repo}/tests/inventory/caps.txt" "alpha\t3\nbeta\t2\n")
  file(WRITE "${repo}/tests/inventory/allow.txt" "# fixture allow file\n")
  execute_process(COMMAND ${GIT} -C "${repo}" init -q COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND ${GIT} -C "${repo}" add . COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND ${GIT} -C "${repo}" -c user.name=fixture
    -c user.email=fixture@users.noreply.github.com -c commit.gpgsign=false
    -c core.hooksPath=/dev/null commit -q -m base COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND ${GIT} -C "${repo}" rev-parse HEAD
    OUTPUT_VARIABLE base OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)

  # Runs the ratchet over the fixture; want is the exit code, regex the
  # required output (or - for none).
  function(inventory_ratchet_case name want regex)
    execute_process(COMMAND ${CMAKE_COMMAND} "-DROOT=${repo}" "-DGIT=${GIT}"
      "-DBASE=${base}" -P "${inventory_ratchet_self}"
      RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE out)
    if(NOT code STREQUAL want)
      message(FATAL_ERROR "inventory_ratchet self-test: ${name}: want exit ${want}, got ${code}\n${out}")
    endif()
    if(NOT regex STREQUAL "-" AND NOT out MATCHES "${regex}")
      message(FATAL_ERROR "inventory_ratchet self-test: ${name}: output lacks '${regex}'\n${out}")
    endif()
    message(STATUS "inventory_ratchet self-test: ${name}: exit ${code} as wanted")
  endfunction()

  # 1. pass at the cap
  inventory_ratchet_case("pass at the cap" 0 -)

  # 2. a count above the cap is named
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.four\ta\na.one\ta\na.three\ta\na.two\ta\n")
  inventory_ratchet_case("count above the cap" 1 "alpha[.]txt: 4 rows, cap 3")

  # 3. an unsorted row is named
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.two\ta\na.one\ta\na.three\ta\n")
  inventory_ratchet_case("unsorted row" 1 "alpha[.]txt: rows are not sorted")

  # 4. a duplicate is named
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.one\ta\na.one\ta\na.two\ta\n")
  inventory_ratchet_case("duplicate row" 1 "alpha[.]txt: duplicate name a[.]one")

  # 5. a removal without an allow line is named
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.one\ta\na.two\ta\n")
  file(WRITE "${repo}/tests/inventory/allow.txt" "# fixture allow file\n")
  inventory_ratchet_case("removal without allow" 1
    "alpha[.]txt: a[.]three removed from BASE with no allow line")

  # 6. a removal with a dated allow line passes
  string(TIMESTAMP now "%s" UTC)
  math(EXPR later "${now} + 30 * 86400")
  set(ENV{SOURCE_DATE_EPOCH} ${later})
  string(TIMESTAMP expiry "%Y-%m-%d" UTC)
  set(ENV{SOURCE_DATE_EPOCH} ${now})
  file(WRITE "${repo}/tests/inventory/allow.txt"
    "alpha a.three ${expiry} fixture removal\n")
  inventory_ratchet_case("removal with dated allow" 0 -)

  # 7. a removal with an expired allow line is named
  math(EXPR earlier "${now} - 86400")
  set(ENV{SOURCE_DATE_EPOCH} ${earlier})
  string(TIMESTAMP expired "%Y-%m-%d" UTC)
  set(ENV{SOURCE_DATE_EPOCH} ${now})
  file(WRITE "${repo}/tests/inventory/allow.txt"
    "alpha a.three ${expired} fixture removal\n")
  inventory_ratchet_case("removal with expired allow" 1
    "alpha[.]txt: a[.]three removed from BASE with no allow line")

  # 8. an addition is printed
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.four\ta\na.one\ta\na.three\ta\na.two\ta\n")
  file(WRITE "${repo}/tests/inventory/caps.txt" "alpha\t4\nbeta\t2\n")
  file(WRITE "${repo}/tests/inventory/allow.txt" "# fixture allow file\n")
  inventory_ratchet_case("addition printed" 0 "alpha[.]txt: added a[.]four")

  # 9. a base inventory file missing from the base commit fails closed
  file(WRITE "${repo}/tests/inventory/alpha.txt" "a.one\ta\na.three\ta\na.two\ta\n")
  file(WRITE "${repo}/tests/inventory/caps.txt" "alpha\t3\nbeta\t2\ngamma\t1\n")
  file(WRITE "${repo}/tests/inventory/gamma.txt" "g.one\tg\n")
  inventory_ratchet_case("missing base file" 1 "gamma[.]txt: cannot read it at BASE")

  message(STATUS "inventory_ratchet self-test: nine inventory cases and both ci.yml faults rejected")
  return()
endif()

if("${ROOT}" STREQUAL "" AND "${CI_YML}" STREQUAL "")
  message(FATAL_ERROR "inventory_ratchet: -DROOT or -DCI_YML is required")
endif()

if(NOT "${CI_YML}" STREQUAL "")
  file(READ "${CI_YML}" raw)
  string(REPLACE ";" "<semicolon>" safe "${raw}")
  inventory_ratchet_ci_ok("${safe}" ok)
  if(NOT ok)
    message(FATAL_ERROR "${inventory_ratchet_ci_message}")
  endif()
  message(STATUS "inventory_ratchet: the hygiene job runs the ratchet with the pull request base SHA")
endif()

if("${ROOT}" STREQUAL "")
  return()
endif()

inventory_ratchet_check("${ROOT}" "${GIT}" "${BASE}" bad)
if(bad)
  list(JOIN bad "\n  " bad)
  message(FATAL_ERROR "inventory_ratchet:\n  ${bad}")
endif()
message(STATUS "inventory_ratchet: every inventory is sorted, unique and within its cap")
