# Instructions-per-frame report for the generated real-cartridge workload.
# Fault prevented: a real-cartridge frame cost that silently drifts from its
# reviewed base, or a report that prints an Ir/frame number it could not
# measure. Run as
#   cmake -DMODE=report -DROM=<path> -DHEAD=<n> -DBASE_FILE=<path> -P ipf.cmake
# The stored base is one row per workload, "<name> <sha256> <Ir/frame>", read
# from tests/perf/ipf-base.txt. The row name must match the workload's
# basename and the stored SHA-256 must match the generated file, so a changed
# generator fails closed until the row is reviewed. Prints one line,
#   ipf <name> sha256=<digest> head=<n> base=<n> delta_bp=<n> verdict=<PASS|REGRESSION>
# The limit is +100 basis points (exactly +1.00 % passes). This report is
# report-only: REGRESSION prints and exits 0. Only an input error prints
# "ipf: error <reason>" and exits nonzero. Integer arithmetic only.
cmake_minimum_required(VERSION 3.25)

function(ipf_error reason)
  message(FATAL_ERROR "ipf: error ${reason}")
endfunction()

# A name, a 64-character digest and a positive decimal value are validated
# separately: CMake's regex engine has no bounded repetition, so a {64}
# pattern silently matches nothing even on a valid row.
function(ipf_row name digest value)
  if(NOT "${name}" MATCHES "^[A-Za-z0-9_.-]+$")
    ipf_error("row name '${name}' is not a workload name")
  endif()
  if(NOT "${digest}" MATCHES "^[0-9a-f]+$")
    ipf_error("row digest for ${name} is not lowercase hex")
  endif()
  string(LENGTH "${digest}" digest_length)
  if(NOT digest_length EQUAL 64)
    ipf_error("row digest for ${name} is ${digest_length} characters, not 64")
  endif()
  if(NOT "${value}" MATCHES "^[1-9][0-9]*$")
    ipf_error("row value for ${name} '${value}' is not a measurement")
  endif()
endfunction()

function(ipf_read_base out_digest out_value)
  if("${BASE_FILE}" STREQUAL "" OR NOT EXISTS "${BASE_FILE}")
    ipf_error("BASE_FILE '${BASE_FILE}' does not exist")
  endif()
  # Read every non-comment row and reject the whole file on the first bad row:
  # a malformed, duplicated or stale row must never be skipped silently.
  file(READ "${BASE_FILE}" text)
  # CMake lists split on semicolons, so a semicolon or bracket anywhere (a
  # comment's prose, for instance) would become a phantom row. Replace them
  # before the text is split into lines, as perf_compare.cmake does.
  string(REGEX REPLACE "[][;\r]" "_" text "${text}")
  string(REPLACE "\n" ";" lines "${text}")
  set(names "")
  set(found FALSE)
  math(EXPR n 0)
  foreach(line IN LISTS lines)
    math(EXPR n "${n} + 1")
    if(line MATCHES "^[ \t_]*$")
      continue()
    endif()
    if(line MATCHES "^[ \t]*#")
      continue()
    endif()
    if(NOT line MATCHES "^[ \t]*([^ \t]+)[ \t]+([^ \t]+)[ \t]+([^ \t]+)[ \t]*$")
      ipf_error("malformed row ${n} of ${BASE_FILE}")
    endif()
    set(row_name "${CMAKE_MATCH_1}")
    set(row_digest "${CMAKE_MATCH_2}")
    set(row_value "${CMAKE_MATCH_3}")
    ipf_row("${row_name}" "${row_digest}" "${row_value}")
    list(FIND names "${row_name}" duplicate)
    if(NOT duplicate EQUAL -1)
      ipf_error("duplicate row for ${row_name} in ${BASE_FILE}")
    endif()
    list(APPEND names "${row_name}")
    if(row_name STREQUAL workload)
      set(found TRUE)
      set(match_digest "${row_digest}")
      set(match_value "${row_value}")
    endif()
  endforeach()
  if(NOT found)
    ipf_error("no row names ${workload} in ${BASE_FILE}")
  endif()
  set(${out_digest} "${match_digest}" PARENT_SCOPE)
  set(${out_value} "${match_value}" PARENT_SCOPE)
endfunction()

function(ipf_report)
  if("${ROM}" STREQUAL "" OR NOT EXISTS "${ROM}")
    ipf_error("ROM '${ROM}' is not an existing workload")
  endif()
  file(SIZE "${ROM}" rom_size)
  if(rom_size EQUAL 0)
    ipf_error("ROM '${ROM}' is empty")
  endif()
  if(NOT "${HEAD}" MATCHES "^[1-9][0-9]*$")
    ipf_error("HEAD '${HEAD}' is not a positive instructions-per-frame measurement")
  endif()
  string(LENGTH "${HEAD}" head_digits)
  if(head_digits GREATER 18)
    ipf_error("HEAD ${HEAD} exceeds the checked integer range")
  endif()
  # The digit count alone is not enough: delta * 10000 must stay inside signed
  # 64-bit, so the largest HEAD that can be scaled is bounded here. Without it a
  # 16-18 digit HEAD wraps silently and reports a wrong verdict with exit 0.
  if(HEAD GREATER 922337203685477)
    ipf_error("HEAD ${HEAD} exceeds the checked integer range")
  endif()
  get_filename_component(workload "${ROM}" NAME)
  ipf_read_base(stored_digest base)
  file(SHA256 "${ROM}" actual_digest)
  if(NOT actual_digest STREQUAL stored_digest)
    ipf_error("workload ${workload} digest ${actual_digest} does not match stored ${stored_digest}")
  endif()

  math(EXPR delta "${HEAD} - ${base}")
  # Truncated toward zero for the printed value; the decision below is exact,
  # so a fractional interval just above +1.00 % cannot pass on a printed 100.
  math(EXPR delta_bp "${delta} * 10000 / ${base}")
  math(EXPR scaled "${delta} * 10000")
  math(EXPR limit "100 * ${base}")
  if(scaled GREATER limit)
    set(verdict REGRESSION)
  else()
    set(verdict PASS)
  endif()
  message(NOTICE
    "ipf ${workload} sha256=${stored_digest} head=${HEAD} base=${base} delta_bp=${delta_bp} verdict=${verdict}")
endfunction()

function(ipf_control name expected_rc expected_output)
  set_property(GLOBAL APPEND PROPERTY ipf_control_cases "${name}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -DMODE=report ${ARGN} -P "${CMAKE_CURRENT_LIST_FILE}"
    RESULT_VARIABLE actual_rc OUTPUT_VARIABLE actual_out ERROR_VARIABLE actual_err
    TIMEOUT 20)
  set(actual "${actual_out}${actual_err}")
  if(NOT "${actual_rc}" STREQUAL "${expected_rc}" OR NOT actual MATCHES "${expected_output}")
    message(FATAL_ERROR
      "ipf control ${name}: expected exit ${expected_rc} and /${expected_output}/, "
      "got ${actual_rc}:\n${actual}")
  endif()
endfunction()

function(ipf_controls)
  set(work "${CMAKE_BINARY_DIR}/ipf-controls")
  file(MAKE_DIRECTORY "${work}")
  set(rom "${work}/mini.a78")
  file(WRITE "${rom}" "generated ipf controls workload\n")
  file(SHA256 "${rom}" digest)
  string(REPEAT "0" 64 wrong_digest)
  set(base "${work}/base.txt")

  # The blank and whitespace-only lines also prove the stored-base parser skips
  # them instead of rejecting a trailing newline as an empty extra field.
  file(WRITE "${work}/base-equal.txt" "# controls\n\nmini.a78 ${digest} 1000000\n \n")
  file(WRITE "${work}/base-improved.txt" "mini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-regressed.txt" "mini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-boundary-pass.txt" "mini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-boundary-regression.txt" "mini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-boundary-fraction.txt" "mini.a78 ${digest} 200000\n")
  file(WRITE "${work}/base-malformed.txt" "mini.a78 ${digest}\n")
  file(WRITE "${work}/base-duplicate.txt" "mini.a78 ${digest} 1000000\nmini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-mismatch.txt" "mini.a78 ${wrong_digest} 1000000\n")
  file(WRITE "${work}/base-comment-semicolon.txt"
    "# reviewed; measured [sic]\nmini.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-other-name.txt" "other.a78 ${digest} 1000000\n")
  file(WRITE "${work}/base-extra-field.txt" "mini.a78 ${digest} 1000000 extra\n")

  # equal: head equals base.
  ipf_control(equal 0 "delta_bp=0 verdict=PASS"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-equal.txt")
  # comment_semicolon: a semicolon or bracket in a comment row must not become
  # a phantom data row; CMake lists split on semicolons.
  ipf_control(comment_semicolon 0 "delta_bp=0 verdict=PASS"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-comment-semicolon.txt")
  # improved: head below base.
  ipf_control(improved 0 "delta_bp=-1000 verdict=PASS"
    "-DROM=${rom}" -DHEAD=900000 "-DBASE_FILE=${work}/base-improved.txt")
  # regressed: a 2.00 % worse head is reported, not passed silently, and the
  # report exits 0 because it never blocks CI on a regression.
  ipf_control(regressed 0 "delta_bp=200 verdict=REGRESSION"
    "-DROM=${rom}" -DHEAD=1020000 "-DBASE_FILE=${work}/base-regressed.txt")
  # boundary_pass: exactly +1.00 % passes.
  ipf_control(boundary_pass 0 "delta_bp=100 verdict=PASS"
    "-DROM=${rom}" -DHEAD=1010000 "-DBASE_FILE=${work}/base-boundary-pass.txt")
  # boundary_regression: just above +1.00 % regresses.
  ipf_control(boundary_regression 0 "delta_bp=101 verdict=REGRESSION"
    "-DROM=${rom}" -DHEAD=1010100 "-DBASE_FILE=${work}/base-boundary-regression.txt")
  # boundary_fraction: exactly +100.5 basis points prints the truncated
  # delta_bp=100 but the exact comparison still regresses.
  ipf_control(boundary_fraction 0 "delta_bp=100 verdict=REGRESSION"
    "-DROM=${rom}" -DHEAD=202010 "-DBASE_FILE=${work}/base-boundary-fraction.txt")

  # Every missing, empty or unparsable input fails closed and exits nonzero.
  ipf_control(missing_head 1 "ipf: error HEAD"
    "-DROM=${rom}" -DHEAD= "-DBASE_FILE=${base}")
  ipf_control(malformed_head 1 "ipf: error HEAD"
    "-DROM=${rom}" -DHEAD=abc "-DBASE_FILE=${base}")
  ipf_control(zero_head 1 "ipf: error HEAD"
    "-DROM=${rom}" -DHEAD=0 "-DBASE_FILE=${base}")
  # A HEAD too large for the checked integer range names the input error
  # rather than surfacing a raw CMake arithmetic failure.
  ipf_control(huge_head 1 "ipf: error HEAD"
    "-DROM=${rom}" -DHEAD=99999999999999999999 "-DBASE_FILE=${base}")
  # A HEAD inside the digit limit but too large to scale by 10000 must also be
  # named, not wrapped into a wrong verdict.
  ipf_control(overflow_head 1 "ipf: error HEAD"
    "-DROM=${rom}" -DHEAD=922337203685478 "-DBASE_FILE=${base}")
  ipf_control(missing_rom 1 "ipf: error ROM"
    "-DROM=${work}/absent.a78" -DHEAD=1000000 "-DBASE_FILE=${base}")
  ipf_control(missing_base 1 "ipf: error BASE_FILE"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/absent.txt")
  ipf_control(malformed_base 1 "ipf: error malformed row"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-malformed.txt")
  ipf_control(duplicate_base 1 "ipf: error duplicate row"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-duplicate.txt")
  ipf_control(digest_mismatch 1 "ipf: error .*digest"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-mismatch.txt")
  # A base that parses but has no row for this workload fails closed.
  ipf_control(no_matching_row 1 "ipf: error no row"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-other-name.txt")
  # A fourth field is not a valid row.
  ipf_control(extra_field 1 "ipf: error malformed row"
    "-DROM=${rom}" -DHEAD=1000000 "-DBASE_FILE=${work}/base-extra-field.txt")
  get_property(cases GLOBAL PROPERTY ipf_control_cases)
  list(LENGTH cases case_count)
  message(STATUS "ipf controls: ${case_count} cases passed")
endfunction()

if(MODE STREQUAL "report")
  ipf_report()
  return()
elseif(MODE STREQUAL "controls")
  ipf_controls()
  return()
endif()

ipf_error("MODE must be report or controls")
