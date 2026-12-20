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
set(expected_assertions 18)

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

if(assertions LESS expected_assertions)
  message(FATAL_ERROR "ladder control: ${assertions} assertions passed, expected at least ${expected_assertions}")
endif()
message(STATUS "ladder control: ${assertions} assertions passed")
