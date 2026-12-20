# muhtari-run --sweep tests.
#
# This file is also the checks themselves, run as
#   cmake -DRUN=<muhtari-run> [-DEMULATOR=<list>] -DCASE=<name> [-DDIR=<image dir>]
#     -P tests/sweep/tests.cmake
# EMULATOR is the build's CMAKE_CROSSCOMPILING_EMULATOR, so an emulated lane
# runs its own guest binary.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  if(CASE STREQUAL "runner.sweep.single")
    # Fault prevented: the single-image path drops or reorders a rung, names
    # the wrong stop, or prints a summary that disagrees with the one image
    # it judged.
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep simple.bas.a78
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    set(want "image done loads+draws+changes+responds - path simple.bas.a78\n"
      "sweep: 1 files: 1 done, 0 fail, 0 refused, 0 skipped\n"
      "sweep: rungs loads=1 draws=1 changes=1 sound=0 responds=1\n")
    string(CONCAT want ${want})
    if(NOT rc STREQUAL "0" OR NOT err STREQUAL "" OR NOT out STREQUAL want)
      message(FATAL_ERROR "sweep single: expected exit 0 and output\n${want}"
        "got exit ${rc} and output\n${out}${err}")
    endif()
    return()
  endif()
  message(FATAL_ERROR "unknown CASE '${CASE}'")
endif()

# The sweep's supported platforms are the native release lanes; the wasm32
# lane is excluded from the cross-lane comparison, so this file registers its
# targets and tests on the ci inventory only. The -P bodies above run on any
# host.
if(MUHTARI_INVENTORY STREQUAL "ci")
  string(REPLACE ";" "$<SEMICOLON>" sweep_emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")
  set(sweep_check ${CMAKE_COMMAND} "-DRUN=$<TARGET_FILE:muhtari-run>"
    "-DEMULATOR=${sweep_emulator}")

  muhtari_add_test(NAME runner.sweep.single
    COMMAND ${sweep_check} -DCASE=runner.sweep.single -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 10)
  set_tests_properties(runner.sweep.single PROPERTIES
    WORKING_DIRECTORY ${MUHTARI_BUILT_DIR}/simple
    FIXTURES_REQUIRED built_simple)
endif()
