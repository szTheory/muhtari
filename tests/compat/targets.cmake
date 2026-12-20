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

# The runner as a second consumer of the shared ladder, built only on demand
# with a compile-guarded --ladder path. The production muhtari-run target's
# source list and definitions never carry MUHTARI__LADDER_CONTROL. Fault: a
# runner that keeps its own ladder copy and drifts from the shared definition.
get_target_property(compat_runner_sources muhtari-run SOURCES)
add_executable(muhtari-run-ladder-control EXCLUDE_FROM_ALL
  ${compat_runner_sources} ${CMAKE_SOURCE_DIR}/runner/ladder.c)
target_include_directories(muhtari-run-ladder-control PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(muhtari-run-ladder-control PRIVATE muhtari::muhtari muhtari_host)
target_compile_definitions(muhtari-run-ladder-control PRIVATE
  _POSIX_C_SOURCE=200809L _XOPEN_SOURCE=700 MUHTARI_TRACE_LOOP=0 MUHTARI__LADDER_CONTROL=1)
set_target_properties(muhtari-run-ladder-control PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-run-ladder-control)

set(compat_ledger ${CMAKE_CURRENT_LIST_DIR}/ledger.csv)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${compat_ledger})
