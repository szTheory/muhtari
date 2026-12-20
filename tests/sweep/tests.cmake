# muhtari-run --sweep tests.
#
# This file is also the checks themselves, run as
#   cmake -DRUN=<muhtari-run> [-DEMULATOR=<list>] -DCASE=<name> [-DDIR=<image dir>]
#     [-DOUT=<scratch dir>] -P tests/sweep/tests.cmake
# EMULATOR is the build's CMAKE_CROSSCOMPILING_EMULATOR, so an emulated lane
# runs its own guest binary.
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  # Runs muhtari-run with ARGN through expect_fail.cmake: exit code and
  # output matching regex, or the test fails.
  function(expect_exit code regex)
    set(CMD ${EMULATOR} "${RUN}" ${ARGN})
    set(CODE ${code})
    set(REGEX "${regex}")
    include(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../cmake/expect_fail.cmake)
  endfunction()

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
  if(CASE STREQUAL "runner.sweep.refused")
    # Fault prevented: a malformed, truncated or oversized image, or a 2600
    # cartridge, is reported as a failure or with the wrong shared-ladder
    # reason. The sweep names every one of them and exits 77, unlike --probe.
    function(expect_refused image reason)
      execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${image}"
        OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
      if(NOT rc STREQUAL "77" OR NOT err STREQUAL "" OR
          NOT out MATCHES "^image refused - ${reason} path [^\n]*\n" OR
          NOT out MATCHES "\nsweep: 1 files: 0 done, 0 fail, 1 refused, 0 skipped\n")
        message(FATAL_ERROR "sweep refused ${image}: expected exit 77 and ${reason}\n"
          "got exit ${rc}\n${out}${err}")
      endif()
    endfunction()
    expect_refused("${DIR}/bad-magic-1000" "invalid-image")
    expect_refused("${DIR}/header-only" "truncated-image")
    expect_refused("${DIR}/2600-4k" "unsupported-2600")
    file(MAKE_DIRECTORY "${OUT}")
    string(REPEAT "x" 1048705 oversized)
    file(WRITE "${OUT}/oversized" "${oversized}")
    expect_refused("${OUT}/oversized" "unsupported-size")
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.missing")
    # Fault prevented: a missing path prints an image line or a summary, or
    # exits as a refusal, instead of one standard-error line and exit 1. The
    # shareable form names no path.
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${DIR}/no-such-image"
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "1" OR NOT out STREQUAL "" OR
        NOT err MATCHES "^muhtari-run: [^\n]*/no-such-image: cannot open\n$")
      message(FATAL_ERROR "sweep missing: expected exit 1, no output and one message\n"
        "got exit ${rc}\n${out}${err}")
    endif()
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${DIR}/no-such-image" --share
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "1" OR NOT out STREQUAL "" OR NOT err STREQUAL "muhtari-run: cannot open\n")
      message(FATAL_ERROR "sweep missing --share: expected a path-free message\n"
        "got exit ${rc}\n${out}${err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.privacy")
    # Fault prevented: --share names the file, its directory or its image
    # hash, prints an image line, or a missing root names the path, so a
    # pasted summary leaks what the user judged.
    file(REMOVE_RECURSE "${WORK}")
    file(MAKE_DIRECTORY "${WORK}/secret-collection")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/secret-collection/secret-game.a78")
    file(SHA256 "${WORK}/secret-collection/secret-game.a78" image_sha)
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}/secret-collection" --share
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "0")
      message(FATAL_ERROR "sweep privacy: expected exit 0, got ${rc}\n${out}${err}")
    endif()
    foreach(secret secret simple.bas.a78 ${WORK} ${image_sha})
      string(FIND "${out}${err}" "${secret}" at)
      if(NOT at EQUAL -1)
        message(FATAL_ERROR "sweep privacy: '${secret}' appears in shareable output\n${out}${err}")
      endif()
    endforeach()
    string(REGEX MATCHALL "[^\n]+" lines "${out}")
    foreach(line IN LISTS lines)
      if(NOT line MATCHES "^sweep: ")
        message(FATAL_ERROR "sweep privacy: unexpected shareable line: ${line}")
      endif()
    endforeach()
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}/no-such-collection" --share
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "1" OR NOT out STREQUAL "" OR
        NOT err STREQUAL "muhtari-run: cannot open\n")
      message(FATAL_ERROR "sweep privacy: expected exit 1 and a path-free message\n"
        "got exit ${rc}\n${out}${err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.determinism")
    # Fault prevented: the shareable summary depends on the host, the walk
    # order or a timing value, so two runs differ and the cross-lane artifact
    # cannot be compared. The first run's bytes become the artifact, written
    # with LF newlines on every platform.
    file(REMOVE_RECURSE "${WORK}" "${WORK}-stage")
    file(MAKE_DIRECTORY "${WORK}/sub" "${WORK}-stage")
    file(COPY_FILE "${DIAG}/cpu.a78" "${WORK}/cpu.a78")
    file(COPY_FILE "${DIAG}/dma.a78" "${WORK}/dma.a78")
    file(COPY_FILE "${DIAG}/cpu.a78" "${WORK}/sub/nested.a78")
    file(WRITE "${WORK}/notes.txt" "not an image\n")
    file(COPY_FILE "${DIAG}/cpu.a78" "${WORK}-stage/titles.a78")
    execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${WORK}-stage"
      ${CMAKE_COMMAND} -E tar cf "${WORK}/titles.zip" --format=zip titles.a78
      RESULT_VARIABLE zip_rc OUTPUT_VARIABLE zip_out ERROR_VARIABLE zip_err)
    if(NOT zip_rc STREQUAL "0")
      message(FATAL_ERROR "sweep determinism: could not build titles.zip: ${zip_rc}\n${zip_out}${zip_err}")
    endif()
    file(REMOVE_RECURSE "${WORK}-stage")
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}" --share
      OUTPUT_VARIABLE first_out ERROR_VARIABLE first_err RESULT_VARIABLE first_rc)
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}" --share
      OUTPUT_VARIABLE second_out ERROR_VARIABLE second_err RESULT_VARIABLE second_rc)
    if(NOT first_rc STREQUAL second_rc OR NOT first_out STREQUAL second_out OR
        NOT first_err STREQUAL second_err)
      message(FATAL_ERROR "sweep determinism: two runs differ\n"
        "first exit ${first_rc}\n${first_out}${first_err}"
        "second exit ${second_rc}\n${second_out}${second_err}")
    endif()
    if(NOT first_err STREQUAL "")
      message(FATAL_ERROR "sweep determinism: expected no standard error\n${first_err}")
    endif()
    file(CONFIGURE OUTPUT "${OUT}/sweep-share.txt" NEWLINE_STYLE UNIX
      CONTENT "${first_out}" @ONLY)
    file(SIZE "${OUT}/sweep-share.txt" size)
    if(size EQUAL 0)
      message(FATAL_ERROR "sweep determinism: the artifact is empty")
    endif()
    string(REGEX MATCHALL "[^\n]+" lines "${first_out}")
    foreach(line IN LISTS lines)
      if(NOT line MATCHES "^sweep: ")
        message(FATAL_ERROR "sweep determinism: unexpected shareable line: ${line}")
      endif()
    endforeach()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.usage")
    # Fault prevented: another option rides along with --sweep, a second PATH
    # is accepted, or --share stands alone, so a script cannot tell a typo
    # from a run.
    expect_exit(2 "--sweep takes one PATH and no other option" --sweep)
    expect_exit(2 "--sweep takes one PATH and no other option" --sweep "${DIR}/a.a78" --frames 1)
    expect_exit(2 "--sweep takes one PATH and no other option" --sweep "${DIR}/a.a78" "${DIR}/b.a78")
    expect_exit(2 "--sweep takes one PATH and no other option" --sweep --help)
    expect_exit(2 "--sweep takes one PATH and no other option" --frames 1 --sweep "${DIR}/a.a78")
    expect_exit(2 "--share needs --sweep PATH" --share)
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.escape")
    # Fault prevented: a name holding a newline, a tab, a backslash or a
    # control byte breaks the line or injects terminal control. Windows
    # cannot create these names, so the check passes there with a status
    # line.
    if(CMAKE_HOST_WIN32)
      message(STATUS "runner.sweep.escape: skipped on this host")
      return()
    endif()
    file(MAKE_DIRECTORY "${OUT}")
    string(ASCII 1 ctrl)
    set(name "weird${ctrl}name\nline\ttab\\slash")
    file(WRITE "${OUT}/${name}" "not an image")
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${name}"
      WORKING_DIRECTORY "${OUT}" OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    string(REGEX MATCHALL "[^\n]+" lines "${out}")
    list(LENGTH lines count)
    set(image_lines 0)
    foreach(line IN LISTS lines)
      if(line MATCHES "^image ")
        math(EXPR image_lines "${image_lines} + 1")
      endif()
    endforeach()
    string(FIND "${out}" "\\n" has_newline)
    string(FIND "${out}" "\\t" has_tab)
    string(FIND "${out}" "\\\\" has_backslash)
    string(FIND "${out}" "\\x01" has_control)
    if(NOT rc STREQUAL "77" OR NOT err STREQUAL "" OR NOT count EQUAL 4 OR
        NOT image_lines EQUAL 1 OR has_newline EQUAL -1 OR has_tab EQUAL -1 OR
        has_backslash EQUAL -1 OR has_control EQUAL -1)
      message(FATAL_ERROR "sweep escape: expected one physical image line with "
        "escaped \\n, \\t, \\\\ and \\x01, got exit ${rc} and ${count} lines\n${out}${err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.directory")
    # Fault prevented: the walk drops an entry, follows a link, opens an
    # archive, misses a dotfile or a nested file, sorts on the platform's
    # separator instead of the relative bytes, misstates the class counts or
    # the failure-over-refusal status, or joins a directory name ending in a
    # backslash without the separator it needs.
    file(REMOVE_RECURSE "${WORK}" "${WORK}-stage" "${WORK}-empty")
    file(MAKE_DIRECTORY "${WORK}/sub" "${WORK}-stage" "${WORK}-empty")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/.hidden.a78")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/a.a78")
    file(COPY_FILE "${PROBE}/bad-magic-1000" "${WORK}/b.a78")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/sub/c.a78")
    file(WRITE "${WORK}/notes.txt" "not an image\n")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}-stage/simple.bas.a78")
    execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${WORK}-stage"
      ${CMAKE_COMMAND} -E tar cf "${WORK}/titles.zip" --format=zip simple.bas.a78
      RESULT_VARIABLE zip_rc OUTPUT_VARIABLE zip_out ERROR_VARIABLE zip_err)
    if(NOT zip_rc STREQUAL "0")
      message(FATAL_ERROR "sweep directory: could not build titles.zip: ${zip_rc}\n${zip_out}${zip_err}")
    endif()
    file(REMOVE_RECURSE "${WORK}-stage")
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}"
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    string(REGEX MATCHALL "[^\n]+" lines "${out}")
    list(LENGTH lines count)
    set(want
      "image done loads+draws+changes+responds - path ${WORK}/.hidden.a78"
      "image done loads+draws+changes+responds - path ${WORK}/a.a78"
      "image refused - invalid-image path ${WORK}/b.a78"
      "image refused - invalid-image path ${WORK}/notes.txt"
      "image done loads+draws+changes+responds - path ${WORK}/sub/c.a78"
      "image skipped - archive path ${WORK}/titles.zip"
      "sweep: 6 files: 3 done, 0 fail, 2 refused, 1 skipped")
    if(count LESS 7)
      message(FATAL_ERROR "sweep directory: expected at least 7 lines, got ${count}\n${out}${err}")
    endif()
    list(SUBLIST lines 0 7 got)
    if(NOT rc STREQUAL "77" OR NOT err STREQUAL "" OR NOT got STREQUAL want)
      message(FATAL_ERROR "sweep directory: expected exit 77 and\n${want}\ngot exit ${rc}\n${got}\n${err}")
    endif()
    if(count LESS 10)
      message(FATAL_ERROR "sweep directory: expected at least 10 lines, got ${count}\n${out}${err}")
    endif()
    list(SUBLIST lines 7 3 tail)
    set(want_tail
      "sweep: rungs loads=3 draws=3 changes=3 sound=0 responds=3"
      "sweep: reason archive: 1"
      "sweep: reason invalid-image: 2")
    if(NOT tail STREQUAL want_tail)
      message(FATAL_ERROR "sweep directory: expected summary tail\n${want_tail}\ngot\n${tail}\n${err}")
    endif()
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}-empty"
      OUTPUT_VARIABLE empty_out ERROR_VARIABLE empty_err RESULT_VARIABLE empty_rc)
    if(NOT empty_rc STREQUAL "0" OR NOT empty_err STREQUAL "" OR
        NOT empty_out MATCHES "sweep: 0 files: 0 done, 0 fail, 0 refused, 0 skipped\n" OR
        NOT empty_out MATCHES "sweep: rungs loads=0 draws=0 changes=0 sound=0 responds=0\n")
      message(FATAL_ERROR "sweep directory: expected an empty summary and exit 0, got exit ${empty_rc}\n${empty_out}${empty_err}")
    endif()
    # On POSIX a name may end in a backslash, an ordinary byte rather than a
    # separator, so the walk and the per-image path must still join with '/'.
    # Windows cannot create such a name, so this sub-check is skipped there.
    if(NOT CMAKE_HOST_WIN32)
      # CMake's file() commands normalise a trailing '\\' away, so create and
      # remove the directory through execute_process, which keeps the literal
      # name byte. The printer escapes the '\\' in the path as '\\\\' on the
      # image line, so the expected display carries two backslashes.
      execute_process(COMMAND rm -rf "${WORK}-backslash")
      set(bs_dir "${WORK}-backslash/back\\")
      execute_process(COMMAND mkdir -p "${bs_dir}" RESULT_VARIABLE bs_mkdir)
      execute_process(COMMAND ${CMAKE_COMMAND} -E copy
        "${BUILT}/simple/simple.bas.a78" "${bs_dir}/x.a78" RESULT_VARIABLE bs_copy)
      if(NOT bs_mkdir STREQUAL "0" OR NOT bs_copy STREQUAL "0")
        message(FATAL_ERROR "sweep directory: cannot create the backslash-suffixed "
          "fixture: mkdir ${bs_mkdir}, copy ${bs_copy}")
      endif()
      execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}-backslash"
        OUTPUT_VARIABLE bs_out ERROR_VARIABLE bs_err RESULT_VARIABLE bs_rc)
      set(bs_want "image done loads+draws+changes+responds - path ${WORK}-backslash/back\\\\/x.a78\n")
      string(FIND "${bs_out}" "${bs_want}" bs_at)
      if(NOT bs_rc STREQUAL "0" OR NOT bs_err STREQUAL "" OR bs_at EQUAL -1 OR
          NOT bs_out MATCHES "sweep: 1 files: 1 done, 0 fail, 0 refused, 0 skipped\n")
        message(FATAL_ERROR "sweep directory: expected one done image under a "
          "backslash-suffixed directory and exit 0, got exit ${bs_rc}\n${bs_out}${bs_err}")
      endif()
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.exit")
    # Fault prevented: a directory's status is a pass when an image failed or
    # was refused, or a refusal when every image passed.
    file(REMOVE_RECURSE "${WORK}-refused" "${WORK}-done" "${WORK}-empty")
    file(MAKE_DIRECTORY "${WORK}-refused" "${WORK}-done" "${WORK}-empty")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}-refused/a.a78")
    file(COPY_FILE "${PROBE}/bad-magic-1000" "${WORK}-refused/b.a78")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}-done/a.a78")
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}-refused"
      OUTPUT_QUIET ERROR_VARIABLE refused_err RESULT_VARIABLE refused_rc)
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}-done"
      OUTPUT_QUIET ERROR_VARIABLE done_err RESULT_VARIABLE done_rc)
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}-empty"
      OUTPUT_QUIET ERROR_VARIABLE empty_err RESULT_VARIABLE empty_rc)
    if(NOT refused_rc STREQUAL "77" OR NOT done_rc STREQUAL "0" OR NOT empty_rc STREQUAL "0")
      message(FATAL_ERROR "sweep exit: expected 77, 0 and 0, got ${refused_rc}, ${done_rc} and ${empty_rc}\n${refused_err}${done_err}${empty_err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.skips")
    # Fault prevented: a link is followed, a FIFO or device is opened, an
    # unreadable file is counted as a pass, or an unreadable directory stops
    # the run. Windows cannot make these entries, so the check passes there
    # with a status line.
    if(CMAKE_HOST_WIN32)
      message(STATUS "runner.sweep.skips: skipped on this host")
      return()
    endif()
    file(REMOVE_RECURSE "${WORK}")
    file(MAKE_DIRECTORY "${WORK}" "${WORK}/locked-dir")
    file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/target.a78")
    file(CREATE_LINK "${WORK}/target.a78" "${WORK}/alias.a78" SYMBOLIC RESULT link_rc)
    if(NOT link_rc STREQUAL "0")
      message(FATAL_ERROR "sweep skips: cannot create a symbolic link: ${link_rc}")
    endif()
    execute_process(COMMAND mkfifo "${WORK}/pipe"
      OUTPUT_VARIABLE fifo_out ERROR_VARIABLE fifo_err RESULT_VARIABLE fifo_rc)
    if(NOT fifo_rc STREQUAL "0")
      message(FATAL_ERROR "sweep skips: cannot create a FIFO: ${fifo_rc}\n${fifo_out}${fifo_err}")
    endif()
    file(WRITE "${WORK}/notes.txt" "not an image\n")
    file(WRITE "${WORK}/locked.a78" "locked file\n")
    file(CHMOD "${WORK}/locked.a78" PERMISSIONS OWNER_WRITE)
    file(CHMOD "${WORK}/locked-dir" PERMISSIONS OWNER_WRITE)
    if(IS_READABLE "${WORK}/locked.a78")
      set(locked_readable TRUE)
    else()
      set(locked_readable FALSE)
    endif()
    execute_process(COMMAND ${EMULATOR} "${RUN}" --sweep "${WORK}"
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    # file(CHMOD) refuses a write-only file, so restore through chmod itself.
    execute_process(COMMAND chmod 700 "${WORK}/locked-dir")
    execute_process(COMMAND chmod 600 "${WORK}/locked.a78")
    if(NOT out MATCHES "image skipped - link path [^\n]*alias[.]a78\n" OR
        NOT out MATCHES "image skipped - not-a-file path [^\n]*pipe\n")
      message(FATAL_ERROR "sweep skips: expected a link and a non-regular skip\n${out}${err}")
    endif()
    if(locked_readable)
      if(NOT rc STREQUAL "77")
        message(FATAL_ERROR "sweep skips: expected exit 77 on a host that reads the locked file, got ${rc}\n${out}${err}")
      endif()
    else()
      if(NOT rc STREQUAL "1" OR
          NOT out MATCHES "image fail - unreadable path [^\n]*locked[.]a78\n" OR
          NOT out MATCHES "sweep: 1 directories unread\n")
        message(FATAL_ERROR "sweep skips: expected fail unreadable, one unread directory and exit 1, got ${rc}\n${out}${err}")
      endif()
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.interrupt")
    # Fault prevented: SIGINT between images is treated as a failure, or the
    # run never prints the summary it has so far. Waiting for the first judged
    # image and holding 256 copies keeps the signal window open on a fast host
    # and on the emulated be32 lane. Windows forwards no such signal, so the
    # check passes there with a status line.
    if(CMAKE_HOST_WIN32)
      message(STATUS "runner.sweep.interrupt: skipped on this host")
      return()
    endif()
    file(REMOVE_RECURSE "${WORK}" "${WORK}.out" "${WORK}.err")
    file(MAKE_DIRECTORY "${WORK}")
    file(COPY_FILE "${PROBE}/bad-magic-1000" "${WORK}/a-bad.a78")
    foreach(i RANGE 0 255)
      file(COPY_FILE "${BUILT}/simple/simple.bas.a78" "${WORK}/b-${i}.a78")
    endforeach()
    set(out_file "${WORK}.out")
    set(err_file "${WORK}.err")
    # A background subshell watches for the first judged image and signals the
    # main shell's PID; exec then makes that PID the runner, which keeps the
    # default SIGINT disposition a foreground process has (POSIX sh ignores
    # SIGINT in a plain background job).
    set(script "out=$1; err=$2; shift 2; ( i=0; while [ \"$i\" -lt 300 ]; do if grep -q '^image ' \"$out\" 2>/dev/null; then break; fi; sleep 0.1; i=$((i+1)); done; kill -INT $$ 2>/dev/null ) >/dev/null 2>&1 & exec \"$@\" > \"$out\" 2>\"$err\"")
    execute_process(COMMAND sh -c "${script}" sh "${out_file}" "${err_file}"
      ${EMULATOR} "${RUN}" --sweep "${WORK}"
      OUTPUT_QUIET ERROR_VARIABLE script_err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "0")
      message(FATAL_ERROR "sweep interrupt: expected exit 0 after SIGINT, got ${rc}\n${script_err}")
    endif()
    file(READ "${out_file}" out)
    if(NOT out MATCHES "sweep: [0-9]+ files: [0-9]+ done, [0-9]+ fail, [0-9]+ refused, [0-9]+ skipped\n")
      message(FATAL_ERROR "sweep interrupt: expected a summary line after SIGINT\n${out}${script_err}")
    endif()
    string(REGEX MATCH "sweep: [0-9]+ files: [0-9]+ done, [0-9]+ fail, ([0-9]+) refused, [0-9]+ skipped" row "${out}")
    if(CMAKE_MATCH_1 LESS 1)
      message(FATAL_ERROR "sweep interrupt: expected at least one refusal before the stop\n${out}${script_err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.bounds")
    # Fault prevented: a jammed or hostile collection hangs, grows memory
    # without bound, leaks the run's buffers, or lets the entry list cross a
    # cap. The program writes its own fixtures and checks the counters.
    file(MAKE_DIRECTORY "${WORK}")
    execute_process(COMMAND ${EMULATOR} "${TEST}" "${WORK}"
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "0")
      message(FATAL_ERROR "sweep bounds: exit ${rc}\n${out}${err}")
    endif()
    return()
  endif()
  if(CASE STREQUAL "runner.sweep.help")
    # Fault prevented: --help drops the --sweep synopsis line or one of its
    # two option rows, so the command is undocumented.
    execute_process(COMMAND ${EMULATOR} "${RUN}" --help
      OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    if(NOT rc STREQUAL "0" OR NOT err STREQUAL "" OR
        NOT out MATCHES "muhtari-run --sweep PATH \\[--share\\]" OR
        NOT out MATCHES "\n  --sweep PATH +judge one image or a directory on the fixed ladder\n" OR
        NOT out MATCHES "\n  --share +print the summary only, with no path, file name or hash\n")
      message(FATAL_ERROR "sweep help: expected the synopsis line and both option rows\n${out}${err}")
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
  set(sweep_probe_dir ${CMAKE_BINARY_DIR}/runner-probe)
  set(sweep_work ${PROJECT_BINARY_DIR}/tests/sweep)

  muhtari_add_test(NAME runner.sweep.single
    COMMAND ${sweep_check} -DCASE=runner.sweep.single -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 10)
  set_tests_properties(runner.sweep.single PROPERTIES
    WORKING_DIRECTORY ${MUHTARI_BUILT_DIR}/simple
    FIXTURES_REQUIRED built_simple)

  muhtari_add_test(NAME runner.sweep.directory
    COMMAND ${sweep_check} -DCASE=runner.sweep.directory -DBUILT=${MUHTARI_BUILT_DIR}
      -DPROBE=${sweep_probe_dir} -DWORK=${sweep_work}/directory
      -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 30)
  set_tests_properties(runner.sweep.directory PROPERTIES
    FIXTURES_REQUIRED "built_simple;probe_images")

  muhtari_add_test(NAME runner.sweep.determinism
    COMMAND ${sweep_check} -DCASE=runner.sweep.determinism -DDIAG=${PROJECT_SOURCE_DIR}/tests/diag
      -DWORK=${sweep_work}/determinism -DOUT=${PROJECT_BINARY_DIR}
      -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 30)

  muhtari_add_test(NAME runner.sweep.exit
    COMMAND ${sweep_check} -DCASE=runner.sweep.exit -DBUILT=${MUHTARI_BUILT_DIR}
      -DPROBE=${sweep_probe_dir} -DWORK=${sweep_work}/exit
      -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 30)
  set_tests_properties(runner.sweep.exit PROPERTIES
    FIXTURES_REQUIRED "built_simple;probe_images")

  muhtari_add_test(NAME runner.sweep.skips
    COMMAND ${sweep_check} -DCASE=runner.sweep.skips -DBUILT=${MUHTARI_BUILT_DIR}
      -DWORK=${sweep_work}/skips -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 30)
  set_tests_properties(runner.sweep.skips PROPERTIES FIXTURES_REQUIRED built_simple)

  muhtari_add_test(NAME runner.sweep.interrupt
    COMMAND ${sweep_check} -DCASE=runner.sweep.interrupt -DBUILT=${MUHTARI_BUILT_DIR}
      -DPROBE=${sweep_probe_dir} -DWORK=${sweep_work}/interrupt
      -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 60)
  set_tests_properties(runner.sweep.interrupt PROPERTIES
    FIXTURES_REQUIRED "built_simple;probe_images")

  add_executable(muhtari-test-sweep
    ${CMAKE_CURRENT_LIST_DIR}/test_sweep.c
    ${PROJECT_SOURCE_DIR}/runner/sweep.c
    ${PROJECT_SOURCE_DIR}/runner/ladder.c
    ${PROJECT_SOURCE_DIR}/runner/path.c
    ${PROJECT_SOURCE_DIR}/runner/stop.c)
  target_include_directories(muhtari-test-sweep PRIVATE
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/runner)
  target_link_libraries(muhtari-test-sweep PRIVATE muhtari::muhtari muhtari_host)
  target_compile_definitions(muhtari-test-sweep PRIVATE
    _POSIX_C_SOURCE=200809L _XOPEN_SOURCE=700
    MUHTARI_TRACE_LOOP=0 MUHTARI__SWEEP_MEM_CONTROL=1
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  set_target_properties(muhtari-test-sweep PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-sweep)
  muhtari_add_test(NAME runner.sweep.bounds
    COMMAND ${CMAKE_COMMAND} -DCASE=runner.sweep.bounds -DTEST=$<TARGET_FILE:muhtari-test-sweep>
      "-DEMULATOR=${sweep_emulator}" -DWORK=${PROJECT_BINARY_DIR}/tests/sweep-bounds
      -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 60)

  muhtari_add_test(NAME runner.sweep.refused
    COMMAND ${sweep_check} -DCASE=runner.sweep.refused -DDIR=${sweep_probe_dir}
      -DOUT=${sweep_work}/refused -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 10)
  set_tests_properties(runner.sweep.refused PROPERTIES FIXTURES_REQUIRED probe_images)

  muhtari_add_test(NAME runner.sweep.privacy
    COMMAND ${sweep_check} -DCASE=runner.sweep.privacy -DBUILT=${MUHTARI_BUILT_DIR}
      -DWORK=${sweep_work}/privacy -P ${CMAKE_CURRENT_LIST_FILE}
    LABELS runner portable TIMEOUT 10)
  set_tests_properties(runner.sweep.privacy PROPERTIES FIXTURES_REQUIRED built_simple)

  # The comparison's sweep self test: two summary files one byte apart, so a
  # lane whose summary differs fails by lane file and content.
  set(sweep_hashes ${PROJECT_BINARY_DIR}/tests/sweep-hashes)
  file(MAKE_DIRECTORY ${sweep_hashes})
  file(WRITE "${sweep_hashes}/a.txt" "sweep: 1 files: 1 done, 0 fail, 0 refused, 0 skipped\n")
  file(WRITE "${sweep_hashes}/b.txt" "sweep: 1 files: 2 done, 0 fail, 0 refused, 0 skipped\n")
  set(sweep_compare ${CMAKE_COMMAND} -DMODE=compare "-DFILES=${sweep_hashes}/a.txt" -DCOUNT=1
    "-DSWEEP_FILES=${sweep_hashes}/a.txt\\;${sweep_hashes}/b.txt"
    -P ${PROJECT_SOURCE_DIR}/tests/cmake/hashes.cmake)
  string(REPLACE ";" "$<SEMICOLON>" sweep_compare "${sweep_compare}")
  muhtari_add_test(NAME runner.hashes_compare.sweep.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${sweep_compare}" -DCODE=1
      "-DREGEX=b[.]txt[^/]*sweep[^/]*summary differs"
      -P ${PROJECT_SOURCE_DIR}/tests/cmake/expect_fail.cmake
    LABELS runner TIMEOUT 10)

  foreach(case IN ITEMS missing usage escape help)
    muhtari_add_test(NAME runner.sweep.${case}
      COMMAND ${sweep_check} -DCASE=runner.sweep.${case} -DDIR=${sweep_probe_dir}
        -DOUT=${sweep_work}/${case} -P ${CMAKE_CURRENT_LIST_FILE}
      LABELS runner portable TIMEOUT 10)
  endforeach()
endif()
