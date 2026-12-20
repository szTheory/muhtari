# The shared ladder's regression control. Run with -P:
#   cmake -DBUILD=<build tree> -DCONFIG=<config> -DBUILT=<built dir>
#     -DPROBE=<runner-probe dir> -DROOT=<source tree>
#     -DPREDICATE=<muhtari-test-predicate> -DCONTROL=<muhtari-run-ladder-control>
#     -DPREDICATE_VARIANT=<...-ladder-variant> -DRUNNER_VARIANT=<...-ladder-variant>
#     -DLOADS_NAME=<rung> -DDONE_NAME=<stop> -DREFUSAL_NAME=<refusal>
#     -DFIRST_INPUT=<frame> [-DEMULATOR=<wrapper>] -P ladder_controls.cmake
#
# The ladder's script, rungs, stops and refusals exist once in
# runner/ladder.c, consumed by the ledger predicate and the runner. Three
# parts prove it, and each is required:
#   1. The normal predicate and the normal control runner print the same
#      lines for the simple fixture, and both show its rung sequence.
#   2. Renamed variant builds of both consumers print the renamed rung and
#      stop, and the normal builds do not, so an edit to the shared names
#      moves both verdicts.
#   3. On a refused image, both variants print the renamed refusal and both
#      normal builds print the real one. FIRST_INPUT past the ladder's length
#      removes "responds" from both variants and not from the normal builds.
# What these cannot prove: the baseline agreement alone would pass on two
# identical copies, and an obfuscated copy could still pass the source scan.
# The variant builds and the comment-normalized source scan together reject
# a consumer that keeps its own ladder copy.
#
# Every built binary runs through ${EMULATOR}, exactly as local_fixture.cmake
# runs the predicate: empty on a native lane, the build's cross emulator on a
# cross lane, so a PowerPC build runs under qemu and the control does not
# silently skip.
foreach(var BUILD BUILT PROBE ROOT PREDICATE CONTROL PREDICATE_VARIANT RUNNER_VARIANT
    LOADS_NAME DONE_NAME REFUSAL_NAME FIRST_INPUT)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "ladder control: -D${var} is required")
  endif()
endforeach()
if(NOT DEFINED CONFIG)
  set(CONFIG "")
endif()
if(NOT DEFINED EMULATOR)
  set(EMULATOR "")
endif()

# The number of assertions this script must pass. A silently skipped
# assertion prints a shorter count and fails instead of passing quietly.
set(expected_assertions 20)

set(assertions 0)
function(ladder_pass name)
  math(EXPR count "${assertions} + 1")
  set(assertions "${count}" PARENT_SCOPE)
  message(STATUS "ladder control: ${name}")
endfunction()

function(ladder_fail name detail)
  message(FATAL_ERROR "ladder control: ${name}: ${detail}")
endfunction()

# Runs a command and sets its stdout, stderr and exit status in the caller.
function(ladder_run out err rc)
  execute_process(COMMAND ${ARGN}
    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
  set(${out} "${o}" PARENT_SCOPE)
  set(${err} "${e}" PARENT_SCOPE)
  set(${rc} "${r}" PARENT_SCOPE)
endfunction()

# The on-demand targets are built with the host build tool, so no emulator.
set(build_cmd ${CMAKE_COMMAND} --build "${BUILD}")
if(NOT CONFIG STREQUAL "")
  list(APPEND build_cmd --config "${CONFIG}")
endif()
list(APPEND build_cmd --target muhtari-run-ladder-control
  muhtari-test-predicate-ladder-variant muhtari-run-ladder-variant)
execute_process(COMMAND ${build_cmd}
  OUTPUT_VARIABLE build_out ERROR_VARIABLE build_out RESULT_VARIABLE build_rc)
if(NOT build_rc STREQUAL "0")
  message(FATAL_ERROR "ladder control: the variant targets did not build (exit ${build_rc})\n${build_out}")
endif()
message(STATUS "ladder control: the variant targets built")

set(simple "${BUILT}/simple/simple.bas.a78")
set(refused "${PROBE}/bad-magic-1000")
if(NOT EXISTS "${simple}")
  message(FATAL_ERROR "ladder control: ${simple} does not exist")
endif()
if(NOT EXISTS "${refused}")
  message(FATAL_ERROR "ladder control: ${refused} does not exist")
endif()

# 1. The normal predicate and the normal control runner agree on simple, and
#    both show its rung sequence.
ladder_run(pred_out pred_err pred_rc ${EMULATOR} "${PREDICATE}" --ladder "${simple}")
ladder_run(ctl_out ctl_err ctl_rc ${EMULATOR} "${CONTROL}" --ladder "${simple}")
if(NOT pred_rc STREQUAL "0")
  ladder_fail("normal predicate exits 0 on simple" "exit ${pred_rc}: ${pred_out}${pred_err}")
endif()
ladder_pass("normal predicate exits 0 on simple")
if(NOT ctl_rc STREQUAL "0")
  ladder_fail("normal control runner exits 0 on simple" "exit ${ctl_rc}: ${ctl_out}${ctl_err}")
endif()
ladder_pass("normal control runner exits 0 on simple")
if(NOT pred_out STREQUAL ctl_out)
  ladder_fail("predicate and control runner agree on simple"
    "expected:\n${pred_out}\nobserved:\n${ctl_out}")
endif()
ladder_pass("predicate and control runner agree on simple")
if(NOT pred_out MATCHES "^rung loads\r?\nrung draws\r?\nrung changes\r?\nrung responds\r?\ndone\r?\n$")
  ladder_fail("simple shows loads, draws, changes, responds, done" "observed:\n${pred_out}")
endif()
ladder_pass("simple shows loads, draws, changes, responds, done")

# 2. The renamed variant builds print the renamed rung and stop; the normal
#    builds print neither.
ladder_run(pv_out pv_err pv_rc ${EMULATOR} "${PREDICATE_VARIANT}" --ladder "${simple}")
ladder_run(rv_out rv_err rv_rc ${EMULATOR} "${RUNNER_VARIANT}" --ladder "${simple}")
if(NOT pv_rc STREQUAL "0" OR NOT pv_out MATCHES "rung ${LOADS_NAME}")
  ladder_fail("predicate variant prints the renamed rung"
    "exit ${pv_rc}, observed:\n${pv_out}${pv_err}")
endif()
ladder_pass("predicate variant prints the renamed rung")
if(NOT pv_out MATCHES "${DONE_NAME}\r?\n$")
  ladder_fail("predicate variant prints the renamed stop" "observed:\n${pv_out}${pv_err}")
endif()
ladder_pass("predicate variant prints the renamed stop")
if(NOT rv_rc STREQUAL "0" OR NOT rv_out MATCHES "rung ${LOADS_NAME}")
  ladder_fail("runner variant prints the renamed rung"
    "exit ${rv_rc}, observed:\n${rv_out}${rv_err}")
endif()
ladder_pass("runner variant prints the renamed rung")
if(NOT rv_out MATCHES "${DONE_NAME}\r?\n$")
  ladder_fail("runner variant prints the renamed stop" "observed:\n${rv_out}${rv_err}")
endif()
ladder_pass("runner variant prints the renamed stop")
if(pred_out MATCHES "${LOADS_NAME}|${DONE_NAME}")
  ladder_fail("normal predicate prints no renamed name" "observed:\n${pred_out}")
endif()
ladder_pass("normal predicate prints no renamed name")
if(ctl_out MATCHES "${LOADS_NAME}|${DONE_NAME}")
  ladder_fail("normal control runner prints no renamed name" "observed:\n${ctl_out}")
endif()
ladder_pass("normal control runner prints no renamed name")

# 3. A refused image prints the renamed refusal in both variants and the real
#    one in both normal builds, each with exit 3.
ladder_run(pvr_out pvr_err pvr_rc ${EMULATOR} "${PREDICATE_VARIANT}" --ladder "${refused}")
ladder_run(rvr_out rvr_err rvr_rc ${EMULATOR} "${RUNNER_VARIANT}" --ladder "${refused}")
ladder_run(predr_out predr_err predr_rc ${EMULATOR} "${PREDICATE}" --ladder "${refused}")
ladder_run(ctlr_out ctlr_err ctlr_rc ${EMULATOR} "${CONTROL}" --ladder "${refused}")
if(NOT pvr_rc STREQUAL "3" OR NOT pvr_out MATCHES "refused ${REFUSAL_NAME}")
  ladder_fail("predicate variant prints the renamed refusal"
    "exit ${pvr_rc}, observed:\n${pvr_out}${pvr_err}")
endif()
ladder_pass("predicate variant prints the renamed refusal")
if(NOT rvr_rc STREQUAL "3" OR NOT rvr_out MATCHES "refused ${REFUSAL_NAME}")
  ladder_fail("runner variant prints the renamed refusal"
    "exit ${rvr_rc}, observed:\n${rvr_out}${rvr_err}")
endif()
ladder_pass("runner variant prints the renamed refusal")
if(NOT predr_rc STREQUAL "3" OR NOT predr_out MATCHES "refused invalid-image\r?\n")
  ladder_fail("normal predicate prints the real refusal"
    "exit ${predr_rc}, observed:\n${predr_out}${predr_err}")
endif()
ladder_pass("normal predicate prints the real refusal")
if(NOT ctlr_rc STREQUAL "3" OR NOT ctlr_out MATCHES "refused invalid-image\r?\n")
  ladder_fail("normal control runner prints the real refusal"
    "exit ${ctlr_rc}, observed:\n${ctlr_out}${ctlr_err}")
endif()
ladder_pass("normal control runner prints the real refusal")

# 4. FIRST_INPUT past the ladder's length removes "responds" from both
#    variants and not from the normal builds.
if(pv_out MATCHES "rung responds")
  ladder_fail("predicate variant does not respond without input" "observed:\n${pv_out}")
endif()
ladder_pass("predicate variant does not respond without input")
if(rv_out MATCHES "rung responds")
  ladder_fail("runner variant does not respond without input" "observed:\n${rv_out}")
endif()
ladder_pass("runner variant does not respond without input")
if(NOT pred_out MATCHES "rung responds")
  ladder_fail("normal predicate responds with input" "observed:\n${pred_out}")
endif()
ladder_pass("normal predicate responds with input")
if(NOT ctl_out MATCHES "rung responds")
  ladder_fail("normal control runner responds with input" "observed:\n${ctl_out}")
endif()
ladder_pass("normal control runner responds with input")

# The source scan. A consumer that keeps its own ladder copy drifts silently,
# so the scan reads the module's own header and source, strips block and line
# comments, and rejects any unprefixed identifier or exact rung, stop or
# refusal name literal in the consumers. The API prefix muhtari__ladder_ is
# the shared interface and is allowed. One named allowance covers the runner's
# pre-existing hardware identity label at runner/main.c:493: an exact "sound"
# literal beside print_bits and MUHTARI__BITS_SOUND is not a ladder copy. The
# allowance cannot hide a real copy, which is a name table of several exact
# rung-name literals or a RUNG_/LADDER_/ladder_script identifier, none of
# which carries that context.
file(READ "${ROOT}/runner/ladder.h" ladder_header)
file(READ "${ROOT}/runner/ladder.c" ladder_source)
set(ladder_module "${ladder_header}\n${ladder_source}")
set(ladder_identifiers ladder_script LADDER_FRAMES LADDER_FIRST_INPUT
  RUNG_LOADS RUNG_DRAWS RUNG_CHANGES RUNG_SOUND RUNG_RESPONDS RUNG_COUNT)
foreach(identifier IN LISTS ladder_identifiers)
  string(FIND "${ladder_module}" "${identifier}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "ladder control: the module no longer defines ${identifier}; update the scan list")
  endif()
endforeach()
set(ladder_names loads draws changes sound responds
  done frame-error input-error
  invalid-image truncated-image unsupported-size unsupported-2600
  unsupported-board unsupported-region unsupported-device)
foreach(name IN LISTS ladder_names)
  string(FIND "${ladder_module}" "\"${name}\"" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "ladder control: the module no longer prints \"${name}\"; update the scan list")
  endif()
endforeach()

file(GLOB ladder_consumers "${ROOT}/runner/*.c")
list(REMOVE_ITEM ladder_consumers "${ROOT}/runner/ladder.c")
list(APPEND ladder_consumers "${ROOT}/tests/compat/predicate.c")
list(LENGTH ladder_consumers ladder_consumer_count)

function(ladder_scan out_hits)
  set(hits "")
  foreach(file IN LISTS ARGN)
    file(READ "${file}" text)
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" text "${text}")
    string(REPLACE ";" "<semi>" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    set(number 0)
    foreach(line IN LISTS lines)
      math(EXPR number "${number} + 1")
      string(REPLACE "<semi>" ";" line "${line}")
      string(REGEX REPLACE "//.*$" "" code "${line}")
      foreach(identifier IN LISTS ladder_identifiers)
        if(code MATCHES "(^|[^A-Za-z0-9_])${identifier}([^A-Za-z0-9_]|$)")
          list(APPEND hits "${file}:${number}: identifier ${identifier}")
        endif()
      endforeach()
      foreach(name IN LISTS ladder_names)
        if(code MATCHES "\"${name}\"")
          if(NOT (name STREQUAL "sound" AND code MATCHES "print_bits" AND code MATCHES "MUHTARI__BITS_SOUND"))
            list(APPEND hits "${file}:${number}: literal \"${name}\"")
          endif()
        endif()
      endforeach()
    endforeach()
  endforeach()
  set(${out_hits} "${hits}" PARENT_SCOPE)
endfunction()

ladder_scan(ladder_hits ${ladder_consumers})
if(NOT ladder_hits STREQUAL "")
  ladder_fail("the consumers keep no ladder copy" "hits:\n${ladder_hits}")
endif()
message(STATUS "ladder control: scanned ${ladder_consumer_count} files, 0 hits")
ladder_pass("the consumers keep no ladder copy")

# The fixture proves a genuine copy is still rejected by file and line, and
# that the "sound" allowance does not swallow it.
set(ladder_fixture "${BUILD}/ladder-control/copied_names.c")
file(MAKE_DIRECTORY "${BUILD}/ladder-control")
file(WRITE "${ladder_fixture}"
  "// a consumer that keeps its own rung table\nstatic const char *const names[] = {\"loads\", \"draws\", \"changes\", \"sound\", \"responds\"};\n")
ladder_scan(ladder_fixture_hits "${ladder_fixture}")
set(ladder_want_loads "${ladder_fixture}:2: literal \"loads\"")
set(ladder_want_sound "${ladder_fixture}:2: literal \"sound\"")
string(FIND "${ladder_fixture_hits}" "${ladder_want_loads}" ladder_loads_at)
string(FIND "${ladder_fixture_hits}" "${ladder_want_sound}" ladder_sound_at)
if(ladder_loads_at EQUAL -1 OR ladder_sound_at EQUAL -1)
  ladder_fail("the fixture copy is rejected by file and line" "hits:\n${ladder_fixture_hits}")
endif()
message(STATUS "ladder control: fixture rejected at ${ladder_fixture}:2")
ladder_pass("the fixture copy is rejected by file and line")

if(assertions LESS expected_assertions)
  message(FATAL_ERROR "ladder control: ${assertions} assertions passed, expected at least ${expected_assertions}")
endif()
message(STATUS "ladder control: ${assertions} assertions passed")
