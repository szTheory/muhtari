# Fault prevented: a workflow calls a scripts/*.sh file directly while the file is committed 100644, so the hosted run fails at its first step (run 50350371979).
cmake_minimum_required(VERSION 3.25)

# Collect every scripts/*.sh occurrence in one command line that is not
# explicitly run through sh or bash, and name each whose committed mode is not
# 100755. File text is only ever matched, never run.
function(workflow_scripts_scan command number file)
  string(REGEX REPLACE "#.*$" "" command "${command}")
  string(REGEX REPLACE "(^|[^A-Za-z0-9_])(sh|bash) +scripts/[A-Za-z0-9._/-]+[.]sh" "\\1" command "${command}")
  string(REGEX MATCHALL "scripts/[A-Za-z0-9._/-]+[.]sh" found "${command}")
  list(REMOVE_DUPLICATES found)
  if(NOT found)
    return()
  endif()
  get_filename_component(base "${file}" NAME)
  set(hits "")
  foreach(path IN LISTS found)
    list(FIND modes "${path}=100755" executable)
    if(executable EQUAL -1)
      list(APPEND hits "${base}:${number}: ${path}")
    endif()
  endforeach()
  if(hits)
    set(bad ${bad} ${hits} PARENT_SCOPE)
  endif()
endfunction()

if(SELFTEST)
  if("${WORK}" STREQUAL "" OR "${GIT}" STREQUAL "")
    message(FATAL_ERROR "workflow_scripts: -DWORK and -DGIT are required with -DSELFTEST=ON")
  endif()

  # A throwaway repository whose fixture has one bare 100644 call in a literal
  # block, one in a folded block and one in a literal block carrying a trailing
  # comment, beside a sh-prefixed call and a paths: entry that must pass.
  file(REMOVE_RECURSE "${WORK}")
  set(fixture "${WORK}/fixture")
  file(MAKE_DIRECTORY "${fixture}/.github/workflows" "${fixture}/scripts")
  file(WRITE "${fixture}/.github/workflows/fixture.yml"
    "on: push\n"
    "paths: [scripts/paths-only.sh]\n"
    "jobs:\n"
    "  a:\n"
    "    steps:\n"
    "      - run: |\n"
    "          sh scripts/nonexec.sh\n"
    "          scripts/exec.sh\n"
    "          scripts/nonexec.sh\n"
    "      - run: >-\n"
    "          scripts/folded.sh\n"
    "      - run: |  # a trailing comment keeps the block form\n"
    "          scripts/commented.sh\n")
  foreach(script exec nonexec folded commented paths-only)
    file(WRITE "${fixture}/scripts/${script}.sh" "#!/bin/sh\n")
  endforeach()
  execute_process(COMMAND "${GIT}" -C "${fixture}" init -q
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${GIT}" -C "${fixture}" add .
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${GIT}" -C "${fixture}" update-index --chmod=+x scripts/exec.sh
    COMMAND_ERROR_IS_FATAL ANY)

  execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${fixture}" "-DGIT=${GIT}"
    -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE fixture_rc OUTPUT_VARIABLE fixture_out ERROR_VARIABLE fixture_out)
  if("${fixture_rc}" STREQUAL "0")
    message(FATAL_ERROR "workflow_scripts self-test: the fixture with bare 100644 calls passed:\n${fixture_out}")
  endif()
  message(STATUS "workflow_scripts self-test: the fixture fails with exit ${fixture_rc}")

  string(REGEX MATCHALL "fixture[.]yml:" fixture_hits "${fixture_out}")
  list(LENGTH fixture_hits fixture_count)
  if(NOT fixture_count EQUAL 3)
    message(FATAL_ERROR "workflow_scripts self-test: expected exactly three named fixture faults, got ${fixture_count}:\n${fixture_out}")
  endif()
  if(NOT fixture_out MATCHES "fixture[.]yml:[0-9]+: scripts/nonexec[.]sh")
    message(FATAL_ERROR "workflow_scripts self-test: the literal-block fault is not named:\n${fixture_out}")
  endif()
  if(NOT fixture_out MATCHES "fixture[.]yml:[0-9]+: scripts/folded[.]sh")
    message(FATAL_ERROR "workflow_scripts self-test: the folded-block fault is not named:\n${fixture_out}")
  endif()
  if(NOT fixture_out MATCHES "fixture[.]yml:[0-9]+: scripts/commented[.]sh")
    message(FATAL_ERROR "workflow_scripts self-test: the commented-opener fault is not named:\n${fixture_out}")
  endif()
  if(fixture_out MATCHES "scripts/exec[.]sh")
    message(FATAL_ERROR "workflow_scripts self-test: the bare 100755 call was named:\n${fixture_out}")
  endif()
  if(fixture_out MATCHES "scripts/paths-only[.]sh")
    message(FATAL_ERROR "workflow_scripts self-test: the paths: entry was named:\n${fixture_out}")
  endif()
  message(STATUS "workflow_scripts self-test: exactly the literal and folded 100644 calls are named")

  # An exported tree has no .git. Git must not ascend past WORK into an
  # enclosing work tree, so the missing index fails closed.
  set(export "${WORK}/export")
  file(MAKE_DIRECTORY "${export}/.github/workflows")
  file(WRITE "${export}/.github/workflows/x.yml"
    "on: push\n"
    "jobs:\n"
    "  a:\n"
    "    steps:\n"
    "      - run: scripts/x.sh\n")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${WORK}"
    "${CMAKE_COMMAND}" "-DROOT=${export}" "-DGIT=${GIT}"
    -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE export_rc OUTPUT_VARIABLE export_out ERROR_VARIABLE export_out)
  if("${export_rc}" STREQUAL "0")
    message(FATAL_ERROR "workflow_scripts self-test: an export with no .git passed:\n${export_out}")
  endif()
  if(NOT export_out MATCHES "not a git checkout")
    message(FATAL_ERROR "workflow_scripts self-test: the export failure does not name a missing git checkout:\n${export_out}")
  endif()
  message(STATUS "workflow_scripts self-test: an export with no .git fails closed")
  return()
endif()

if("${ROOT}" STREQUAL "" OR "${GIT}" STREQUAL "")
  message(FATAL_ERROR "workflow_scripts: -DROOT and -DGIT are required")
endif()

# One subprocess: mode, object, stage and path for every tracked script.
execute_process(COMMAND "${GIT}" -C "${ROOT}" ls-files -s -- scripts
  RESULT_VARIABLE git_rc OUTPUT_VARIABLE listing ERROR_VARIABLE git_err)
if(NOT git_rc STREQUAL "0")
  message(FATAL_ERROR "workflow_scripts: not a git checkout; cannot read committed modes: ${git_err}")
endif()
set(modes "")
string(REPLACE "\n" ";" rows "${listing}")
foreach(row IN LISTS rows)
  if(row MATCHES "^([0-7]+) [0-9a-f]+ [0-9]+\t(.+)$")
    list(APPEND modes "${CMAKE_MATCH_2}=${CMAKE_MATCH_1}")
  endif()
endforeach()

# Only a run: scalar is a command. A paths: or paths-ignore: entry names a
# script without running it, so it is outside every block below and skipped.
file(GLOB workflows "${ROOT}/.github/workflows/*.yml" "${ROOT}/.github/workflows/*.yaml")
set(bad "")
foreach(file IN LISTS workflows)
  file(STRINGS "${file}" lines)
  set(in_run FALSE)
  set(folded FALSE)
  set(folded_lines "")
  set(run_indent -1)
  set(run_number 0)
  set(number 0)
  foreach(line IN LISTS lines)
    math(EXPR number "${number} + 1")
    string(REGEX MATCH "^[ ]*" indent "${line}")
    string(LENGTH "${indent}" indent_len)
    if(in_run AND NOT line MATCHES "^[ ]*$" AND indent_len LESS_EQUAL run_indent)
      if(folded)
        string(JOIN " " folded_text "${folded_lines}")
        workflow_scripts_scan("${folded_text}" ${run_number} "${file}")
      endif()
      set(in_run FALSE)
      set(folded FALSE)
    endif()
    if(in_run)
      if(folded)
        list(APPEND folded_lines "${line}")
      else()
        workflow_scripts_scan("${line}" ${number} "${file}")
      endif()
      continue()
    endif()
    # A block opener must name its indicator, so defaults: run: (whose only
    # child is shell:) is not a command block. A trailing comment and an
    # explicit indentation indicator (|2) keep the block form.
    if(line MATCHES "^[ ]*(- )?run:[ ]*[|>][-+]?[0-9]?[ ]*(#.*)?$")
      set(in_run TRUE)
      set(run_indent ${indent_len})
      set(run_number ${number})
      if(line MATCHES "^[ ]*(- )?run:[ ]*[>]")
        set(folded TRUE)
        set(folded_lines "")
      else()
        set(folded FALSE)
      endif()
      continue()
    endif()
    if(line MATCHES "^[ ]*(- )?run:[ ]+(.+)$")
      workflow_scripts_scan("${CMAKE_MATCH_2}" ${number} "${file}")
    endif()
  endforeach()
  if(in_run AND folded)
    string(JOIN " " folded_text "${folded_lines}")
    workflow_scripts_scan("${folded_text}" ${run_number} "${file}")
  endif()
endforeach()

if(bad)
  list(JOIN bad "\n  " bad)
  message(FATAL_ERROR "workflow_scripts: a workflow calls a script that is not executable in git:\n  ${bad}")
endif()
message(STATUS "workflow_scripts: every direct scripts/*.sh invocation is committed 100755")
