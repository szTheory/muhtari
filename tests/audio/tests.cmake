if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  file(STRINGS "${EXPECTED}" rows REGEX "^[^#]")
  list(LENGTH rows count)
  if(NOT count EQUAL 7)
    message(FATAL_ERROR "audio sample corpus must contain seven rows")
  endif()
  foreach(row IN LISTS rows)
    string(REGEX REPLACE "[ \t]+" ";" fields "${row}")
    list(GET fields 0 name)
    set(rom "${BUILT}/${name}/${name}.bas.a78")
    execute_process(COMMAND ${EMULATOR} "${DRIVER}" --check "${rom}" "${name}" "${row}"
      RESULT_VARIABLE rc OUTPUT_VARIABLE want ERROR_VARIABLE audit)
    if(NOT rc STREQUAL "0")
      message(FATAL_ERROR "audio sample ${name} failed: ${rc} ${want} ${audit}")
    endif()
    message(STATUS "${audit}")
    string(REPEAT "|....12|......|...BB|\n" 60 input)
    string(REPEAT "|......|......|...BB|\n" 540 released)
    string(APPEND input "${released}")
    file(WRITE "${CAPTURE}-${name}.movie" "muhtari-movie 1\nport1 proline\nport2 proline\n${input}")
    execute_process(COMMAND ${EMULATOR} "${RUNNER}" --movie "${CAPTURE}-${name}.movie" --hash-audio "${rom}"
      RESULT_VARIABLE rc OUTPUT_VARIABLE got ERROR_VARIABLE err)
    string(REGEX REPLACE "^lag_frames [0-9]+\n" "" got "${got}")
    if(NOT rc STREQUAL "0" OR NOT got STREQUAL want)
      message(FATAL_ERROR "audio runner ${name} disagrees: ${rc} ${got} ${want} ${err}")
    endif()
  endforeach()
  # Negative controls: the ten-token and decimal-bound guard must fail closed
  # after the ROM loads, naming the sample in its message. Both exit nonzero.
  set(control_rom "${BUILT}/soundtest/soundtest.bas.a78")
  execute_process(COMMAND ${EMULATOR} "${DRIVER}" --check "${control_rom}" soundtest
      "soundtest 600 48000 48000/1 1 exact-q23-16x64-dc20 aaaa bbbb 29204"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE audit)
  if(rc STREQUAL "0" OR NOT audit MATCHES "soundtest: malformed audio pin row")
    message(FATAL_ERROR "audio nine-token control did not fail closed: ${rc} ${audit}")
  endif()
  execute_process(COMMAND ${EMULATOR} "${DRIVER}" --check "${control_rom}" soundtest
      "soundtest 600 48000 48000/1 1 exact-q23-16x64-dc20 aaaa bbbb 29204 nan"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE audit)
  if(rc STREQUAL "0" OR NOT audit MATCHES "soundtest: malformed audio pin row")
    message(FATAL_ERROR "audio non-numeric-bound control did not fail closed: ${rc} ${audit}")
  endif()
  return()
endif()

add_executable(muhtari-test-spectral ${CMAKE_CURRENT_LIST_DIR}/test_spectral.c)
target_include_directories(muhtari-test-spectral PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-spectral PRIVATE muhtari::muhtari)
if(NOT MSVC)
  target_link_libraries(muhtari-test-spectral PRIVATE m)
endif()
set_target_properties(muhtari-test-spectral PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-spectral)
muhtari_add_test(NAME audio.spectral COMMAND muhtari-test-spectral production
  # Complete two-region capture measured20.08s locally; start it early.
  # Provisional ceil(2 x 105.20s), full two-region capture on macOS x64,
  # run 40227081044; existing slow-lane scaling and all spectral judges remain.
  LABELS audio portable TIMEOUT 211 COST 21)
muhtari_add_test(NAME audio.spectral.controls COMMAND muhtari-test-spectral controls
  LABELS audio portable TIMEOUT 120)

add_executable(muhtari-test-tia ${CMAKE_CURRENT_LIST_DIR}/test_tia.c)
target_include_directories(muhtari-test-tia PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-tia PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-tia PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-tia)
muhtari_add_test(NAME tia.logic COMMAND muhtari-test-tia
  LABELS tia portable TIMEOUT 10)

add_executable(muhtari-test-audio-contracts ${CMAKE_CURRENT_LIST_DIR}/test_contracts.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c
  ${CMAKE_SOURCE_DIR}/runner/sha256.c)
target_include_directories(muhtari-test-audio-contracts PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-audio-contracts PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-audio-contracts PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-audio-contracts)
muhtari_add_test(NAME audio.frames COMMAND muhtari-test-audio-contracts
  LABELS audio portable TIMEOUT 10)

add_executable(muhtari-test-pokey ${CMAKE_CURRENT_LIST_DIR}/test_pokey.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c)
target_include_directories(muhtari-test-pokey PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-pokey PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-pokey PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-pokey)
muhtari_add_test(NAME pokey.logic COMMAND muhtari-test-pokey logic
  LABELS pokey portable TIMEOUT 10)
muhtari_add_test(NAME pokey.clock COMMAND muhtari-test-pokey clock
  LABELS pokey portable TIMEOUT 10)
muhtari_add_test(NAME pokey.maps COMMAND muhtari-test-pokey maps
  LABELS pokey portable TIMEOUT 10)

add_executable(muhtari-test-pair ${CMAKE_CURRENT_LIST_DIR}/test_pair.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c
  ${CMAKE_SOURCE_DIR}/runner/sha256.c)
target_include_directories(muhtari-test-pair PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-pair PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-pair PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-pair)
muhtari_add_test(NAME pair.acceptance COMMAND muhtari-test-pair acceptance
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME pair.refusals COMMAND muhtari-test-pair refusals
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME pair.irq COMMAND muhtari-test-pair irq
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME pair.paging COMMAND muhtari-test-pair paging
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME pair.state COMMAND muhtari-test-pair state
  LABELS audio portable TIMEOUT 10)

add_executable(muhtari-test-ym2151 ${CMAKE_CURRENT_LIST_DIR}/test_ym2151.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c)
target_include_directories(muhtari-test-ym2151 PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-ym2151 PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-ym2151 PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-ym2151)
set(ym_fixture_dir ${PROJECT_BINARY_DIR}/tests/ym2151)
file(MAKE_DIRECTORY ${ym_fixture_dir})
muhtari_add_test(NAME ym.fixture COMMAND muhtari-test-ym2151 --fixture-out ${ym_fixture_dir}
  LABELS audio TIMEOUT 5)
set_tests_properties(ym.fixture PROPERTIES FIXTURES_SETUP ym_carts)
string(REPLACE ";" "$<SEMICOLON>" ym_runner_emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")
muhtari_add_test(NAME ym.public_runner COMMAND ${CMAKE_COMMAND}
  "-DRUN=$<TARGET_FILE:muhtari-run>" "-DDRIVER=$<TARGET_FILE:muhtari-test-ym2151>"
  "-DEMULATOR=${ym_runner_emulator}" "-DDIR=${ym_fixture_dir}"
  "-DWORK=${PROJECT_BINARY_DIR}/tests/ym-public-runner" -DCASE=ym.public_runner
  -P ${PROJECT_SOURCE_DIR}/tests/runner/tests.cmake
  LABELS audio portable runner TIMEOUT 60)
set_tests_properties(ym.public_runner PROPERTIES FIXTURES_REQUIRED ym_carts)
muhtari_add_test(NAME ym.tracer COMMAND muhtari-test-ym2151 tracer
  LABELS audio portable TIMEOUT 30)
muhtari_add_test(NAME ym.numeric COMMAND muhtari-test-ym2151 numeric
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME ym.synthesis COMMAND muhtari-test-ym2151 synthesis
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME ym.controls COMMAND muhtari-test-ym2151 controls
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME ym.clock COMMAND muhtari-test-ym2151 clock
  LABELS audio portable TIMEOUT 30)
muhtari_add_test(NAME ym.irq COMMAND muhtari-test-ym2151 irq
  LABELS audio portable TIMEOUT 10)
muhtari_add_test(NAME ym.profile COMMAND muhtari-test-ym2151 profile
  LABELS audio portable TIMEOUT 30)
muhtari_add_test(NAME ym.mix COMMAND muhtari-test-ym2151 mix
  LABELS audio portable TIMEOUT 20)
muhtari_add_test(NAME ym.observer COMMAND muhtari-test-ym2151 observer
  LABELS audio portable TIMEOUT 30)
muhtari_add_test(NAME ym.lifecycle COMMAND muhtari-test-ym2151 lifecycle
  LABELS audio portable TIMEOUT 30)
muhtari_add_test(NAME ym.hostile COMMAND muhtari-test-ym2151 hostile
  LABELS audio portable TIMEOUT 30)

add_executable(muhtari-test-irq ${CMAKE_CURRENT_LIST_DIR}/test_irq.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c)
target_include_directories(muhtari-test-irq PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-irq PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-irq PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-irq)
muhtari_add_test(NAME sally.irq COMMAND muhtari-test-irq
  LABELS sally pokey portable TIMEOUT 10)
muhtari_add_test(NAME cpu.irq.timing COMMAND muhtari-test-cpu irq.timing
  LABELS sally portable TIMEOUT 10)

muhtari_add_test(NAME audio.observer COMMAND muhtari-test-audio-contracts observer
  LABELS audio portable TIMEOUT 10)

add_executable(muhtari-test-audio-samples ${CMAKE_CURRENT_LIST_DIR}/test_samples.c
  ${CMAKE_SOURCE_DIR}/runner/sha256.c)
target_include_directories(muhtari-test-audio-samples PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-audio-samples PRIVATE muhtari::muhtari)
target_compile_definitions(muhtari-test-audio-samples PRIVATE
  $<$<C_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_target_properties(muhtari-test-audio-samples PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-audio-samples)

muhtari_add_test(NAME audio.samples
  COMMAND ${CMAKE_COMMAND} "-DDRIVER=$<TARGET_FILE:muhtari-test-audio-samples>"
    "-DRUNNER=$<TARGET_FILE:muhtari-run>" "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
    "-DEXPECTED=${CMAKE_CURRENT_LIST_DIR}/expected.txt" "-DBUILT=${PROJECT_BINARY_DIR}/built"
    "-DCAPTURE=${PROJECT_BINARY_DIR}/tests/audio-samples" -P ${CMAKE_CURRENT_LIST_FILE}
  # Seven 600-frame driver/runner pairs: 2 x 124.92 s, macOS Intel,
  # 11 successes on image 20260824.0482.1, run 39617761785. Cost starts early.
  LABELS audio basic portable TIMEOUT 250 COST 125)
set_tests_properties(audio.samples PROPERTIES FIXTURES_REQUIRED
  "built_soundtest;built_trackertest;built_eightysix;built_pokey;built_rmtramcompressiondemo;built_rmtramdemo;built_rmtromdemo")

add_executable(muhtari-test-audio-stress ${CMAKE_CURRENT_LIST_DIR}/test_stress.c
  ${CMAKE_CURRENT_LIST_DIR}/../cart/images.c ${CMAKE_SOURCE_DIR}/runner/clock.c)
target_include_directories(muhtari-test-audio-stress PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-test-audio-stress PRIVATE muhtari::muhtari)
target_compile_definitions(muhtari-test-audio-stress PRIVATE _POSIX_C_SOURCE=200809L)
set_target_properties(muhtari-test-audio-stress PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-audio-stress)
muhtari_add_test(NAME audio.stress COMMAND muhtari-test-audio-stress
  LABELS audio perf portable TIMEOUT 30)
