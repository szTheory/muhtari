# The compatibility ledger's title predicates (docs/emulation-tests.md,
# title), on the fast boot and through a BIOS.
include(${CMAKE_CURRENT_LIST_DIR}/targets.cmake)

# The driver against the test hash list in place of the bundled tables (the
# link-time substitution muhtari-test-cart uses), so public CI identifies
# public samples and needs no private bytes. Fault: a private-file matcher
# that nothing public exercises.
add_executable(muhtari-test-predicate-testdb ${CMAKE_CURRENT_LIST_DIR}/predicate.c
  ${CMAKE_SOURCE_DIR}/runner/ladder.c ${CMAKE_SOURCE_DIR}/runner/sha256.c
  ${CMAKE_SOURCE_DIR}/tests/cart/test_cartdb.c
  $<TARGET_OBJECTS:muhtari_objs> $<TARGET_OBJECTS:muhtari_cpu>)
target_include_directories(muhtari-test-predicate-testdb PRIVATE ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/runner)
target_link_libraries(muhtari-test-predicate-testdb PRIVATE muhtari::muhtari)
set_target_properties(muhtari-test-predicate-testdb PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/tests)
muhtari_warnings(muhtari-test-predicate-testdb)

# simple's title on both paths, its predicate read from the ledger here, so
# a re-pinned row reaches the tests at the next configure.
file(STRINGS ${compat_ledger} compat_simple REGEX "^7800basic-0[.]41/simple,")
string(REGEX MATCH ",(title@120=[0-9a-f]+)," compat_simple "${compat_simple}")
if(NOT CMAKE_MATCH_1)
  message(FATAL_ERROR "compat: ${compat_ledger} has no pinned title@120 row for 7800basic-0.41/simple")
endif()
set(compat_simple_title ${CMAKE_MATCH_1})
set(compat_simple_rom ${MUHTARI_BUILT_DIR}/simple/simple.bas.a78)
set(compat_bios ${MUHTARI_BUILT_DIR}/openbios/openbios.bin)
muhtari_add_test(NAME title.simple.fast
  COMMAND muhtari-test-predicate ${compat_simple_rom} ${compat_simple_title}
  LABELS portable title TIMEOUT 2)  # 2 x 0.60 s, macOS x64, slowest of 12 runs, run 39375738182
muhtari_add_test(NAME title.simple.bios
  COMMAND muhtari-test-predicate ${compat_simple_rom} ${compat_simple_title} --bios ${compat_bios}
  LABELS portable title TIMEOUT 2)  # 2 x 0.60 s, macOS x64, slowest of 12 runs, run 39375738182
set_tests_properties(title.simple.fast title.simple.bios PROPERTIES
  FIXTURES_REQUIRED "built_simple;built_openbios")

# A PAL image on both boot paths. Fault: a predicate that crashes or hashes
# the wrong rows on a PAL image, which would turn every PAL pinned-list entry
# into a harness fault rather than a verdict.
# provisional: 2 s kept, ceil(2 x 0.35 s) is 1 s; macOS arm64 local, slowest of 10 runs alone (0.24 s) and one full ci run (0.35 s)
muhtari_add_test(NAME title.pal.fast
  COMMAND muhtari-test-predicate ${PROJECT_SOURCE_DIR}/tests/diag/pal.a78 boots@120
  LABELS portable title TIMEOUT 2)
# provisional: 4 s, ceil(2 x 1.49 s) is 3 s; macOS arm64 local, slowest of 10 runs alone (0.69 s) and one full ci run (1.49 s)
# Budget floor 4 s, as for eightysix, the BIOS-path analogue: 1.23 s in run 39529469630 and a 2 s budget ran out twice in run 39530145463.
set(compat_pal_bios_timeout 4)
if(MUHTARI_OS STREQUAL "macos" AND MUHTARI_ARCH STREQUAL "x64")
  # ceil(2 x 5.88 s) = 12 s at timeout scale 2; max of 12 CI samples,
  # six completed runs, slowest 5.88 s in run 43474047661.
  set(compat_pal_bios_timeout 6)
elseif(WIN32 AND MUHTARI_ARCH STREQUAL "x64")
  # ceil(2 x 3.60s), complete run43083961768/job130743736846.
  set(compat_pal_bios_timeout 8)
endif()
muhtari_add_test(NAME title.pal.bios
  COMMAND muhtari-test-predicate ${PROJECT_SOURCE_DIR}/tests/diag/pal.a78 boots@120
    --bios ${compat_bios}
  LABELS portable title TIMEOUT ${compat_pal_bios_timeout})
set_tests_properties(title.pal.bios PROPERTIES FIXTURES_REQUIRED built_openbios)

# Negative control for the pin writer: the linear seed cartridge, filler
# bytes behind a valid footer, shows one colour at frame 120, so --pin must
# refuse it rather than pin a blank screen. The image comes from
# muhtari-test-images.
set(compat_cmd ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:muhtari-test-predicate>
  ${CMAKE_BINARY_DIR}/runner-probe/linear-v3-16k title@120=- --pin)
string(REPLACE ";" "$<SEMICOLON>" compat_cmd "${compat_cmd}")
muhtari_add_test(NAME title.pin.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${compat_cmd}" -DCODE=1 "-DREGEX=single colour"
    -P ${PROJECT_SOURCE_DIR}/tests/cmake/expect_fail.cmake
  LABELS portable title TIMEOUT 1)  # 2 x 0.16 s, macOS x64, slowest of 12 runs, run 39375738182
set_tests_properties(title.pin.self_test PROPERTIES FIXTURES_REQUIRED probe_images)

# The pin recipe (pin.cmake) on the committed ledger and on a fixture. The
# recipe runs on copies under the build tree; CHECK compares the result with
# the source file. The copies are regenerated when the ledger changes.
set(compat_pin_dir ${CMAKE_BINARY_DIR}/title)
set(compat_pin_inputs -DPREDICATE=$<TARGET_FILE:muhtari-test-predicate>
  -DBUILT=${MUHTARI_BUILT_DIR} -DDIAG=${PROJECT_SOURCE_DIR}/tests/diag)
string(REPLACE ";" "$<SEMICOLON>" compat_emulator "${CMAKE_CROSSCOMPILING_EMULATOR}")

# Fault: a committed ledger that is out of pin order, or that has a row the
# recipe has no file rule for, so the next re-pin rewrites unrelated lines.
configure_file(${compat_ledger} ${compat_pin_dir}/pin_order/ledger.csv COPYONLY)
# provisional: 1 s = ceil(2 x 0.02 s); macOS arm64 local, slowest of 10 runs alone (0.02 s) and one full ci run (0.02 s)
muhtari_add_test(NAME title.pin.order
  COMMAND ${CMAKE_COMMAND} ${compat_pin_inputs}
    -DLEDGER=${compat_pin_dir}/pin_order/ledger.csv -DCHECK=${compat_ledger}
    -P ${CMAKE_CURRENT_LIST_DIR}/pin.cmake
  LABELS portable title TIMEOUT 1)

# Fault: a check that passes on any ledger. The same copy with its last two
# data rows swapped must fail by name.
file(READ ${compat_ledger} compat_text)
string(REPLACE ";" "<semicolon>" compat_text "${compat_text}")
string(REGEX REPLACE "\n$" "" compat_text "${compat_text}")
string(REPLACE "\n" ";" compat_rows "${compat_text}")
list(POP_BACK compat_rows compat_last)
list(POP_BACK compat_rows compat_prev)
list(APPEND compat_rows "${compat_last}" "${compat_prev}")
list(JOIN compat_rows "\n" compat_swapped)
string(REPLACE "<semicolon>" ";" compat_swapped "${compat_swapped}\n")
file(WRITE ${compat_pin_dir}/pin_swapped/ledger.csv "${compat_swapped}")
file(WRITE ${compat_pin_dir}/pin_swapped/expected.csv "${compat_swapped}")
set(compat_cmd ${CMAKE_COMMAND} ${compat_pin_inputs}
  -DLEDGER=${compat_pin_dir}/pin_swapped/ledger.csv -DCHECK=${compat_pin_dir}/pin_swapped/expected.csv
  -P ${CMAKE_CURRENT_LIST_DIR}/pin.cmake)
string(REPLACE ";" "$<SEMICOLON>" compat_cmd "${compat_cmd}")
# provisional: 1 s = ceil(2 x 0.02 s); macOS arm64 local, slowest of 10 runs alone (0.02 s) and one full ci run (0.02 s)
muhtari_add_test(NAME title.pin.order.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${compat_cmd}" -DCODE=1 "-DREGEX=differs from"
    -P ${PROJECT_SOURCE_DIR}/tests/cmake/expect_fail.cmake
  LABELS portable title TIMEOUT 1)

# Fault: the recipe dying on a mailbox@ row or on a row with no file rule.
# The fixture is the four mailbox@ rows, diag/cpu and one bare row, in pin
# order; the run must leave it byte-identical.
file(READ ${compat_ledger} compat_text)
string(REGEX MATCH "^[^\n]*" compat_fixture "${compat_text}")
foreach(compat_id bankset cpu pal xboard xm)
  string(REGEX MATCH "\n(diag/${compat_id},[^\n]*)" compat_row "${compat_text}")
  string(APPEND compat_fixture "\n${CMAKE_MATCH_1}")
endforeach()
string(APPEND compat_fixture "\nfixture,-,-,-,-,-,-,-,-,boots@120,unknown,local,-,-,-,-\n")
file(WRITE ${compat_pin_dir}/pin_recipe/ledger.csv "${compat_fixture}")
file(WRITE ${compat_pin_dir}/pin_recipe/expected.csv "${compat_fixture}")
# provisional: 3 s kept, ceil(2 x 0.15 s) is 1 s; macOS arm64 local, slowest of 10 runs alone (0.12 s) and one full ci run (0.15 s)
muhtari_add_test(NAME title.pin.recipe
  COMMAND ${CMAKE_COMMAND} ${compat_pin_inputs}
    -DLEDGER=${compat_pin_dir}/pin_recipe/ledger.csv -DBIOS=${compat_bios}
    "-DEMULATOR=${compat_emulator}" -DCHECK=${compat_pin_dir}/pin_recipe/expected.csv
    -P ${CMAKE_CURRENT_LIST_DIR}/pin.cmake
  LABELS portable title TIMEOUT 3)
set_tests_properties(title.pin.recipe PROPERTIES FIXTURES_REQUIRED built_openbios)

# The local driver (local.cmake, the library preset's local pass) on public
# bytes: owned images and injected faults give a pass, every reason code and
# continuation after each, the ladder separates a changing screen from a
# response, setup faults stop the run, and nothing private reaches the log.
# Fault: a private run that stops at a bad file, miscounts, names the wrong
# reason or leaks a path. The bound of the drives that inject a hang scales
# with the lane.
math(EXPR compat_local_bound "5 * ${MUHTARI_TIMEOUT_SCALE}")
# provisional: 91 s = ceil(2 x 45.18 s); macOS arm64 local, slowest of 10 runs alone on a heavily loaded
# machine. About 25 s of it is the injected hangs waiting out the bound.
muhtari_add_test(NAME title.local.fixture
  COMMAND ${CMAKE_COMMAND} -DPREDICATE=$<TARGET_FILE:muhtari-test-predicate-testdb>
    -DLOCAL=${CMAKE_CURRENT_LIST_DIR}/local.cmake -DBIOS=${compat_bios}
    -DBUILT=${MUHTARI_BUILT_DIR} -DPROBE=${CMAKE_BINARY_DIR}/runner-probe
    -DWORK=${compat_pin_dir}/local_fixture -DROOT=${PROJECT_SOURCE_DIR} -DBOUND=${compat_local_bound}
    "-DEMULATOR=${compat_emulator}" -P ${CMAKE_CURRENT_LIST_DIR}/local_fixture.cmake
  LABELS portable title TIMEOUT 91)
set_tests_properties(title.local.fixture PROPERTIES
  FIXTURES_REQUIRED "built_simple;built_spacephysics;built_helloworld;built_openbios;probe_images")

# The shared ladder's regression control: renamed variant builds of both
# consumers move together, and the comment-normalized source scan rejects a
# consumer that keeps its own copy. Fault: a runner or predicate that drifts
# onto a second ladder copy and reports a different rung, stop or refusal.
# The guard is required because this file is included for both ci and wasm32;
# the wasm32 lane cannot run the native variant builds. On be32 the control
# runs every built binary through the lane's emulator (compat_emulator), so a
# PowerPC build runs under qemu-ppc instead of failing to execute.
if(MUHTARI_INVENTORY STREQUAL "ci")
  muhtari_add_test(NAME ladder.shared_definition
    COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -DCONFIG=$<CONFIG>
      -DBUILT=${MUHTARI_BUILT_DIR} -DPROBE=${CMAKE_BINARY_DIR}/runner-probe
      -DROOT=${PROJECT_SOURCE_DIR}
      -DPREDICATE=$<TARGET_FILE:muhtari-test-predicate>
      -DCONTROL=$<TARGET_FILE:muhtari-run-ladder-control>
      -DPREDICATE_VARIANT=$<TARGET_FILE:muhtari-test-predicate-ladder-variant>
      -DRUNNER_VARIANT=$<TARGET_FILE:muhtari-run-ladder-variant>
      "-DEMULATOR=${compat_emulator}"
      "-DLOADS_NAME=${ladder_variant_loads}" "-DDONE_NAME=${ladder_variant_done}"
      "-DREFUSAL_NAME=${ladder_variant_refusal}" -DFIRST_INPUT=${ladder_variant_first_input}
      -P ${CMAKE_CURRENT_LIST_DIR}/ladder_controls.cmake
    LABELS portable title TIMEOUT 180)  # provisional: 180 s; measured 3.13 s locally (macOS arm64, cold variant build), pending a CI lane sample
  set_tests_properties(ladder.shared_definition PROPERTIES
    FIXTURES_REQUIRED "built_simple;probe_images" RESOURCE_LOCK build_tree)
endif()
