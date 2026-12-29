# The libretro core: its vendored header, its .info claims, and the core
# called in-process as a frontend calls it.
if(LIBRETRO_RETAIL_RUN OR LIBRETRO_EXPANSION_RUN)
  function(retail_command)
    execute_process(COMMAND ${EMULATOR} ${ARGV} RESULT_VARIABLE rc
      OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT ${HOST_TIMEOUT})
    if(NOT rc STREQUAL "0")
      message(FATAL_ERROR "retail host command ${ARGV}: ${rc}\n${out}\n${err}")
    endif()
    message("${out}")
  endfunction()
  if(LIBRETRO_EXPANSION_RUN)
    retail_command("${RESOLVER}" --expansion)
    return()
  endif()
  file(MAKE_DIRECTORY "${OUT}")
  file(MAKE_DIRECTORY "${OUT}/hsc")
  retail_command("${RESOLVER}" --hsc-dir "${OUT}/hsc" ${CARTS})
  retail_command("${RESOLVER}" --pair "${ROOT}/tests/diag/activision.a78" "${MODULE}" "${OUT}")
  foreach(extension IN ITEMS a78 bin)
    foreach(layout IN ITEMS om am)
      set(image "${OUT}/activision.${layout}.${extension}")
      # Numeric expectations remain owned by the existing diagnostic harness.
      retail_command("${DRIVER}" "${image}" "${EXPECTED}")
      retail_command("${DRIVER}" --libretro "${MODULE}" "${image}" "${EXPECTED}")
      execute_process(COMMAND ${EMULATOR} "${RUNNER}" --probe "${image}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE probe ERROR_VARIABLE err TIMEOUT 10)
      if(NOT rc STREQUAL "0" OR NOT probe MATCHES "\nsource hash\nboard activision\n" OR
          (layout STREQUAL "am" AND NOT probe MATCHES "\nflag activision_half_swapped\n") OR
          (layout STREQUAL "om" AND probe MATCHES "activision_half_swapped"))
        message(FATAL_ERROR "identified Activision input misreported: ${rc}\n${probe}${err}")
      endif()
      foreach(suffix IN ITEMS "" "_headerless")
        if(suffix STREQUAL "" OR extension STREQUAL "bin")
          set(hashed "${image}")
        else()
          set(hashed "${OUT}/activision.${layout}.bin")
        endif()
        foreach(alg IN ITEMS SHA1 SHA256 MD5)
          file(${alg} "${hashed}" digest)
          string(TOLOWER "${alg}${suffix}" key)
          if(NOT probe MATCHES "(^|\n)${key} ${digest}\n")
            message(FATAL_ERROR "raw ${key} identity changed for ${image}")
          endif()
        endforeach()
      endforeach()
      execute_process(COMMAND ${EMULATOR} "${RUNNER}" --frames 600 --hash-frame 600
        --hash-audio --diagnostic "${image}" RESULT_VARIABLE rc
        OUTPUT_VARIABLE run ERROR_VARIABLE err TIMEOUT 90)
      string(REGEX MATCH "diagnostic [0-9a-f]+\n" report "${run}")
      if(NOT rc STREQUAL "0" OR NOT run MATCHES "^frame 600 sha256 [0-9a-f]+\n" OR
          NOT run MATCHES "\naudio_transitions_sha256 [0-9a-f]+\n" OR
          NOT run MATCHES "\naudio_pcm_sha256 [0-9a-f]+\n" OR report STREQUAL "")
        message(FATAL_ERROR "missing frame/raw/PCM/mailbox observation: ${rc}\n${run}${err}")
      endif()
      if(NOT DEFINED reference)
        set(reference "${run}")
      elseif(NOT run STREQUAL reference)
        message(FATAL_ERROR "AM/OM runner mailbox/frame/raw/PCM observations differ")
      endif()
      file(CONFIGURE OUTPUT "${OUT}/report.txt" CONTENT "${report}" @ONLY NEWLINE_STYLE UNIX)
      retail_command("${DRIVER}" --mailbox "${OUT}/report.txt" activision "${EXPECTED}")
    endforeach()
  endforeach()
  # The same real numeric parser must reject a report shortened by one byte.
  string(LENGTH "${report}" length)
  math(EXPR short_length "${length} - 1")
  string(SUBSTRING "${report}" 0 ${short_length} short)
  file(WRITE "${OUT}/truncated-report.txt" "${short}")
  execute_process(COMMAND ${EMULATOR} "${DRIVER}" --mailbox "${OUT}/truncated-report.txt"
    activision "${EXPECTED}" RESULT_VARIABLE rc TIMEOUT 10)
  if(NOT rc STREQUAL "1")
    message(FATAL_ERROR "truncated identified Activision report was accepted: ${rc}")
  endif()
  message("Identified AM/OM: library, actual runner and loaded testdb module agree; raw identities remain distinct")
  return()
endif()
set(libretro_scripts ${CMAKE_CURRENT_LIST_DIR}/../cmake)


muhtari_add_test(NAME libretro.vendored
  COMMAND ${CMAKE_COMMAND} -P ${libretro_scripts}/vendored.cmake
  LABELS libretro TIMEOUT 10)

# The qualification of a core from libretro's compilers (foreign_core.cmake)
# has no row of its own: it needs what their images build, so the nightly runs
# it. Its refusals run here over dummy files.
set(libretro_foreign ${PROJECT_BINARY_DIR}/tests/foreign-core)
foreach(tree IN ITEMS ci interrupted)
  file(WRITE ${libretro_foreign}/${tree}/libretro/muhtari_libretro.so "ci\n")
  file(WRITE ${libretro_foreign}/${tree}/libretro/muhtari_libretro_rgb565.so "rgb565\n")
endforeach()
file(WRITE ${libretro_foreign}/interrupted/foreign-hashes/ci-core "ci\n")
foreach(file IN ITEMS libretro/muhtari_libretro.so runner/muhtari-run tests/muhtari-test-diag
    tests/muhtari-test-state tests/muhtari-test-ym2151)
  file(WRITE ${libretro_foreign}/ci/${file} "ci\n")
  file(WRITE ${libretro_foreign}/same/${file} "ci\n")
  # The last program checked is the one left as the ci build made it.
  set(content "foreign\n")
  if(file STREQUAL "tests/muhtari-test-ym2151")
    set(content "ci\n")
  endif()
  file(WRITE ${libretro_foreign}/same-program/${file} "${content}")
  if(NOT file STREQUAL "tests/muhtari-test-state")
    file(WRITE ${libretro_foreign}/missing/${file} "foreign\n")
  endif()
endforeach()
# A ctest output in which one host case of the inventory failed.
file(STRINGS ${PROJECT_SOURCE_DIR}/tests/inventory/ci.txt libretro_rows REGEX "^libretro[.]host[.]")
set(libretro_log "")
foreach(row IN LISTS libretro_rows)
  string(REGEX REPLACE "\t.*" "" name "${row}")
  if(name STREQUAL "libretro.host.xrgb8888")
    string(APPEND libretro_log "1/2 Test #1: ${name} .........***Failed    0.01 sec\n")
  else()
    string(APPEND libretro_log "2/2 Test #2: ${name} .........   Passed    0.01 sec\n")
  endif()
endforeach()
file(WRITE ${libretro_foreign}/cases.log "${libretro_log}")
foreach(case IN ITEMS
    "missing|-DCI=${libretro_foreign}/ci|-DFOREIGN=${libretro_foreign}/missing"
    "same_core|-DCI=${libretro_foreign}/ci|-DFOREIGN=${libretro_foreign}/same"
    "same_program|-DCI=${libretro_foreign}/ci|-DFOREIGN=${libretro_foreign}/same-program"
    "interrupted|-DCI=${libretro_foreign}/interrupted|-DFOREIGN=${libretro_foreign}/same"
    "cases|-DCASE_LOG=${libretro_foreign}/cases.log")
  string(REPLACE "|" ";" case "${case}")
  list(POP_FRONT case name)
  if(name STREQUAL "missing")
    set(regex "foreign_core: missing tests/muhtari-test-state")
  elseif(name STREQUAL "same_core")
    set(regex "foreign_core: the foreign core equals the CI core")
  elseif(name STREQUAL "same_program")
    set(regex "foreign_core: the foreign tests/muhtari-test-ym2151 equals the CI tree's")
  elseif(name STREQUAL "interrupted")
    set(regex "foreign_core: an interrupted run left another core in place")
  else()
    set(regex "foreign_core: libretro[.]host[.]xrgb8888 did not pass")
  endif()
  set(libretro_cmd ${CMAKE_COMMAND} ${case} -P ${CMAKE_CURRENT_LIST_DIR}/foreign_core.cmake)
  string(REPLACE ";" "$<SEMICOLON>" libretro_cmd "${libretro_cmd}")
  muhtari_add_test(NAME libretro.foreign_core.${name}.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${libretro_cmd}" -DCODE=1 "-DREGEX=${regex}"
      -P ${libretro_scripts}/expect_fail.cmake
    LABELS libretro TIMEOUT 10)
endforeach()

# The rest needs the built core.
if(TARGET muhtari_libretro)
  if(NOT EMSCRIPTEN)
    add_executable(muhtari-test-libretro-observe
      ${CMAKE_CURRENT_LIST_DIR}/observe.c
      ${PROJECT_SOURCE_DIR}/libretro/libretro.c
      ${PROJECT_SOURCE_DIR}/runner/sha256.c)
    target_include_directories(muhtari-test-libretro-observe PRIVATE
      ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/libretro
      ${PROJECT_SOURCE_DIR}/runner ${PROJECT_SOURCE_DIR}/host
      ${PROJECT_BINARY_DIR}/generated)
    file(READ "${PROJECT_BINARY_DIR}/libretro/muhtari-source-id.txt" MUHTARI_CORE_SOURCE_ID)
    string(STRIP "${MUHTARI_CORE_SOURCE_ID}" MUHTARI_CORE_SOURCE_ID)
    target_compile_definitions(muhtari-test-libretro-observe PRIVATE
      "MUHTARI_CORE_SOURCE_ID=\"${MUHTARI_CORE_SOURCE_ID}\""
      "MUHTARI_NATIVE_COMPILER_ID=\"${CMAKE_C_COMPILER_ID}\""
      "MUHTARI_NATIVE_COMPILER_VERSION=\"${CMAKE_C_COMPILER_VERSION}\""
      $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    target_link_libraries(muhtari-test-libretro-observe PRIVATE muhtari::muhtari muhtari_host)
    set_target_properties(muhtari-test-libretro-observe PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
    muhtari_warnings(muhtari-test-libretro-observe)
    set(observer_output_dir ${PROJECT_BINARY_DIR}/tests/emscripten)
    file(MAKE_DIRECTORY ${observer_output_dir})
    muhtari_add_test(NAME libretro.observe
      COMMAND muhtari-test-libretro-observe --fixture
        ${PROJECT_BINARY_DIR}/tests/input-carts/input.a78 --output ${observer_output_dir}/native.json
      LABELS libretro portable TIMEOUT 30)
    set_tests_properties(libretro.observe PROPERTIES FIXTURES_REQUIRED input_carts)
    muhtari_add_test(NAME libretro.observe.souper
      COMMAND ${CMAKE_COMMAND}
        "-DOBSERVER=$<TARGET_FILE:muhtari-test-libretro-observe>"
        "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
        "-DFIXTURE=${PROJECT_BINARY_DIR}/tests/diag/souper/souper.a78"
        "-DOUT=${observer_output_dir}"
        "-DSOURCE_ID_FILE=${PROJECT_BINARY_DIR}/libretro/muhtari-source-id.txt"
        -P ${PROJECT_SOURCE_DIR}/tests/libretro/souper_observe.cmake
      LABELS libretro portable TIMEOUT 30)
    set_tests_properties(libretro.observe.souper PROPERTIES FIXTURES_REQUIRED souper_pattern)
    # execute_process runs outside CTest, so carry the slow-lane timeout scale
    # through to the observer child as well.
    math(EXPR ym_observer_timeout "25 * ${MUHTARI_TIMEOUT_SCALE}")
    muhtari_add_test(NAME libretro.observe.ym
      COMMAND ${CMAKE_COMMAND}
        "-DOBSERVER=$<TARGET_FILE:muhtari-test-libretro-observe>"
        "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
        "-DFIXTURE_DIR=${PROJECT_BINARY_DIR}/tests/ym2151"
        "-DOUT=${observer_output_dir}"
        "-DOBSERVER_TIMEOUT=${ym_observer_timeout}"
        -P ${PROJECT_SOURCE_DIR}/tests/libretro/ym_observe.cmake
      LABELS libretro portable TIMEOUT 30)
    set_tests_properties(libretro.observe.ym PROPERTIES FIXTURES_REQUIRED ym_carts)
    muhtari_add_test(NAME libretro.observe.ym.controls
      COMMAND muhtari-test-libretro-observe --ym-self-test
      LABELS libretro portable TIMEOUT 2)
    muhtari_add_test(NAME libretro.observe.controls
      COMMAND muhtari-test-libretro-observe --self-test
      LABELS libretro portable TIMEOUT 2)
  endif()
  # Fault prevented: unusable BIOS candidates hiding the next file, or
  # allocation/I/O/path failures being mistaken for missing firmware.
  add_executable(muhtari-test-libretro-bios ${CMAKE_CURRENT_LIST_DIR}/bios.c
    ${PROJECT_SOURCE_DIR}/tests/cart/images.c ${PROJECT_SOURCE_DIR}/runner/sha256.c)
  target_include_directories(muhtari-test-libretro-bios PRIVATE ${PROJECT_SOURCE_DIR}/libretro
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/runner ${PROJECT_BINARY_DIR}/generated)
  target_compile_definitions(muhtari-test-libretro-bios PRIVATE
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  target_link_libraries(muhtari-test-libretro-bios PRIVATE muhtari::muhtari muhtari_host)
  set_target_properties(muhtari-test-libretro-bios PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-libretro-bios)
  muhtari_add_test(NAME libretro.bios_failures COMMAND muhtari-test-libretro-bios
    LABELS libretro portable TIMEOUT 10)

  add_executable(muhtari-test-libretro-host ${CMAKE_CURRENT_LIST_DIR}/host.c
    ${PROJECT_SOURCE_DIR}/tests/cart/images.c
    ${PROJECT_SOURCE_DIR}/runner/sha256.c)
  target_include_directories(muhtari-test-libretro-host PRIVATE ${PROJECT_SOURCE_DIR}/libretro
    ${PROJECT_SOURCE_DIR}/runner)
  target_link_libraries(muhtari-test-libretro-host PRIVATE
    muhtari::muhtari muhtari_host ${CMAKE_DL_LIBS})
  # MSVC deprecates ISO C's fopen for its _s forms.
  target_compile_definitions(muhtari-test-libretro-host PRIVATE
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  set_target_properties(muhtari-test-libretro-host PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-libretro-host)
  # Final save storage must be visible before the first emulated frame.
  muhtari_add_test(NAME libretro.host.battery
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> battery
    LABELS libretro portable TIMEOUT 5)
  muhtari_add_test(NAME libretro.host.battery_order
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> battery_order
    LABELS libretro portable TIMEOUT 5)
  # Fault prevented: a loaded module save that differs from the library's
  # canonical bytes, loses continuation state, or leaves stale state after load.
  muhtari_add_test(NAME libretro.host.state
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> state
      ${PROJECT_SOURCE_DIR}/tests/diag/battery.a78
      ${PROJECT_SOURCE_DIR}/tests/diag/linear16.a78
    LABELS libretro portable TIMEOUT 10)
  # A lost cartridge RAM mapping or an incomplete state restore breaks the visible reset.
  muhtari_add_test(NAME libretro.host.practice_reset
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> practice_reset
      ${PROJECT_BINARY_DIR}/built/supergame-motion/supergame-motion.a78
      ${PROJECT_SOURCE_DIR}/tests/diag/linear16.a78
    LABELS libretro portable TIMEOUT 5)
  set_tests_properties(libretro.host.practice_reset PROPERTIES FIXTURES_REQUIRED built_supergame_motion)
  # Fault prevented: the core RetroArch loads shows a frame, timing or
  # geometry other than the library's, or needs content to start.
  muhtari_add_test(NAME libretro.host.xrgb8888
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> xrgb8888
    LABELS libretro portable TIMEOUT 30)
  muhtari_add_test(NAME libretro.host.rgb565
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro_rgb565> rgb565
    LABELS libretro portable TIMEOUT 30)
  # Fault prevented: a RetroPad press that never reaches the register the
  # cartridge reads, or content the core cannot load from memory.
  set(libretro_input_cart ${PROJECT_BINARY_DIR}/tests/input-carts/input.a78)
  muhtari_add_test(NAME libretro.host.input
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> input ${libretro_input_cart}
    LABELS libretro portable TIMEOUT 5)
  # Provisional: ceil(2 x 2.1913 s), 12 complete AppleClang21 ASan/UBSan
  # runs in batches of four; native Linux arm64 0.90 s, run 40152879574.
  # The Linux 1 s / sanitizer 2 s timeouts are censored, not measurements.
  set_tests_properties(libretro.host.input PROPERTIES FIXTURES_REQUIRED input_carts)
  # Runs the generated XM/YM diagnostic through the actual built module and
  # compares its duplicated mono callbacks with independent public PCM.
  set(libretro_ym_fixture_dir ${PROJECT_BINARY_DIR}/tests/ym2151)
  muhtari_add_test(NAME libretro.host.ym
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> ym
      ${libretro_ym_fixture_dir}/ym2151.a78
    LABELS audio libretro portable TIMEOUT 30)
  set_tests_properties(libretro.host.ym PROPERTIES FIXTURES_REQUIRED ym_carts)
  muhtari_add_test(NAME libretro.host.pair
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> pair
      ${libretro_ym_fixture_dir}/ym2151.a78
    LABELS audio libretro portable TIMEOUT 5)
  set_tests_properties(libretro.host.pair PROPERTIES FIXTURES_REQUIRED ym_carts)
  # Fault prevented: a state RetroArch's rewind restores into a picture, sound
  # or machine other than the one it was saved from.
  muhtari_add_test(NAME libretro.host.state_rewind
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> state_rewind
      ${PROJECT_BINARY_DIR}/built/supergame-motion/supergame-motion.a78
      ${libretro_ym_fixture_dir}/ym2151.a78
    # Provisional: ceil(2 x 48.58 s), the slowest complete wall time seen, on a
    # macOS arm64 machine under outside load, where the case used 9.7 s of CPU
    # and also ran 37.07 s into an earlier 37 s bound. No hosted run is
    # measured: derive it again from the slowest one.
    LABELS libretro portable TIMEOUT 98)
  set_tests_properties(libretro.host.state_rewind PROPERTIES
    FIXTURES_REQUIRED "built_supergame_motion;ym_carts")
  # Fault prevented: a control, device, option or Restart that behaves
  # otherwise than the RetroPad layout and options docs/libretro.md lists.
  foreach(libretro_case IN ITEMS layout devices reset options)
    muhtari_add_test(NAME libretro.host.${libretro_case}
      COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> ${libretro_case}
        ${libretro_input_cart}
      LABELS libretro portable TIMEOUT 2)  # ceil(2 x 0.87 s), Windows x64 devices, slowest complete of 4 runs, runs 40414104123 and 40419374588; a 1 s deadline timed out at 1.09 s, run 40698007354
    set_tests_properties(libretro.host.${libretro_case} PROPERTIES FIXTURES_REQUIRED input_carts)
  endforeach()
  # Fault prevented: a BIOS file in the system directory that is ignored,
  # unlogged, or missing without a fast-boot fallback. The case writes the
  # file into its own directory under both names and removes it again.
  set(libretro_system ${PROJECT_BINARY_DIR}/tests/libretro-system)
  file(MAKE_DIRECTORY ${libretro_system})
  set(libretro_hsc_system ${PROJECT_BINARY_DIR}/tests/libretro-hsc-system)
  file(MAKE_DIRECTORY ${libretro_hsc_system})
  muhtari_add_test(NAME libretro.host.hsc_firmware
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> hsc_firmware ${libretro_hsc_system}
    LABELS libretro portable TIMEOUT 5)
  muhtari_add_test(NAME libretro.host.bios
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> bios
      ${MUHTARI_BUILT_DIR}/simple/simple.bas.a78 ${MUHTARI_BUILT_DIR}/openbios/openbios.bin
      ${libretro_system}
    LABELS libretro portable TIMEOUT 8)  # 2 x 3.53 s, macOS x64, slowest of 10 runs, run 39382016958
  set_tests_properties(libretro.host.bios PROPERTIES
    FIXTURES_REQUIRED "built_simple;built_openbios")
  # Fault prevented: an achievement map that points rcheevos at the wrong
  # bytes, a register, or a banked window.
  muhtari_add_test(NAME libretro.host.souper
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> memory_map
      ${libretro_input_cart} ${MUHTARI_BUILT_DIR}/doublebuffer/doublebuffer.bas.a78
      ${PROJECT_SOURCE_DIR}/tests/diag/sg144.a78
    LABELS libretro portable TIMEOUT 1)  # 2 x 0.08 s, Linux x64, slowest of 10 runs, run 39373524239
  set_tests_properties(libretro.host.souper PROPERTIES
    FIXTURES_REQUIRED "input_carts;built_doublebuffer")
  # Fault prevented: the runtime-loaded module maps the owned Souper diagnostic
  # to wrong CPU bytes or MARIA pixels, or omits a real video callback.
  set(libretro_souper_fixture ${PROJECT_BINARY_DIR}/tests/diag/souper/souper.a78)
  muhtari_add_test(NAME libretro.host.souper_trace
    COMMAND muhtari-test-libretro-host $<TARGET_FILE:muhtari_libretro> souper_trace
      ${libretro_souper_fixture}
    LABELS libretro portable TIMEOUT 10)
  set_tests_properties(libretro.host.souper_trace PROPERTIES FIXTURES_REQUIRED souper_pattern)

  muhtari_add_test(NAME libretro.host.audio
    COMMAND ${CMAKE_COMMAND} "-DHOST=$<TARGET_FILE:muhtari-test-libretro-host>"
      "-DMODULE=$<TARGET_FILE:muhtari_libretro>" "-DRUNNER=$<TARGET_FILE:muhtari-run>"
      "-DROM=${PROJECT_BINARY_DIR}/built/soundtest/soundtest.bas.a78"
      "-DOUT=${PROJECT_BINARY_DIR}/tests/libretro-audio" "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
      -P ${CMAKE_CURRENT_LIST_DIR}/audio.cmake
    LABELS audio libretro portable TIMEOUT 30)
  set_tests_properties(libretro.host.audio PROPERTIES FIXTURES_REQUIRED built_soundtest)

  # rcheevos' resolver over the core's real map (rcheevos v12.1.0, MIT,
  # fetched by pins.txt, never vendored or shipped). Its three files build
  # with warnings and sanitizers off, for this target only (rc_libretro.c
  # adds an offset to a null region pointer, which UBSan reports); the two
  # rhash functions rc_libretro.c calls are stubbed. libretro.c is compiled into the test with
  # MUHTARI_LIBRETRO_TEST, which adds the accessor to its instance.
  # Fault prevented: a map that RetroArch's achievements read wrongly: a
  # pointer off by a byte, a register with memory, more than rcheevos' 32
  # regions, or a hole that hides the RAM shadows or the fixed ROM.
  set(libretro_rc ${PROJECT_SOURCE_DIR}/build/pins/rcheevos)
  if(NOT EXISTS ${libretro_rc}/src/rc_libretro.c)
    message(FATAL_ERROR "libretro: libretro.rcheevos needs rcheevos in ${libretro_rc}; fetch it with\n"
      "  scripts/fetch-pin.sh rcheevos build/pins/rcheevos")
  endif()
  set(libretro_rc_stub ${PROJECT_BINARY_DIR}/tests/rc_hash_stub.c)
  file(WRITE ${libretro_rc_stub} "#include \"rc_hash_internal.h\"\n"
    "int rc_hash_iterator_error(const rc_hash_iterator_t* iterator, const char* message)\n"
    "{ (void)iterator; (void)message; return 0; }\n"
    "int rc_path_compare_extension(const char* path, const char* ext)\n"
    "{ (void)path; (void)ext; return 0; }\n")
  add_library(muhtari_test_rcheevos STATIC ${libretro_rc}/src/rc_libretro.c
    ${libretro_rc}/src/rcheevos/consoleinfo.c ${libretro_rc}/src/rc_compat.c ${libretro_rc_stub})
  target_include_directories(muhtari_test_rcheevos PRIVATE ${libretro_rc}/include
    ${libretro_rc}/src ${libretro_rc}/src/rhash ${PROJECT_SOURCE_DIR}/libretro)
  set_target_properties(muhtari_test_rcheevos PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
  target_compile_options(muhtari_test_rcheevos PRIVATE $<$<C_COMPILER_ID:MSVC>:/W0>
    $<$<NOT:$<C_COMPILER_ID:MSVC>>:-w -fno-sanitize=all>)
  add_executable(muhtari-test-rcheevos ${CMAKE_CURRENT_LIST_DIR}/rcheevos.c
    ${PROJECT_SOURCE_DIR}/tests/cart/images.c
    ${PROJECT_SOURCE_DIR}/libretro/libretro.c ${PROJECT_SOURCE_DIR}/runner/sha256.c
    ${PROJECT_SOURCE_DIR}/tests/cart/test_cartdb.c
    $<TARGET_OBJECTS:muhtari_objs> $<TARGET_OBJECTS:muhtari_cpu>)
  target_compile_definitions(muhtari-test-rcheevos PRIVATE MUHTARI_LIBRETRO_TEST
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  target_include_directories(muhtari-test-rcheevos PRIVATE ${PROJECT_SOURCE_DIR}/libretro
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/runner ${PROJECT_BINARY_DIR}/generated)
  target_include_directories(muhtari-test-rcheevos SYSTEM PRIVATE ${libretro_rc}/include
    ${libretro_rc}/src)
  target_link_libraries(muhtari-test-rcheevos PRIVATE muhtari_test_rcheevos muhtari_host
    muhtari::muhtari ${CMAKE_DL_LIBS})
  set_target_properties(muhtari-test-rcheevos PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-rcheevos)
  # Isolated synthetic tables never enter an installed module or package.
  add_library(muhtari_libretro_testdb MODULE ${PROJECT_SOURCE_DIR}/libretro/libretro.c
    ${PROJECT_SOURCE_DIR}/runner/sha256.c ${PROJECT_SOURCE_DIR}/tests/cart/test_cartdb.c
    $<TARGET_OBJECTS:muhtari_objs> $<TARGET_OBJECTS:muhtari_cpu>)
  target_compile_definitions(muhtari_libretro_testdb PRIVATE MUHTARI_LIBRETRO_TEST
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  target_include_directories(muhtari_libretro_testdb PRIVATE ${PROJECT_SOURCE_DIR}/libretro
    ${PROJECT_SOURCE_DIR}/runner ${PROJECT_SOURCE_DIR}/src ${PROJECT_BINARY_DIR}/generated)
  target_link_libraries(muhtari_libretro_testdb PRIVATE muhtari_host muhtari::muhtari)
  set_target_properties(muhtari_libretro_testdb PROPERTIES PREFIX "" C_VISIBILITY_PRESET hidden
    LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  if(APPLE)
    set_target_properties(muhtari_libretro_testdb PROPERTIES SUFFIX ".dylib")
  endif()
  muhtari_warnings(muhtari_libretro_testdb)
  # Same test-only observation seam in the second pixel format; never installed.
  add_library(muhtari_libretro_testdb565 MODULE ${PROJECT_SOURCE_DIR}/libretro/libretro.c
    ${PROJECT_SOURCE_DIR}/runner/sha256.c ${PROJECT_SOURCE_DIR}/tests/cart/test_cartdb.c
    $<TARGET_OBJECTS:muhtari_objs> $<TARGET_OBJECTS:muhtari_cpu>)
  target_compile_definitions(muhtari_libretro_testdb565 PRIVATE MUHTARI_LIBRETRO_TEST USE_RGB565
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  target_include_directories(muhtari_libretro_testdb565 PRIVATE ${PROJECT_SOURCE_DIR}/libretro
    ${PROJECT_SOURCE_DIR}/runner ${PROJECT_SOURCE_DIR}/src ${PROJECT_BINARY_DIR}/generated)
  target_link_libraries(muhtari_libretro_testdb565 PRIVATE muhtari_host muhtari::muhtari)
  set_target_properties(muhtari_libretro_testdb565 PROPERTIES PREFIX "" C_VISIBILITY_PRESET hidden
    LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  if(APPLE)
    set_target_properties(muhtari_libretro_testdb565 PROPERTIES SUFFIX ".dylib")
  endif()
  muhtari_warnings(muhtari_libretro_testdb565)

  add_executable(muhtari-test-diag-testdb ${PROJECT_SOURCE_DIR}/tests/diag/driver.c
    ${PROJECT_SOURCE_DIR}/tests/runner/png_read.c
    ${PROJECT_SOURCE_DIR}/runner/sha256.c
    ${PROJECT_SOURCE_DIR}/tests/cart/test_cartdb.c
    $<TARGET_OBJECTS:muhtari_objs> $<TARGET_OBJECTS:muhtari_cpu>)
  target_compile_definitions(muhtari-test-diag-testdb PRIVATE DIAG_LIBRETRO
    $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
  target_include_directories(muhtari-test-diag-testdb PRIVATE ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/libretro ${PROJECT_SOURCE_DIR}/src)
  target_link_libraries(muhtari-test-diag-testdb PRIVATE muhtari_host muhtari::muhtari
    ${CMAKE_DL_LIBS})
  set_target_properties(muhtari-test-diag-testdb PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-diag-testdb)
  set(libretro_retail ${PROJECT_BINARY_DIR}/tests/libretro-retail.cmake)
  math(EXPR libretro_host_timeout "90 * ${MUHTARI_TIMEOUT_SCALE}")
  file(GENERATE OUTPUT ${libretro_retail} CONTENT
"set(LIBRETRO_RETAIL_RUN TRUE)
set(ROOT [==[${PROJECT_SOURCE_DIR}]==])
set(OUT [==[${PROJECT_BINARY_DIR}/tests/libretro-retail]==])
set(RESOLVER [==[$<TARGET_FILE:muhtari-test-rcheevos>]==])
set(MODULE [==[$<TARGET_FILE:muhtari_libretro_testdb>]==])
set(DRIVER [==[$<TARGET_FILE:muhtari-test-diag-testdb>]==])
set(RUNNER [==[$<TARGET_FILE:muhtari-run-testdb>]==])
set(EXPECTED [==[${PROJECT_SOURCE_DIR}/tests/diag/expected.csv]==])
set(EMULATOR [==[${CMAKE_CROSSCOMPILING_EMULATOR}]==])
set(HOST_TIMEOUT ${libretro_host_timeout})
set(CARTS [==[${MUHTARI_BUILT_DIR}/simple/simple.bas.a78]==]
  [==[${MUHTARI_BUILT_DIR}/doublebuffer/doublebuffer.bas.a78]==]
  [==[${PROJECT_SOURCE_DIR}/tests/diag/activision.a78]==]
  [==[${PROJECT_SOURCE_DIR}/tests/diag/absolute.a78]==]
  [==[${PROJECT_SOURCE_DIR}/tests/diag/fractalus.a78]==])
include([==[${CMAKE_CURRENT_LIST_FILE}]==])
")
  muhtari_add_test(NAME libretro.rcheevos COMMAND ${CMAKE_COMMAND} -P ${libretro_retail}
    LABELS libretro portable TIMEOUT 120) # bounded 600-frame comparisons, as diag.retail
  set_tests_properties(libretro.rcheevos PROPERTIES
    FIXTURES_REQUIRED "built_simple;built_doublebuffer")
  # Faults: HALT/overlay storage claimed as fixed CPU memory, XM HSC exposed
  # while gated, wrong CPU-half offsets, or a hole hiding later fixed ROM.
  set(libretro_expansion ${PROJECT_BINARY_DIR}/tests/libretro-expansion.cmake)
  file(GENERATE OUTPUT ${libretro_expansion} CONTENT
"set(LIBRETRO_EXPANSION_RUN TRUE)
set(RESOLVER [==[$<TARGET_FILE:muhtari-test-rcheevos>]==])
set(EMULATOR [==[${CMAKE_CROSSCOMPILING_EMULATOR}]==])
set(HOST_TIMEOUT ${libretro_host_timeout})
include([==[${CMAKE_CURRENT_LIST_FILE}]==])
")
  muhtari_add_test(NAME libretro.rcheevos.expansion
    COMMAND ${CMAKE_COMMAND} -P ${libretro_expansion}
    LABELS libretro portable TIMEOUT 120)

  set(libretro_inventory ${PROJECT_SOURCE_DIR}/tests/inventory/${MUHTARI_INVENTORY}.txt)
  muhtari_add_test(NAME libretro.info_claims
    COMMAND ${CMAKE_COMMAND} -DINFO=${PROJECT_BINARY_DIR}/libretro/muhtari_libretro.info
      -DINVENTORY=${libretro_inventory} -P ${libretro_scripts}/info_claims.cmake
    LABELS libretro TIMEOUT 10)
  # Exercise the actual claim consumer with state support and with its backing
  # test row removed, so metadata cannot outlive its executable evidence.
  set(libretro_state_claim ${PROJECT_BINARY_DIR}/libretro/savestate_claim.info)
  file(WRITE ${libretro_state_claim} "savestate = \"true\"\nsavestate_features = \"basic\"\n")
  muhtari_add_test(NAME libretro.info_claims.savestate
    COMMAND ${CMAKE_COMMAND} -DINFO=${libretro_state_claim}
      -DINVENTORY=${libretro_inventory} -P ${libretro_scripts}/info_claims.cmake
    LABELS libretro TIMEOUT 10)
  set(libretro_missing_inventory ${PROJECT_BINARY_DIR}/libretro/state_missing_inventory.txt)
  file(WRITE ${libretro_missing_inventory} "libretro.host.battery\tlibretro,portable\n")
  set(libretro_cmd ${CMAKE_COMMAND} -DINFO=${libretro_state_claim}
    -DINVENTORY=${libretro_missing_inventory} -P ${libretro_scripts}/info_claims.cmake)
  string(REPLACE ";" "$<SEMICOLON>" libretro_cmd "${libretro_cmd}")
  muhtari_add_test(NAME libretro.info_claims.missing_state.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${libretro_cmd}" -DCODE=1
      "-DREGEX=savestate needs libretro.host.state" -P ${libretro_scripts}/expect_fail.cmake
    LABELS libretro TIMEOUT 10)
  # Unknown capabilities remain rejected after savestate is a recognized claim.
  set(libretro_fixture ${PROJECT_BINARY_DIR}/libretro/unmapped_claim.info)
  file(WRITE ${libretro_fixture} "supports_no_game = \"true\"\nnetplay = \"true\"\n")
  set(libretro_cmd ${CMAKE_COMMAND} -DINFO=${libretro_fixture}
    -DINVENTORY=${libretro_inventory} -P ${libretro_scripts}/info_claims.cmake)
  string(REPLACE ";" "$<SEMICOLON>" libretro_cmd "${libretro_cmd}")
  muhtari_add_test(NAME libretro.info_claims.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${libretro_cmd}" -DCODE=1
      "-DREGEX=netplay = .true. maps to no test" -P ${libretro_scripts}/expect_fail.cmake
    LABELS libretro TIMEOUT 10)
  # A description one character over the limit must be named with its length.
  set(libretro_fixture ${PROJECT_BINARY_DIR}/libretro/long_description.info)
  string(REPEAT x 513 libretro_long)
  file(WRITE ${libretro_fixture}
    "supports_no_game = \"true\"\ndescription = \"${libretro_long}\"\n")
  set(libretro_cmd ${CMAKE_COMMAND} -DINFO=${libretro_fixture}
    -DINVENTORY=${libretro_inventory} -P ${libretro_scripts}/info_claims.cmake)
  string(REPLACE ";" "$<SEMICOLON>" libretro_cmd "${libretro_cmd}")
  muhtari_add_test(NAME libretro.info_claims.description.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${libretro_cmd}" -DCODE=1
      "-DREGEX=description is 513 characters, over 512" -P ${libretro_scripts}/expect_fail.cmake
    LABELS libretro TIMEOUT 10)
  # A save-state claim with no level, an unproven level, or a level whose test
  # is gone must each fail by its own message.
  function(libretro_level_fault name claim inventory regex)
    set(fixture ${PROJECT_BINARY_DIR}/libretro/${name}.info)
    file(WRITE ${fixture} "${claim}")
    set(cmd ${CMAKE_COMMAND} -DINFO=${fixture} -DINVENTORY=${inventory}
      -P ${libretro_scripts}/info_claims.cmake)
    string(REPLACE ";" "$<SEMICOLON>" cmd "${cmd}")
    muhtari_add_test(NAME libretro.info_claims.${name}.self_test
      COMMAND ${CMAKE_COMMAND} "-DCMD=${cmd}" -DCODE=1 "-DREGEX=${regex}"
        -P ${libretro_scripts}/expect_fail.cmake
      LABELS libretro TIMEOUT 10)
  endfunction()
  libretro_level_fault(no_level "savestate = \"true\"\n" ${libretro_inventory}
    "needs one savestate_features line, found 0")
  libretro_level_fault(deterministic
    "savestate = \"true\"\nsavestate_features = \"deterministic\"\n" ${libretro_inventory}
    "savestate_features = .deterministic. maps to no test")
  set(libretro_no_rewind ${PROJECT_BINARY_DIR}/libretro/rewind_missing_inventory.txt)
  file(WRITE ${libretro_no_rewind} "libretro.host.state\tlibretro,portable\n")
  libretro_level_fault(missing_rewind
    "savestate = \"true\"\nsavestate_features = \"serialized\"\n" ${libretro_no_rewind}
    "savestate_features = .serialized. needs.+libretro.host.state_rewind")  # CMake wraps the line
  # The tracked copy to submit to libretro, held to the generated file.
  set(libretro_upstream ${PROJECT_SOURCE_DIR}/libretro/upstream/muhtari_libretro.info)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${libretro_upstream})
  set(libretro_cmd ${CMAKE_COMMAND} -DGENERATED=${PROJECT_BINARY_DIR}/libretro/muhtari_libretro.info)
  muhtari_add_test(NAME libretro.info_upstream
    COMMAND ${libretro_cmd} -DUPSTREAM=${libretro_upstream}
      -P ${libretro_scripts}/info_upstream.cmake
    LABELS libretro TIMEOUT 10)
  # Control: one other line changed must fail.
  file(READ ${libretro_upstream} libretro_text)
  string(REPLACE "cheats = \"false\"" "cheats = \"true\"" libretro_changed "${libretro_text}")
  if(libretro_changed STREQUAL libretro_text)
    message(FATAL_ERROR "libretro: the info_upstream control changed no line of ${libretro_upstream}")
  endif()
  set(libretro_fixture ${PROJECT_BINARY_DIR}/libretro/changed_upstream.info)
  file(WRITE ${libretro_fixture} "${libretro_changed}")
  list(APPEND libretro_cmd -DUPSTREAM=${libretro_fixture} -P ${libretro_scripts}/info_upstream.cmake)
  string(REPLACE ";" "$<SEMICOLON>" libretro_cmd "${libretro_cmd}")
  muhtari_add_test(NAME libretro.info_upstream.self_test
    COMMAND ${CMAKE_COMMAND} "-DCMD=${libretro_cmd}" -DCODE=1
      "-DREGEX=info_upstream: the two files differ" -P ${libretro_scripts}/expect_fail.cmake
    LABELS libretro TIMEOUT 10)
endif()
