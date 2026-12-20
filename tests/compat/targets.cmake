# The ledger's driver, shared by the title tests and the library preset; it
# registers no test. muhtari-test-predicate evaluates one ledger predicate on
# a ROM, on the fast boot or through a BIOS; it includes src/internal.h to
# read the hand-off frame K, the CPU's jam flag and MARIA's line statistics.
add_executable(muhtari-test-predicate ${CMAKE_CURRENT_LIST_DIR}/predicate.c
  ${CMAKE_SOURCE_DIR}/runner/ladder.c ${CMAKE_SOURCE_DIR}/runner/sha256.c)
target_include_directories(muhtari-test-predicate PRIVATE ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/runner)
target_link_libraries(muhtari-test-predicate PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-predicate PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-predicate)

# The runner as a second consumer of the shared ladder, with a
# compile-guarded --ladder path. The production muhtari-run target's source
# list and definitions never carry MUHTARI__LADDER_CONTROL. These targets are
# part of the normal build (not EXCLUDE_FROM_ALL) so CTest can resolve the
# $<TARGET_FILE:...> paths the shared-definition control passes; an
# EXCLUDE_FROM_ALL target made the control "Not Run" on a clean CI checkout.
# They exist only on the ci inventory, because the wasm32 lane cannot run the
# native variant builds. Fault: a runner that keeps its own ladder copy and
# drifts from the shared definition.
if(MUHTARI_INVENTORY STREQUAL "ci")
  get_target_property(compat_runner_sources muhtari-run SOURCES)
  add_executable(muhtari-run-ladder-control
    ${compat_runner_sources} ${CMAKE_SOURCE_DIR}/runner/ladder.c)
  target_include_directories(muhtari-run-ladder-control PRIVATE ${CMAKE_SOURCE_DIR}/src)
  target_link_libraries(muhtari-run-ladder-control PRIVATE muhtari::muhtari muhtari_host)
  target_compile_definitions(muhtari-run-ladder-control PRIVATE
    _POSIX_C_SOURCE=200809L _XOPEN_SOURCE=700 MUHTARI_TRACE_LOOP=0 MUHTARI__LADDER_CONTROL=1)
  set_target_properties(muhtari-run-ladder-control PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-run-ladder-control)

  # The shared-definition control's renamed variants: one rung, one stop, one
  # refusal and the first-input frame. The tokens are shared with the control
  # script through these variables, so a changed token moves both the builds and
  # the expectations. Fault: a consumer that reads a different definition than
  # the one the control expects.
  set(ladder_variant_loads "loads-variant")
  set(ladder_variant_done "done-variant")
  set(ladder_variant_refusal "invalid-image-variant")
  set(ladder_variant_first_input 601)
  set(ladder_variant_definitions
    MUHTARI__LADDER_RUNG_LOADS_NAME="${ladder_variant_loads}"
    MUHTARI__LADDER_STOP_DONE_NAME="${ladder_variant_done}"
    MUHTARI__LADDER_REFUSAL_INVALID_IMAGE_NAME="${ladder_variant_refusal}"
    MUHTARI__LADDER_FIRST_INPUT=${ladder_variant_first_input})

  add_executable(muhtari-test-predicate-ladder-variant
    ${CMAKE_CURRENT_LIST_DIR}/predicate.c ${CMAKE_SOURCE_DIR}/runner/ladder.c
    ${CMAKE_SOURCE_DIR}/runner/sha256.c)
  target_include_directories(muhtari-test-predicate-ladder-variant PRIVATE
    ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/runner)
  target_link_libraries(muhtari-test-predicate-ladder-variant PRIVATE muhtari::muhtari)
  target_compile_definitions(muhtari-test-predicate-ladder-variant PRIVATE
    ${ladder_variant_definitions})
  set_target_properties(muhtari-test-predicate-ladder-variant PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-test-predicate-ladder-variant)

  add_executable(muhtari-run-ladder-variant
    ${compat_runner_sources} ${CMAKE_SOURCE_DIR}/runner/ladder.c)
  target_include_directories(muhtari-run-ladder-variant PRIVATE ${CMAKE_SOURCE_DIR}/src)
  target_link_libraries(muhtari-run-ladder-variant PRIVATE muhtari::muhtari muhtari_host)
  target_compile_definitions(muhtari-run-ladder-variant PRIVATE
    _POSIX_C_SOURCE=200809L _XOPEN_SOURCE=700 MUHTARI_TRACE_LOOP=0 MUHTARI__LADDER_CONTROL=1
    ${ladder_variant_definitions})
  set_target_properties(muhtari-run-ladder-variant PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
  muhtari_warnings(muhtari-run-ladder-variant)
endif()

set(compat_ledger ${CMAKE_CURRENT_LIST_DIR}/ledger.csv)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${compat_ledger})
