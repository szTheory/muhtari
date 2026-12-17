# The library preset's local pass: judges the ledger's softlist rows (ids
# with no "/") on whichever private files a directory holds, and counts
# every row, so nothing is silently skipped. Run with -P:
#   cmake -DLEDGER=<ledger.csv> -DPREDICATE=<muhtari-test-predicate>
#     -DBIOS=<bios> -DDIR=<directory of files> -DOUT=<local.csv>
#     -DROOT=<source tree> [-DBOUND=<seconds, default 30>]
#     [-DEMULATOR=<wrapper command>] -P local.cmake
# A relative OUT is taken from the working directory.
# A file is matched to a row only through the core's own identification
# (muhtari-test-predicate --identify), whose printed chip SHA-1 is the row's
# first sha1_raw field. Every present row that is not skipped is judged on the
# fast boot and, when that passes, through the BIOS, and then laddered
# (--ladder) unless the core refused it. Each judgement is its own process
# with its own bound, so a crash, a timeout or a failed load is a reason on
# that row and the run goes on (docs/local-sweep.md). A setup fault stops it:
# a bad BIOS, a predicate program that cannot run, a malformed ledger
# predicate, an unwritable output, a reason outside the closed list, or file
# counts that do not add up. Identification that crashes, hangs or fails is
# data too, counted as unidentified: with no key that file is neither a row's
# nor outside them. Files outside the rows are only counted: identified,
# unlisted or refused with a reason, and duplicate, oversize and empty ones
# besides. Links and unreadable entries of DIR are counted, never read or named.
# Faults this prevents: a private run that silently skips a row, miscounts,
# stops at one bad file, or leaks a path, a file name or an image hash into a
# log. Every predicate and git stream is captured and never printed; the only
# output is the "local:" lines, ids and counts only.
foreach(var LEDGER PREDICATE BIOS DIR OUT ROOT)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "local: -D${var} is required")
  endif()
endforeach()
include(${CMAKE_CURRENT_LIST_DIR}/files.cmake)
if(NOT DEFINED BOUND)
  set(BOUND 30)
endif()

# The reasons, in the order the summary counts them: the core's refusals of an
# image, the predicate program's failures, then what only this script sees.
set(refusals invalid-image truncated-image unsupported-size unsupported-2600 unsupported-board
  unsupported-region unsupported-device)
set(failures no-handoff handoff-window frame-error title-unpinned title-mismatch no-dma one-frame
  jammed)
set(reasons ${refusals} ${failures} load-error crash timeout)
set(rungs loads draws changes sound responds)

# A BIOS is 4 KiB or 16 KiB mapped to end at $FFFF, and its reset vector,
# the last bytes but two, must point inside it (A7800-SYSTEM section 7); the
# same rule as src/instance.c.
execute_process(COMMAND ${CMAKE_COMMAND} -E cat ${BIOS} RESULT_VARIABLE bios_rc
  OUTPUT_QUIET ERROR_QUIET)
set(bios_ok FALSE)
if(bios_rc STREQUAL "0")
  file(SIZE ${BIOS} bios_size)
  if(bios_size EQUAL 4096 OR bios_size EQUAL 16384)
    math(EXPR bios_at "${bios_size} - 4")
    file(READ ${BIOS} bios_vector OFFSET ${bios_at} LIMIT 2 HEX)
    string(SUBSTRING "${bios_vector}" 0 2 bios_lo)
    string(SUBSTRING "${bios_vector}" 2 2 bios_hi)
    math(EXPR bios_reset "0x${bios_hi}${bios_lo}")
    math(EXPR bios_floor "65536 - ${bios_size}")
    if(bios_reset GREATER_EQUAL bios_floor)
      set(bios_ok TRUE)
    endif()
  endif()
endif()
if(NOT bios_ok)
  message(FATAL_ERROR "local: the BIOS is unreadable or invalid")
endif()

# The output is probed before any evaluation. file(WRITE) runs only after
# this passes, so CMake's own error text, which names the path, never
# reaches the log. A relative OUT is taken from the working directory. A ';'
# in OUT would split it into two paths, so it is refused first, and touch
# succeeds on a directory, so a directory OUT is refused too.
if("${OUT}" MATCHES ";")
  message(FATAL_ERROR "local: cannot write the counts file")
endif()
cmake_path(ABSOLUTE_PATH OUT NORMALIZE)
cmake_path(GET OUT FILENAME out_name)
if(out_name STREQUAL "" OR IS_DIRECTORY "${OUT}")
  message(FATAL_ERROR "local: cannot write the counts file")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E touch "${OUT}" RESULT_VARIABLE out_rc
  OUTPUT_QUIET ERROR_QUIET)
if(NOT out_rc STREQUAL "0")
  message(FATAL_ERROR "local: cannot write the counts file")
endif()

# The population: every row whose id has no "/". The ledger's fields hold no
# comma, quote or newline; a predicate's ";why=" is kept from list splitting
# as a placeholder. A row's key is its first chip's SHA-1.
file(READ ${LEDGER} text)
string(REPLACE ";" "<semicolon>" text "${text}")
string(REGEX REPLACE "\n$" "" text "${text}")
string(REPLACE "\n" ";" lines "${text}")
list(POP_FRONT lines header)
set(ids "")
foreach(line IN LISTS lines)
  string(REPLACE "," ";" f "${line}")
  list(GET f 0 id)
  if(id MATCHES "/")
    continue()
  endif()
  list(GET f 2 raw)
  list(GET f 9 predicate)
  list(GET f 10 status)
  list(APPEND ids ${id})
  set(row_predicate_${id} "${predicate}")
  set(row_status_${id} absent)
  set(row_key_${id} "")
  set(row_stage_${id} -)
  set(row_reason_${id} -)
  # The grammar predicate.c accepts, checked here so that a ledger fault stops
  # the run rather than reading as one file's load error.
  set(valid FALSE)
  if(predicate MATCHES "^(title|boots)@0*([1-9][0-9]*)(=[0-9a-f-]+)?(<semicolon>why=.*)?$")
    set(kind ${CMAKE_MATCH_1})
    set(frames ${CMAKE_MATCH_2})
    string(REGEX REPLACE "^=" "" hash "${CMAKE_MATCH_3}")
    string(LENGTH "${frames}" digits)
    string(LENGTH "${hash}" hash_length)
    if(digits LESS_EQUAL 6 AND frames LESS_EQUAL 100000 AND
        ((kind STREQUAL "boots" AND hash STREQUAL "") OR
         (kind STREQUAL "title" AND (hash STREQUAL "-" OR
          (hash_length EQUAL 64 AND hash MATCHES "^[0-9a-f]+$")))))
      set(valid TRUE)
    endif()
  endif()
  if(NOT valid)
    message(FATAL_ERROR "local: ${id}: the predicate is malformed")
  endif()
  string(REGEX MATCH "^[^+]*" key "${raw}")
  if(NOT status STREQUAL "skipped" AND key MATCHES "^[0-9a-f]+$")
    string(LENGTH "${key}" key_length)
    if(key_length EQUAL 40)
      if(DEFINED key_id_${key})
        message(FATAL_ERROR "local: ${key_id_${key}} and ${id} share one chip SHA-1")
      endif()
      set(key_id_${key} ${id})
      set(row_key_${id} ${key})
    endif()
  endif()
endforeach()
list(LENGTH ids total)

# The program has to run at all: without files --identify is a usage error.
execute_process(COMMAND ${EMULATOR} ${PREDICATE} --identify
  OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE preflight_rc TIMEOUT ${BOUND})
if(NOT preflight_rc STREQUAL "2")
  message(FATAL_ERROR "local: the predicate program cannot run")
endif()

# One bounded predicate process; sets run_rc and run_out in the caller.
# Its streams are never printed.
function(run)
  execute_process(COMMAND ${EMULATOR} ${PREDICATE} ${ARGN}
    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r TIMEOUT ${BOUND})
  set(run_rc "${r}" PARENT_SCOPE)
  set(run_out "${o}" PARENT_SCOPE)
endfunction()

# Sets verdict in the caller from how run ended: ok when it exited 0 with its
# ok line, otherwise a reason. Exit 0 or 1 without its line is a crash (a
# sanitizer exits 1).
function(classify ok)
  string(REPLACE "\r" "" text "\n${run_out}\n")
  set(code "")
  set(known "")
  if(run_rc STREQUAL "0" AND text MATCHES "\n${ok}\n")
    set(verdict ok PARENT_SCOPE)
    return()
  elseif(run_rc STREQUAL "1" AND text MATCHES "\nfail ([^ \n]+)")
    set(code "${CMAKE_MATCH_1}")
    set(known ${failures})
  elseif(run_rc STREQUAL "3" AND text MATCHES "\nrefused ([^ \n]+)")
    set(code "${CMAKE_MATCH_1}")
    set(known ${refusals})
  elseif(run_rc STREQUAL "2")
    set(verdict load-error PARENT_SCOPE)
    return()
  elseif(run_rc MATCHES "timeout")
    set(verdict timeout PARENT_SCOPE)
    return()
  else()
    set(verdict crash PARENT_SCOPE)
    return()
  endif()
  if(NOT code IN_LIST known)
    message(FATAL_ERROR "local: the predicate program reported an unknown reason")
  endif()
  set(verdict ${code} PARENT_SCOPE)
endfunction()

# Identifies the files of ARGN in one process; sets keys (one per file) and
# failed (empty, or the reason the process gave no usable answer) in the
# caller.
function(identify)
  run(--identify ${ARGN})
  string(REPLACE "\r" "" text "${run_out}")
  string(STRIP "${text}" text)
  string(REPLACE "\n" ";" text "${text}")
  list(LENGTH text key_count)
  set(reason "")
  if(run_rc STREQUAL "2")
    set(reason load-error)
  elseif(run_rc MATCHES "timeout")
    set(reason timeout)
  elseif(NOT run_rc STREQUAL "0" OR NOT key_count EQUAL ARGC)
    set(reason crash)
  else()
    foreach(key IN LISTS text)
      string(LENGTH "${key}" key_length)
      if(NOT key STREQUAL "-" AND NOT (key_length EQUAL 40 AND key MATCHES "^[0-9a-f]+$"))
        set(reason crash)
      endif()
    endforeach()
  endif()
  set(keys "${text}" PARENT_SCOPE)
  set(failed "${reason}" PARENT_SCOPE)
endfunction()

# The regular files of DIR that the core can read, in sorted order. Links and
# unreadable entries are counted, never read or named (files.cmake).
compat_files(local files unread "${DIR}")

# Identify them in batches. A batch that fails is taken one file at a time, so
# the faulty file gets a reason and the others keep their keys.
list(LENGTH files file_count)
set(file_keys "")
set(at 0)
while(at LESS file_count)
  math(EXPR left "${file_count} - ${at}")
  if(left GREATER 64)
    set(left 64)
  endif()
  list(SUBLIST files ${at} ${left} batch)
  identify(${batch})
  if(failed STREQUAL "")
    list(APPEND file_keys ${keys})
  else()
    foreach(file IN LISTS batch)
      identify("${file}")
      if(failed STREQUAL "")
        list(APPEND file_keys ${keys})
      else()
        list(APPEND file_keys ${failed})
      endif()
    endforeach()
  endif()
  math(EXPR at "${at} + ${left}")
endwhile()

# The first file of a row's key is the row's file and later ones are
# duplicates. A file that identification gave no key for is counted apart, as
# it may be a row's. Every other file is outside the rows and is counted once:
# as refused when a one-frame load check could not load it, otherwise as identified (a cartridge-list match) or unlisted.
set(row_files 0)
set(duplicates 0)
set(identified 0)
set(unlisted 0)
set(refused 0)
set(outside_frame_error 0)
set(outside_reasons ${refusals} load-error crash timeout)
foreach(reason IN LISTS outside_reasons)
  set(outside_count_${reason} 0)
endforeach()
set(faults load-error crash timeout)
set(unidentified 0)
foreach(reason IN LISTS faults)
  set(unidentified_${reason} 0)
endforeach()
foreach(pair IN ZIP_LISTS files file_keys)
  set(key "${pair_1}")
  if(DEFINED key_id_${key})
    if(DEFINED key_file_${key})
      math(EXPR duplicates "${duplicates} + 1")
    else()
      set(key_file_${key} "${pair_0}")
      math(EXPR row_files "${row_files} + 1")
    endif()
    continue()
  endif()
  if(key IN_LIST faults)
    math(EXPR unidentified "${unidentified} + 1")
    math(EXPR unidentified_${key} "${unidentified_${key}} + 1")
    continue()
  endif()
  run("${pair_0}" boots@1)
  classify("pass( frame [0-9]+)?")
  # The image loaded, so it stays identified or unlisted; this is the only run
  # it gets, so the failed frame is counted here or nowhere.
  if(verdict STREQUAL "frame-error")
    math(EXPR outside_frame_error "${outside_frame_error} + 1")
  endif()
  if(verdict IN_LIST outside_reasons)
    math(EXPR refused "${refused} + 1")
    math(EXPR outside_count_${verdict} "${outside_count_${verdict}} + 1")
  elseif(key STREQUAL "-")
    math(EXPR unlisted "${unlisted} + 1")
  else()
    math(EXPR identified "${identified} + 1")
  endif()
endforeach()
math(EXPR counted "${row_files} + ${duplicates} + ${identified} + ${unlisted} + ${refused} + ${unidentified}")
if(NOT counted EQUAL file_count)
  message(FATAL_ERROR "local: file counts do not add up")
endif()

# Judge each present row: it passes only when the fast boot and the BIOS path
# both pass. Its reason is the first failure of the fast boot, the BIOS path
# and the ladder, so a passing row may carry a ladder reason.
set(present 0)
foreach(id IN LISTS ids)
  set(key "${row_key_${id}}")
  if(key STREQUAL "" OR NOT DEFINED key_file_${key})
    continue()
  endif()
  math(EXPR present "${present} + 1")
  string(REPLACE "<semicolon>" "\;" predicate "${row_predicate_${id}}")
  set(row_status_${id} fail)
  run("${key_file_${key}}" "${predicate}")
  classify("pass( frame [0-9]+)?")
  set(fast ${verdict})
  if(fast STREQUAL "ok")
    run("${key_file_${key}}" "${predicate}" --bios "${BIOS}")
    classify("pass( frame [0-9]+)?")
    if(verdict STREQUAL "ok")
      set(row_status_${id} pass)
    endif()
  endif()
  if(NOT verdict STREQUAL "ok")
    set(row_reason_${id} ${verdict})
  endif()
  if(fast IN_LIST refusals)
    continue()
  endif()
  run(--ladder "${key_file_${key}}")
  string(REPLACE "\r" "" text "\n${run_out}\n")
  classify(done)
  if(NOT verdict STREQUAL "ok" AND row_reason_${id} STREQUAL "-")
    set(row_reason_${id} ${verdict})
  endif()
  set(stage "")
  foreach(rung IN LISTS rungs)
    if(text MATCHES "\nrung ${rung}\n")
      list(APPEND stage ${rung})
    endif()
  endforeach()
  if(NOT stage STREQUAL "")
    list(JOIN stage "+" row_stage_${id})
  endif()
endforeach()

# Every row is written, sorted by id then predicate as pin.cmake does.
set(rows "")
set(pass 0)
set(fail 0)
foreach(rung IN LISTS rungs)
  set(rung_count_${rung} 0)
endforeach()
foreach(reason IN LISTS reasons)
  set(reason_count_${reason} 0)
endforeach()
foreach(id IN LISTS ids)
  if(row_status_${id} STREQUAL "pass")
    math(EXPR pass "${pass} + 1")
  elseif(row_status_${id} STREQUAL "fail")
    math(EXPR fail "${fail} + 1")
  endif()
  if(NOT row_stage_${id} STREQUAL "-")
    string(REPLACE "+" ";" stage "${row_stage_${id}}")
    foreach(rung IN LISTS stage)
      math(EXPR rung_count_${rung} "${rung_count_${rung}} + 1")
    endforeach()
  endif()
  set(reason ${row_reason_${id}})
  if(NOT reason STREQUAL "-")
    math(EXPR reason_count_${reason} "${reason_count_${reason}} + 1")
  endif()
  list(APPEND rows "${id} ${row_predicate_${id}}\t${id},${row_predicate_${id}},${row_status_${id}},${row_stage_${id}},${reason}")
endforeach()
list(SORT rows)
list(TRANSFORM rows REPLACE "^[^\t]*\t" "")
list(LENGTH rows row_count)
if(NOT row_count EQUAL total)
  message(FATAL_ERROR "local: wrote ${row_count} rows, not ${total}")
endif()
list(JOIN rows "\n" body)
string(REPLACE "<semicolon>" ";" body "id,predicate,status,stage,reason\n${body}\n")
file(WRITE ${OUT} "${body}")
file(READ ${OUT} written)
if(NOT written STREQUAL body)
  message(FATAL_ERROR "local: cannot write the counts file")
endif()

# The commit and whether the tree is clean, with git's streams captured.
execute_process(COMMAND git -C ${ROOT} rev-parse --short=12 HEAD
  OUTPUT_VARIABLE commit ERROR_QUIET RESULT_VARIABLE git_rc OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND git -C ${ROOT} status --porcelain --untracked-files=no
  OUTPUT_VARIABLE changes ERROR_QUIET RESULT_VARIABLE status_rc OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT git_rc STREQUAL "0" OR NOT commit MATCHES "^[0-9a-f]+$")
  set(commit unknown)
endif()
set(tree clean)
if(NOT status_rc STREQUAL "0" OR NOT changes STREQUAL "")
  set(tree dirty)
endif()
math(EXPR absent "${total} - ${present}")
message(STATUS "local: ${unread} files unread (links or unreadable)")
message(STATUS "local: outside rows: ${identified} identified, ${unlisted} unlisted, ${refused} refused, ${duplicates} duplicate, ${files_oversize} oversize, ${files_empty} empty")
foreach(reason IN LISTS outside_reasons)
  if(outside_count_${reason} GREATER 0)
    message(STATUS "local: outside refused ${reason}: ${outside_count_${reason}}")
  endif()
endforeach()
if(outside_frame_error GREATER 0)
  message(STATUS "local: outside frame-error: ${outside_frame_error}")
endif()
foreach(reason IN LISTS faults)
  if(unidentified_${reason} GREATER 0)
    message(STATUS "local: unidentified ${reason}: ${unidentified_${reason}}")
  endif()
endforeach()
set(line "local: rungs")
foreach(rung IN LISTS rungs)
  string(APPEND line " ${rung}=${rung_count_${rung}}")
endforeach()
message(STATUS "${line}")
foreach(reason IN LISTS reasons)
  if(reason_count_${reason} GREATER 0)
    message(STATUS "local: reason ${reason}: ${reason_count_${reason}}")
  endif()
endforeach()
message(STATUS "local: ${present} of ${total} present, ${pass} pass, ${fail} fail, ${absent} absent, commit=${commit} tree=${tree}")
