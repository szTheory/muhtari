# The local driver (local.cmake) on public bytes only. Run with -P:
#   cmake -DPREDICATE=<muhtari-test-predicate-testdb> -DLOCAL=<local.cmake>
#     -DBIOS=<openbios.bin> -DBUILT=<built dir> -DPROBE=<muhtari-test-images dir>
#     -DWORK=<scratch dir> -DROOT=<source tree> -DBOUND=<seconds>
#     [-DEMULATOR=<wrapper>] -P local_fixture.cmake
# BOUND is the per-process bound of the drives that inject a hang.
# Every drive reaches the predicate through local_inject.cmake, which adds the
# crashes and canned results no owned image produces.
# Faults this prevents: a private run that counts a row present that is not,
# or the reverse, that stops at a file that crashes, hangs or fails to load
# where it should record it and go on, that names the wrong reason, that
# passes on a bad BIOS, a malformed predicate or an unwritable output (beneath
# a file, holding a semicolon or naming a directory), that treats a name CMake
# lists cannot carry as a file, or that prints a path, a file name or an image
# hash.
# The files are the test list's stripped sample (twice, with and without a
# header, one under a name with balanced brackets), an image the list
# identifies and the core refuses, a file above the image maximum, a text
# file, a dangling link, a valid link and a file the running user cannot read;
# the loader's owned seed images for each refusal the files can show, one
# listed and one unlisted image outside the rows, and an empty file.
# The same rule runs under the "library" prefix on three of those directories
# (the library preset's configure-time scans use it), and library.cmake's own
# source is checked for the two scans that must go through it.
foreach(var PREDICATE LOCAL BIOS BUILT PROBE WORK ROOT BOUND)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "local fixture: -D${var} is required")
  endif()
endforeach()
get_filename_component(compat_dir ${LOCAL} DIRECTORY)
set(wrapped ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_LIST_DIR}/local_inject.cmake --)
set(ENV{MUHTARI_INJECT_EMULATOR} "${EMULATOR}")
file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK}/dir)
file(SHA1 ${BUILT}/simple/simple.bas.bin simple_sha)
file(SHA1 ${PROBE}/not-a-cartridge-4k refused_sha)
file(COPY ${BUILT}/simple/simple.bas.bin ${BUILT}/simple/simple.bas.a78 ${PROBE}/not-a-cartridge-4k
  DESTINATION ${WORK}/dir)
string(REPEAT "x" 1048705 big)
file(WRITE ${WORK}/dir/big.rom "${big}")
file(WRITE ${WORK}/dir/notes.txt "not a cartridge\n")
# A space sorts before a dot, so this copy is the file the row is read from.
file(COPY_FILE ${BUILT}/simple/simple.bas.a78 "${WORK}/dir/simple [!].a78")
# A link is counted unread and never followed, dangling or not.
set(unread_want 0)
set(links_note "")
file(CREATE_LINK "${WORK}/missing.a78" "${WORK}/dir/gone.a78" RESULT gone_rc SYMBOLIC)
file(CREATE_LINK "${WORK}/dir/notes.txt" "${WORK}/dir/alias.a78" RESULT alias_rc SYMBOLIC)
if(gone_rc STREQUAL "0" AND alias_rc STREQUAL "0")
  math(EXPR unread_want "${unread_want} + 2")
elseif(CMAKE_HOST_WIN32)
  file(REMOVE "${WORK}/dir/gone.a78" "${WORK}/dir/alias.a78")
  set(links_note "local fixture: links not created on this host")
else()
  message(FATAL_ERROR "local fixture: cannot create a symbolic link")
endif()
# A write-only file is unreadable to the user who owns it, and file(SIZE) on it
# prints its full path. A user who ignores the mode bits (root) or a host with
# no read bit (Windows) reads it like any other file.
file(WRITE "${WORK}/dir/locked.a78" "locked file\n")
file(CHMOD "${WORK}/dir/locked.a78" PERMISSIONS OWNER_WRITE)
set(locked_note "")
if(IS_READABLE "${WORK}/dir/locked.a78")
  set(locked_note "local fixture: the write-only file is readable on this host")
else()
  math(EXPR unread_want "${unread_want} + 1")
endif()
file(WRITE ${WORK}/bios3 "abc")
file(WRITE ${WORK}/afile "")


# A BIOS the core accepts (its reset vector, $F0F0, points inside it) that
# never hands off to the cartridge.
string(ASCII 240 filler)
string(REPEAT "${filler}" 4096 stuck_bios)
file(WRITE ${WORK}/stuck.bios "${stuck_bios}")
file(SIZE ${WORK}/stuck.bios stuck_size)
if(NOT stuck_size EQUAL 4096)
  message(FATAL_ERROR "local fixture: the stuck BIOS is ${stuck_size} bytes, not 4096")
endif()

# The rows' keys, as the program under test names the files.
execute_process(COMMAND ${EMULATOR} ${PREDICATE} --identify ${BUILT}/simple/simple.bas.a78
    ${PROBE}/mirrored-32k ${PROBE}/two-chip-48k ${PROBE}/activision-om
    ${PROBE}/not-a-cartridge-4k
  OUTPUT_VARIABLE keys RESULT_VARIABLE keys_rc)
string(STRIP "${keys}" keys)
string(REGEX REPLACE "\r?\n" ";" keys "${keys}")
list(LENGTH keys key_count)
if(NOT keys_rc STREQUAL "0" OR NOT key_count EQUAL 5 OR "-" IN_LIST keys)
  message(FATAL_ERROR "local fixture: the probe files are not identified")
endif()
list(GET keys 0 simple_key)
list(GET keys 1 mirrored_key)
list(GET keys 2 two_chip_key)
list(GET keys 3 activision_key)
list(GET keys 4 refused_key)

# The committed simple row must never run here: a softlist run leaves every
# id with a "/" alone.
file(STRINGS ${ROOT}/tests/compat/ledger.csv ledger_header LIMIT_COUNT 1)
file(STRINGS ${ROOT}/tests/compat/ledger.csv owned REGEX "^7800basic-0[.]41/simple,")

# Writes a fixture ledger of rows "id|sha|predicate" after the absent row.
function(write_rows name)
  set(text "${ledger_header}\n${owned}\n")
  string(APPEND text
    "fixtureabsent,Fixture absent,-,-,-,-,linear,NTSC,-,boots@120,unknown,local,-,-,-,-\n")
  foreach(row IN LISTS ARGN)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 id)
    list(GET row 1 sha)
    list(GET row 2 predicate)
    string(APPEND text
      "${id},Fixture,${sha},-,-,-,linear,NTSC,-,${predicate},unknown,local,-,-,-,-\n")
  endforeach()
  file(WRITE ${WORK}/${name}.csv "${text}")
endfunction()

# Nothing private may appear in the text: no file name, path or image hash.
function(expect_private name text)
  foreach(secret simple.bas not-a-cartridge mirrored-32k two-chip activision-om linear-v3
      bad-magic header-only 2600-4k bankset-a8 audio-ym gone.a78 alias.a78 locked.a78 big.rom
      empty.bin notes.txt stuck.bios blank-changing-16k "[!]" titles.zip escape.zip
      duplicate.zip oversize.zip big-member.bin archive-members archive-helper archive-dir
      case.zip case-dir Simple.bas.a78
      bad-archive outside.bin ${WORK} ${PROBE} ${BUILT}
      ${simple_sha} ${refused_sha} ${simple_key} ${mirrored_key} ${two_chip_key}
      ${activision_key} ${refused_key})
    string(FIND "${text}" "${secret}" at)
    if(NOT at EQUAL -1)
      message(FATAL_ERROR "local fixture: ${name}: a file name, a path or a hash is shown")
    endif()
  endforeach()
endfunction()

# A hang outlasts the bound by a few seconds and then ends by itself.
math(EXPR hang_seconds "${BOUND} + 3")

# Canned "ladder done", for drives that assert nothing about rungs.
set(stub "--ladder|line|done|0")

# Runs the driver once, from WORK, on drive_dir with the injection rules and,
# when bound is set, that per-process bound; sets out, rc and csv in the
# caller.
set(drive_dir ${WORK}/dir)
set(rules "${stub}")
set(bound "")
function(drive name ledger bios outfile)
  set(ENV{MUHTARI_INJECT_RULES} "${rules}")
  set(bound_arg "")
  if(NOT bound STREQUAL "")
    set(bound_arg -DBOUND=${bound})
  endif()
  execute_process(COMMAND ${CMAKE_COMMAND} -DLEDGER=${WORK}/${ledger}.csv -DPREDICATE=${PREDICATE}
      -DBIOS=${bios} "-DDIR=${drive_dir}" "-DOUT=${outfile}" -DROOT=${ROOT} "-DEMULATOR=${wrapped}"
      ${bound_arg} -P ${LOCAL}
    WORKING_DIRECTORY ${WORK}
    OUTPUT_VARIABLE o ERROR_VARIABLE o RESULT_VARIABLE r)
  expect_private(${name} "${o}")
  # Every "local:" line is a counts line or one of the named faults.
  string(REPLACE "\n" ";" o_lines "${o}")
  foreach(line IN LISTS o_lines)
    if(line MATCHES "local:" AND NOT line MATCHES
        "^(-- )?local: [0-9]+ of [0-9]+ present, [0-9]+ pass, [0-9]+ fail, [0-9]+ absent, commit=[0-9a-f]+ tree=(clean|dirty)$"
        AND NOT line MATCHES "^(-- )?local: [0-9]+ files unread \\(links or unreadable\\)$"
        AND NOT line MATCHES
        "^(-- )?local: rungs loads=[0-9]+ draws=[0-9]+ changes=[0-9]+ sound=[0-9]+ responds=[0-9]+$"
        AND NOT line MATCHES "^(-- )?local: reason [a-z0-9-]+: [0-9]+$"
        AND NOT line MATCHES "^(-- )?local: outside refused [a-z0-9-]+: [0-9]+$"
        AND NOT line MATCHES "^(-- )?local: outside frame-error: [0-9]+$"
        AND NOT line MATCHES "^(-- )?local: unidentified [a-z-]+: [0-9]+$"
        AND NOT line MATCHES
        "^(-- )?local: outside rows: [0-9]+ identified, [0-9]+ unlisted, [0-9]+ refused, [0-9]+ duplicate, [0-9]+ oversize, [0-9]+ empty$"
        AND NOT line MATCHES
        "^(-- )?local: archives: [0-9]+ found, [0-9]+ members, [0-9]+ refused$"
        AND NOT line MATCHES "^(-- )?local: archive refused [a-z0-9-]+: [0-9]+$"
        AND NOT line MATCHES
        "^(-- )?local: archive members: [0-9]+ identified, [0-9]+ unlisted, [0-9]+ refused, [0-9]+ duplicate, [0-9]+ oversize, [0-9]+ empty$"
        AND NOT line MATCHES "^(-- )?local: archive member frame-error: [0-9]+$"
        AND NOT line MATCHES
        "^ *local: (the BIOS is unreadable or invalid|cannot write the counts file|fixturepresent: the predicate is malformed|the predicate program cannot run|the predicate program reported an unknown reason|a file name holds an unmatched bracket or a semicolon|the directory name holds a bracket, wildcard or semicolon|cannot extract archive members)$")
      message(FATAL_ERROR "local fixture: ${name}: unexpected line: ${line}")
    endif()
  endforeach()
  set(written "")
  if(EXISTS "${WORK}/${name}.out.csv")
    file(READ "${WORK}/${name}.out.csv" written)
    expect_private(${name} "${written}")
  endif()
  set(out "${o}" PARENT_SCOPE)
  set(rc "${r}" PARENT_SCOPE)
  set(csv "${written}" PARENT_SCOPE)
endfunction()

function(expect_line name line)
  if(NOT out MATCHES "(^|\n)-- ${line}\n")
    message(FATAL_ERROR "local fixture: ${name}: no line \"${line}\"\n${out}")
  endif()
endfunction()

function(expect_no_line name pattern)
  if(out MATCHES "${pattern}")
    message(FATAL_ERROR "local fixture: ${name}: a line matches \"${pattern}\"\n${out}")
  endif()
endfunction()

# The outside-rows line, then "CODE: N" for each refusal code of ARGN and no
# other.
function(expect_outside name identified unlisted refused duplicate oversize empty)
  expect_line(${name}
    "local: outside rows: ${identified} identified, ${unlisted} unlisted, ${refused} refused, ${duplicate} duplicate, ${oversize} oversize, ${empty} empty")
  string(REGEX MATCHALL "local: outside refused [a-z0-9-]+: [0-9]+" got "${out}")
  list(TRANSFORM got REPLACE "^local: outside refused " "")
  if(NOT got STREQUAL "${ARGN}")
    message(FATAL_ERROR "local fixture: ${name}: outside refusals are \"${got}\", not \"${ARGN}\"")
  endif()
endfunction()

# The run finished, with these counts, and the counts file holds these rows.
function(expect_counts name present total pass fail)
  if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "local fixture: ${name}: exit ${rc}, not 0\n${out}")
  endif()
  math(EXPR absent "${total} - ${present}")
  expect_line(${name}
    "local: ${present} of ${total} present, ${pass} pass, ${fail} fail, ${absent} absent, commit=[0-9a-f]+ tree=(clean|dirty)")
  expect_line(${name} "local: ${unread_want} files unread \\(links or unreadable\\)")
  list(JOIN ARGN "\n" rows)
  set(want "id,predicate,status,stage,reason\n${rows}\n")
  if(NOT csv STREQUAL want)
    message(FATAL_ERROR "local fixture: ${name}: the counts file differs\n${csv}")
  endif()
endfunction()

function(expect_fault name message_text)
  if(rc STREQUAL "0")
    message(FATAL_ERROR "local fixture: ${name}: a harness fault exited 0\n${out}")
  endif()
  if(NOT out MATCHES "\n  local: ${message_text}\n")
    message(FATAL_ERROR "local fixture: ${name}: no \"local: ${message_text}\"\n${out}")
  endif()
endfunction()

set(absent_row "fixtureabsent,boots@120,absent,-,-")

# 1. One present row that passes, one absent; the files above the maximum,
#    of no cartridge and of a second name for one image change no row. The
#    ladder runs for real.
write_rows(base "fixturepresent|${simple_key}|boots@120")
set(rules "")
drive(base base ${BIOS} ${WORK}/base.out.csv)
set(rules "${stub}")
expect_counts(base 1 2 1 0 "${absent_row}"
  "fixturepresent,boots@120,pass,loads+draws+changes+responds,-")
expect_line(base "local: rungs loads=1 draws=1 changes=1 sound=0 responds=1")
set(base_refused 2)
if(NOT locked_note STREQUAL "")
  math(EXPR base_refused "${base_refused} + 1")
endif()
expect_outside(base 0 0 ${base_refused} 2 1 0 "invalid-image: ${base_refused}")
expect_no_line(base "local: reason ")
# The line itself, so the log shows what the base run counted as unread.
string(REGEX MATCH "local: [0-9]+ files unread \\(links or unreadable\\)" unread_line "${out}")
message(STATUS "${unread_line}")

# 2. The present row's predicate fails: a verdict, not a fault, and the row is
#    still laddered, for real.
set(zeros 0000000000000000000000000000000000000000000000000000000000000000)
write_rows(failing "fixturepresent|${simple_key}|title@120=${zeros}")
set(rules "")
drive(failing failing ${BIOS} ${WORK}/failing.out.csv)
set(rules "${stub}")
expect_counts(failing 1 2 0 1 "${absent_row}"
  "fixturepresent,title@120=${zeros},fail,loads+draws+changes+responds,title-mismatch")
expect_line(failing "local: reason title-mismatch: 1")

# 3. The row is keyed to an image the list identifies and the loader
#    refuses: the verdict on that file, which is not laddered.
write_rows(refused "fixturepresent|${refused_key}|boots@120")
set(rules "not-a-cartridge-4k,--ladder|line|rung loads|0" "${stub}")
drive(refused refused ${BIOS} ${WORK}/refused.out.csv)
set(rules "${stub}")
expect_counts(refused 1 2 0 1 "${absent_row}" "fixturepresent,boots@120,fail,-,invalid-image")
expect_line(refused "local: reason invalid-image: 1")

# 4. A row whose evaluation crashes is named by its code, and the next row is
#    still judged and laddered.
file(MAKE_DIRECTORY ${WORK}/two)
file(COPY ${BUILT}/simple/simple.bas.a78 ${PROBE}/mirrored-32k DESTINATION ${WORK}/two)
write_rows(continue "fixturecrash|${mirrored_key}|boots@120"
  "fixturepresent|${simple_key}|boots@120")
set(drive_dir ${WORK}/two)
set(rules "mirrored-32k,boots@120|crash" "mirrored-32k,--ladder|crash")
drive(continue continue ${BIOS} ${WORK}/continue.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
set(unread_saved ${unread_want})
set(unread_want 0)
expect_counts(continue 2 3 1 1 "${absent_row}" "fixturecrash,boots@120,fail,-,crash"
  "fixturepresent,boots@120,pass,loads+draws+changes+responds,-")
set(unread_want ${unread_saved})
expect_line(continue "local: reason crash: 1")

# 5. A BIOS the core cannot use is named before any evaluation.
drive(bios base ${WORK}/bios3 ${WORK}/bios.out.csv)
expect_fault(bios "the BIOS is unreadable or invalid")

# 6. A predicate outside the accepted grammar stops the run, naming the id.
write_rows(malformed "fixturepresent|${simple_key}|boots@0")
drive(malformed malformed ${BIOS} ${WORK}/malformed.out.csv)
expect_fault(malformed "fixturepresent: the predicate is malformed")

# 7. An output beneath a regular file is a harness fault.
drive(output base ${BIOS} ${WORK}/afile/local.csv)
expect_fault(output "cannot write the counts file")

# 8. A file name with a ';' is a name CMake lists cannot carry.
file(MAKE_DIRECTORY ${WORK}/semi)
file(WRITE "${WORK}/semi/a;b.bin" "x")
set(drive_dir ${WORK}/semi)
drive(semi base ${BIOS} ${WORK}/semi.out.csv)
expect_fault(semi "a file name holds an unmatched bracket or a semicolon")

# 9. An unmatched '[' merges the names that follow it.
file(MAKE_DIRECTORY ${WORK}/bracket)
file(WRITE "${WORK}/bracket/b [x.bin" "x")
file(WRITE "${WORK}/bracket/c.bin" "x")
set(drive_dir ${WORK}/bracket)
drive(bracket base ${BIOS} ${WORK}/bracket.out.csv)
expect_fault(bracket "a file name holds an unmatched bracket or a semicolon")

# 10. A directory name with a bracket stops the scan before any glob.
file(MAKE_DIRECTORY "${WORK}/dir[x")
set(drive_dir "${WORK}/dir[x")
drive(dirname base ${BIOS} ${WORK}/dirname.out.csv)
expect_fault(dirname "the directory name holds a bracket, wildcard or semicolon")
# The same for a glob wildcard: the name is refused before any glob, so the
# directory need not exist (and '*' and '?' are not valid names on Windows).
foreach(wild "dir*x" "dir?x")
  set(drive_dir "${WORK}/${wild}")
  drive(wild base ${BIOS} ${WORK}/wild.out.csv)
  expect_fault(wild "the directory name holds a bracket, wildcard or semicolon")
endforeach()
set(drive_dir ${WORK}/dir)

# 11. A relative OUT is taken from the working directory.
file(MAKE_DIRECTORY ${WORK}/sub)
drive(sub/relative base ${BIOS} sub/relative.out.csv)
expect_counts(sub/relative 1 2 1 0 "${absent_row}" "fixturepresent,boots@120,pass,-,-")

# 12. A ';' in OUT would split the string-joined steps into a second path.
drive(semiout base ${BIOS} "${WORK}/victim;x/out.csv")
expect_fault(semiout "cannot write the counts file")

# 13. An OUT that is a directory is refused before any row is judged.
file(MAKE_DIRECTORY ${WORK}/outdir)
drive(outdir base ${BIOS} ${WORK}/outdir)
expect_fault(outdir "cannot write the counts file")

# 14. Every failure the owned images produce, on real output: each row is
#     keyed to its own image, and the passing one comes last.
file(MAKE_DIRECTORY ${WORK}/rows)
file(COPY ${BUILT}/simple/simple.bas.a78 ${PROBE}/mirrored-32k ${PROBE}/two-chip-48k
  ${PROBE}/activision-om ${PROBE}/not-a-cartridge-4k DESTINATION ${WORK}/rows)
set(drive_dir ${WORK}/rows)
set(unread_want 0)
write_rows(real
  "a-no-dma|${mirrored_key}|boots@120"
  "b-unpinned|${two_chip_key}|title@120=-"
  "c-mismatch|${activision_key}|title@120=${zeros}"
  "d-refused|${refused_key}|boots@120"
  "e-one-frame|${simple_key}|boots@6")
drive(real real ${BIOS} ${WORK}/real.out.csv)
expect_counts(real 5 6 0 5 "a-no-dma,boots@120,fail,-,no-dma"
  "b-unpinned,title@120=-,fail,-,title-unpinned"
  "c-mismatch,title@120=${zeros},fail,-,title-mismatch"
  "d-refused,boots@120,fail,-,invalid-image"
  "e-one-frame,boots@6,fail,-,one-frame" "${absent_row}")
foreach(code no-dma title-unpinned title-mismatch invalid-image one-frame)
  expect_line(real "local: reason ${code}: 1")
endforeach()
expect_outside(real 0 0 0 0 0 0)

# 15. A BIOS that never hands off: the fast boot passes and the BIOS path
#     fails.
set(drive_dir ${WORK}/dir)
set(unread_want ${unread_saved})
drive(stuck base ${WORK}/stuck.bios ${WORK}/stuck.out.csv)
expect_counts(stuck 1 2 0 1 "${absent_row}" "fixturepresent,boots@120,fail,-,no-handoff")
expect_line(stuck "local: reason no-handoff: 1")

# The program itself, on an image a BIOS takes for a 2600 one.
execute_process(COMMAND ${EMULATOR} ${PREDICATE} ${PROBE}/absolute boots@120 --bios ${BIOS}
  OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
if(NOT r STREQUAL "1" OR NOT o MATCHES "^fail frame-error ")
  message(FATAL_ERROR "local fixture: frame-error: the program did not report it (${r}: ${o})")
endif()

# A title that loads, changes frames and never draws a non-uniform one was
# accepted by the old boots@ predicate. no-draw is reached only after no-dma,
# one-frame and jammed, so this failure proves the old conditions all held.
execute_process(COMMAND ${EMULATOR} ${PREDICATE} ${PROBE}/blank-changing-16k boots@120
  OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
if(NOT r STREQUAL "1" OR NOT o MATCHES "^fail no-draw by frame ")
  message(FATAL_ERROR
    "local fixture: the blank-but-changing title was not refused as no-draw (${r}: ${o}${e})")
endif()
execute_process(COMMAND ${EMULATOR} ${PREDICATE} --ladder ${PROBE}/blank-changing-16k
  OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
if(NOT r STREQUAL "0" OR NOT o MATCHES "rung loads" OR NOT o MATCHES "rung changes"
   OR o MATCHES "rung draws")
  message(FATAL_ERROR
    "local fixture: the blank-but-changing title did not load and change without drawing")
endif()

# The driver counts an injected no-draw row as its own reason, not an unknown
# one, and the stub ladder leaves its stage empty.
write_rows(no-draw "fixturepresent|${simple_key}|boots@120")
set(drive_dir ${WORK}/two)
set(unread_want 0)
set(rules "simple.bas.a78,boots@120|line|fail no-draw by frame 120|1" "${stub}")
drive(no-draw no-draw ${BIOS} ${WORK}/no-draw.out.csv)
expect_counts(no-draw 1 2 0 1 "${absent_row}" "fixturepresent,boots@120,fail,-,no-draw")
expect_line(no-draw "local: reason no-draw: 1")
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
set(unread_want ${unread_saved})

# 16. The reasons no owned image produces, injected, with the passing row
#     last.
set(drive_dir ${WORK}/rows)
set(unread_want 0)
set(mixed_rows
  "a-row|${mirrored_key}|boots@120"
  "b-row|${two_chip_key}|boots@120"
  "c-row|${activision_key}|boots@120"
  "d-row|${refused_key}|boots@120"
  "e-row|${simple_key}|boots@120")
write_rows(mixed ${mixed_rows})
set(rules "mirrored-32k,--bios|line|fail handoff-window frame 9 outside|1"
  "mirrored-32k,boots@120|line|pass|0"
  "two-chip-48k,boots@120|line|fail jammed by frame 120|1"
  "activision-om,boots@120|line|fail frame-error frame 2 status 10|1"
  "not-a-cartridge-4k,boots@120|line|refused unsupported-size|3"
  "${stub}")
drive(mixed mixed ${BIOS} ${WORK}/mixed.out.csv)
expect_counts(mixed 5 6 1 4 "a-row,boots@120,fail,-,handoff-window"
  "b-row,boots@120,fail,-,jammed" "c-row,boots@120,fail,-,frame-error"
  "d-row,boots@120,fail,-,unsupported-size" "e-row,boots@120,pass,-,-" "${absent_row}")
foreach(code handoff-window jammed frame-error unsupported-size)
  expect_line(mixed "local: reason ${code}: 1")
endforeach()

# A judgement that hangs, a load error, a refusal no image gives, and a ladder
# that crashes or hangs on a passing row, which stays a pass. A rung printed
# before the crash is kept. That is the driver's half only: no drive has a real
# predicate process die mid-ladder, so its flush after each rung is not held.
write_rows(faults ${mixed_rows})
set(rules "mirrored-32k,boots@120|hang|${hang_seconds}"
  "mirrored-32k,--ladder|line|done|0"
  "two-chip-48k,boots@120|line|x|2"
  "activision-om,boots@120|line|pass|0"
  "activision-om,--ladder|line|rung loads|139"
  "not-a-cartridge-4k,boots@120|line|refused unsupported-region|3"
  "simple.bas.a78,--ladder|hang|${hang_seconds}"
  "${stub}")
set(bound ${BOUND})
drive(faults faults ${BIOS} ${WORK}/faults.out.csv)
set(bound "")
expect_counts(faults 5 6 2 3 "a-row,boots@120,fail,-,timeout"
  "b-row,boots@120,fail,-,load-error" "c-row,boots@120,pass,loads,crash"
  "d-row,boots@120,fail,-,unsupported-region" "e-row,boots@120,pass,-,timeout" "${absent_row}")
expect_line(faults "local: reason timeout: 2")
expect_line(faults "local: rungs loads=1 draws=0 changes=0 sound=0 responds=0")
foreach(code load-error crash unsupported-region)
  expect_line(faults "local: reason ${code}: 1")
endforeach()

# 17. Held files outside the rows, each counted once, with the row's file
#     sorting last.
file(MAKE_DIRECTORY ${WORK}/outside)
file(COPY ${PROBE}/bad-magic-1000 ${PROBE}/header-only ${PROBE}/2600-4k ${PROBE}/bankset-a8
  ${PROBE}/audio-ym ${PROBE}/not-a-cartridge-4k ${PROBE}/two-chip-48k ${PROBE}/linear-v3-16k
  DESTINATION ${WORK}/outside)
file(COPY_FILE ${BUILT}/simple/simple.bas.a78 ${WORK}/outside/x.a78)
file(COPY_FILE ${BUILT}/simple/simple.bas.bin ${WORK}/outside/y.bin)
file(WRITE ${WORK}/outside/big.rom "${big}")
file(WRITE ${WORK}/outside/empty.bin "")
set(drive_dir ${WORK}/outside)
drive(outside base ${BIOS} ${WORK}/outside.out.csv)
expect_counts(outside 1 2 1 0 "${absent_row}" "fixturepresent,boots@120,pass,-,-")
expect_outside(outside 1 1 6 1 1 1 "invalid-image: 2" "truncated-image: 1" "unsupported-2600: 1"
  "unsupported-board: 1" "unsupported-device: 1")
expect_no_line(outside "local: outside frame-error")

# 18. A load check that crashes, hangs or cannot load, and later files are
#     still counted. One whose frame fails is a loaded file, counted on its
#     own line too.
set(rules "bad-magic-1000,boots@1|crash" "header-only,boots@1|hang|${hang_seconds}"
  "2600-4k,boots@1|line|x|2"
  "linear-v3-16k,boots@1|line|fail frame-error frame 1 status 10|1" "${stub}")
set(bound ${BOUND})
drive(load base ${BIOS} ${WORK}/load.out.csv)
set(bound "")
expect_counts(load 1 2 1 0 "${absent_row}" "fixturepresent,boots@120,pass,-,-")
expect_outside(load 1 1 6 1 1 1 "invalid-image: 1" "unsupported-board: 1"
  "unsupported-device: 1" "load-error: 1" "crash: 1" "timeout: 1")
expect_line(load "local: outside frame-error: 1")

# 19. Identification that crashes or hangs on one file: the batch is taken one
#     file at a time, every other file is identified and judged, and that one is
#     counted apart from the rows and the files outside them.
foreach(how "crash|crash" "hang|${hang_seconds}|timeout")
  string(REPLACE "|" ";" how "${how}")
  list(POP_BACK how code)
  if(code STREQUAL "crash")
    set(action crash)
  else()
    list(JOIN how "|" action)
  endif()
  set(rules "bad-magic-1000,--identify|${action}" "${stub}")
  set(bound ${BOUND})
  drive(identify-${code} base ${BIOS} ${WORK}/identify-${code}.out.csv)
  set(bound "")
  expect_counts(identify-${code} 1 2 1 0 "${absent_row}" "fixturepresent,boots@120,pass,-,-")
  set(codes "invalid-image: 1" "truncated-image: 1" "unsupported-2600: 1" "unsupported-board: 1"
    "unsupported-device: 1")
  expect_outside(identify-${code} 1 1 5 1 1 1 ${codes})
  expect_line(identify-${code} "local: unidentified ${code}: 1")
endforeach()
# The same for a row's own file: nothing says which row it was, so the row reads
# absent and the file is in neither group.
set(drive_dir ${WORK}/two)
set(unread_want 0)
set(rules "simple.bas.a78,--identify|crash" "${stub}")
drive(identify-row base ${BIOS} ${WORK}/identify-row.out.csv)
expect_counts(identify-row 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
expect_outside(identify-row 1 0 0 0 0 0)
expect_line(identify-row "local: unidentified crash: 1")

# 20. A predicate program that cannot run, and a reason outside the closed
#     list, stop the run.
set(drive_dir ${WORK}/two)
set(rules "--identify|crash")
drive(preflight base ${BIOS} ${WORK}/preflight.out.csv)
expect_fault(preflight "the predicate program cannot run")
set(rules "simple.bas.a78,boots@120|line|fail bogus|1" "${stub}")
drive(unknown base ${BIOS} ${WORK}/unknown.out.csv)
expect_fault(unknown "the predicate program reported an unknown reason")
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
set(unread_want ${unread_saved})

# 21. The real ladder on three samples. helloworld draws and changes but does
#     not respond, so a changing screen alone is not a response; spacephysics
#     makes sound and responds; simple responds and is silent.
function(expect_ladder sample)
  execute_process(COMMAND ${EMULATOR} ${PREDICATE} --ladder ${BUILT}/${sample}/${sample}.bas.a78
    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
  string(REGEX MATCHALL "rung [a-z]+" got "${o}")
  list(TRANSFORM got REPLACE "^rung " "")
  set(seen "")
  foreach(rung loads draws changes sound responds)
    if(rung IN_LIST got)
      list(APPEND seen ${rung})
    endif()
  endforeach()
  list(LENGTH got printed)
  list(LENGTH seen known)
  if(NOT r STREQUAL "0" OR NOT o MATCHES "done\r?\n$" OR NOT seen STREQUAL "${ARGN}"
      OR NOT printed EQUAL known)
    message(FATAL_ERROR "local fixture: ladder ${sample}: ${r}, \"${got}\", not \"${ARGN}\"")
  endif()
endfunction()
expect_ladder(simple loads draws changes responds)
expect_ladder(spacephysics loads draws changes sound responds)
expect_ladder(helloworld loads draws changes)
message(STATUS "local fixture: the driver runs as expected")

# 22. Archive members are judged by the same path as loose files: a title held
#     only in a zip reaches the same rungs as the identical loose file, its
#     members are counted on their own lines, and the archive is unchanged.
file(MAKE_DIRECTORY ${WORK}/archive-stage ${WORK}/archive-dir)
file(COPY ${BUILT}/simple/simple.bas.a78 DESTINATION ${WORK}/archive-stage)
file(ARCHIVE_CREATE OUTPUT ${WORK}/archive-dir/titles.zip PATHS simple.bas.a78
  FORMAT zip WORKING_DIRECTORY ${WORK}/archive-stage)
file(SHA256 ${WORK}/archive-dir/titles.zip archive_before)
write_rows(archive "fixturepresent|${simple_key}|boots@120")
set(drive_dir ${WORK}/archive-dir)
set(unread_want 0)
set(rules "")
drive(archive archive ${BIOS} ${WORK}/archive.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(archive 1 2 1 0 "${absent_row}"
  "fixturepresent,boots@120,pass,loads+draws+changes+responds,-")
set(unread_want ${unread_saved})
expect_line(archive "local: archives: 1 found, 1 members, 0 refused")
expect_line(archive
  "local: archive members: 0 identified, 0 unlisted, 0 refused, 0 duplicate, 0 oversize, 0 empty")
expect_no_line(archive "local: reason ")
file(SHA256 ${WORK}/archive-dir/titles.zip archive_after)
if(NOT archive_before STREQUAL archive_after)
  message(FATAL_ERROR "local fixture: archive: the sweep modified the archive")
endif()

# A corrupt archive is a counted reason, not a silent skip, and the row it
# would hold reads absent.
file(MAKE_DIRECTORY ${WORK}/bad-archive)
file(WRITE ${WORK}/bad-archive/titles.zip "not a zip")
set(drive_dir ${WORK}/bad-archive)
set(unread_want 0)
set(rules "")
drive(bad-archive archive ${BIOS} ${WORK}/bad-archive.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(bad-archive 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
set(unread_want ${unread_saved})
expect_line(bad-archive "local: archives: 1 found, 0 members, 1 refused")
expect_line(bad-archive "local: archive refused archive-unreadable: 1")

# A path-escape member is refused whole, with its reason, and the archive is
# left byte-identical. Each drive directory holds only its archive, so no row
# is present and every ledger row reads absent.
file(MAKE_DIRECTORY ${WORK}/escape-stage ${WORK}/escape-dir)
file(COPY ${BUILT}/simple/simple.bas.a78 DESTINATION ${WORK}/escape-stage)
file(WRITE ${WORK}/escape-outside.bin "outside the archive root\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${WORK}/escape-stage"
  ${CMAKE_COMMAND} -E tar cf "${WORK}/escape-dir/escape.zip" --format=zip
  simple.bas.a78 ../escape-outside.bin
  RESULT_VARIABLE escape_rc OUTPUT_VARIABLE escape_out ERROR_VARIABLE escape_err)
if(NOT escape_rc STREQUAL "0")
  message(FATAL_ERROR "local fixture: could not construct the path-escape archive")
endif()
file(SHA256 ${WORK}/escape-dir/escape.zip escape_before)
set(drive_dir ${WORK}/escape-dir)
set(unread_want 0)
set(rules "")
drive(escape archive ${BIOS} ${WORK}/escape.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(escape 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
set(unread_want ${unread_saved})
expect_line(escape "local: archives: 1 found, 0 members, 1 refused")
expect_line(escape "local: archive refused archive-unsafe-member: 1")
file(SHA256 ${WORK}/escape-dir/escape.zip escape_after)
if(NOT escape_before STREQUAL escape_after)
  message(FATAL_ERROR "local fixture: escape: the sweep modified the archive")
endif()

# A duplicate member is the same refusal.
file(MAKE_DIRECTORY ${WORK}/duplicate-stage ${WORK}/duplicate-dir)
file(COPY ${BUILT}/simple/simple.bas.a78 DESTINATION ${WORK}/duplicate-stage)
execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${WORK}/duplicate-stage"
  ${CMAKE_COMMAND} -E tar cf "${WORK}/duplicate-dir/duplicate.zip" --format=zip
  simple.bas.a78 simple.bas.a78
  RESULT_VARIABLE duplicate_rc OUTPUT_VARIABLE duplicate_out ERROR_VARIABLE duplicate_err)
if(NOT duplicate_rc STREQUAL "0")
  message(FATAL_ERROR "local fixture: could not construct the duplicate archive")
endif()
file(SHA256 ${WORK}/duplicate-dir/duplicate.zip duplicate_before)
set(drive_dir ${WORK}/duplicate-dir)
set(unread_want 0)
set(rules "")
drive(duplicate archive ${BIOS} ${WORK}/duplicate.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(duplicate 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
set(unread_want ${unread_saved})
expect_line(duplicate "local: archives: 1 found, 0 members, 1 refused")
expect_line(duplicate "local: archive refused archive-unsafe-member: 1")
file(SHA256 ${WORK}/duplicate-dir/duplicate.zip duplicate_after)
if(NOT duplicate_before STREQUAL duplicate_after)
  message(FATAL_ERROR "local fixture: duplicate: the sweep modified the archive")
endif()

# Two members differing only in case extract to one file on macOS and Windows,
# so the second would overwrite the first. The duplicate test folds case.
file(MAKE_DIRECTORY ${WORK}/case-stage ${WORK}/case-dir)
file(COPY ${BUILT}/simple/simple.bas.a78 DESTINATION ${WORK}/case-stage)
file(COPY_FILE ${WORK}/case-stage/simple.bas.a78 ${WORK}/case-stage/Simple.bas.a78)
execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${WORK}/case-stage"
  ${CMAKE_COMMAND} -E tar cf "${WORK}/case-dir/case.zip" --format=zip
  simple.bas.a78 Simple.bas.a78
  RESULT_VARIABLE case_rc OUTPUT_VARIABLE case_out ERROR_VARIABLE case_err)
if(NOT case_rc STREQUAL "0")
  message(FATAL_ERROR "local fixture: could not construct the case-only duplicate archive")
endif()
set(drive_dir ${WORK}/case-dir)
set(unread_want 0)
set(rules "")
drive(caseonly archive ${BIOS} ${WORK}/caseonly.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(caseonly 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
set(unread_want ${unread_saved})
expect_line(caseonly "local: archives: 1 found, 0 members, 1 refused")
expect_line(caseonly "local: archive refused archive-unsafe-member: 1")

# A member above the image maximum is refused as oversize. Repeated bytes keep
# the archive itself under the input bound, so compat_files hands it to the
# driver instead of counting it on the oversize line.
file(MAKE_DIRECTORY ${WORK}/oversize-stage ${WORK}/oversize-dir)
file(WRITE ${WORK}/oversize-stage/big-member.bin "${big}")
file(ARCHIVE_CREATE OUTPUT ${WORK}/oversize-dir/oversize.zip PATHS big-member.bin
  FORMAT zip WORKING_DIRECTORY ${WORK}/oversize-stage)
file(SIZE ${WORK}/oversize-dir/oversize.zip oversize_zip_size)
if(oversize_zip_size GREATER 1048704)
  message(FATAL_ERROR "local fixture: the oversize archive is ${oversize_zip_size} bytes, above the input bound")
endif()
file(SHA256 ${WORK}/oversize-dir/oversize.zip oversize_before)
set(drive_dir ${WORK}/oversize-dir)
set(unread_want 0)
set(rules "")
drive(oversize archive ${BIOS} ${WORK}/oversize.out.csv)
set(rules "${stub}")
set(drive_dir ${WORK}/dir)
expect_counts(oversize 0 2 0 0 "${absent_row}" "fixturepresent,boots@120,absent,-,-")
set(unread_want ${unread_saved})
expect_line(oversize "local: archives: 1 found, 0 members, 1 refused")
expect_line(oversize "local: archive refused archive-oversize: 1")
file(SHA256 ${WORK}/oversize-dir/oversize.zip oversize_after)
if(NOT oversize_before STREQUAL oversize_after)
  message(FATAL_ERROR "local fixture: oversize: the sweep modified the archive")
endif()

# The shared rule under the library prefix, through files.cmake's -P entry; the
# fixture runs it from the source tree, so a fault's call stack names only
# source files. Sets out and rc in the caller.
function(scan name dir)
  execute_process(COMMAND ${CMAKE_COMMAND} -DPREFIX=library "-DDIR=${dir}"
      -P ${compat_dir}/files.cmake
    OUTPUT_VARIABLE o ERROR_VARIABLE o RESULT_VARIABLE r)
  foreach(secret simple.bas not-a-cartridge gone.a78 alias.a78 locked.a78 "[!]"
      ${WORK} ${PROBE} ${simple_sha} ${refused_sha})
    string(FIND "${o}" "${secret}" at)
    if(NOT at EQUAL -1)
      message(FATAL_ERROR "local fixture: ${name}: the output names a file, a path or a hash")
    endif()
  endforeach()
  string(REPLACE "\n" ";" o_lines "${o}")
  foreach(line IN LISTS o_lines)
    if(line MATCHES "library:" AND NOT line MATCHES
        "^(-- )?library: [0-9]+ files kept, [0-9]+ unread$"
        AND NOT line MATCHES
        "^ *library: (a file name holds an unmatched bracket or a semicolon|the directory name holds a bracket, wildcard or semicolon)$")
      message(FATAL_ERROR "local fixture: ${name}: unexpected line: ${line}")
    endif()
  endforeach()
  set(out "${o}" PARENT_SCOPE)
  set(rc "${r}" PARENT_SCOPE)
endfunction()

function(expect_scan_fault name message_text)
  if(rc STREQUAL "0")
    message(FATAL_ERROR "local fixture: ${name}: a library scan fault exited 0\n${out}")
  endif()
  if(NOT out MATCHES "\n  library: ${message_text}\n")
    message(FATAL_ERROR "local fixture: ${name}: no \"library: ${message_text}\"\n${out}")
  endif()
endfunction()

# The images, the text file, the bracketed copy and the readable write-only file
# are kept; the links and the unreadable file are counted; the file above the
# maximum is neither.
set(kept_want 5)
if(NOT locked_note STREQUAL "")
  math(EXPR kept_want "${kept_want} + 1")
endif()
scan(library-dir ${WORK}/dir)
if(NOT rc STREQUAL "0" OR NOT out MATCHES "library: ${kept_want} files kept, ${unread_want} unread\n")
  message(FATAL_ERROR "local fixture: library-dir: not ${kept_want} kept and ${unread_want} unread\n${out}")
endif()
scan(library-semi ${WORK}/semi)
expect_scan_fault(library-semi "a file name holds an unmatched bracket or a semicolon")
scan(library-dirname "${WORK}/dir[x")
expect_scan_fault(library-dirname "the directory name holds a bracket, wildcard or semicolon")
foreach(wild "dir*x" "dir?x")
  scan(library-wild "${WORK}/${wild}")
  expect_scan_fault(library-wild "the directory name holds a bracket, wildcard or semicolon")
endforeach()
message(STATUS "local fixture: the library scans as expected")

# The clause a missing-file error appends: empty when nothing was skipped, the
# count otherwise.
include(${compat_dir}/files.cmake)

# The archive helper: a safe zip lists its member, and a corrupt, path-escape,
# duplicate or oversized zip is one reason, never a printed path. A refused
# archive still counts as one candidate.
set(archive_helper ${WORK}/archive-helper)
file(MAKE_DIRECTORY "${archive_helper}/stage")
file(COPY "${BUILT}/simple/simple.bas.a78" DESTINATION "${archive_helper}/stage")
file(ARCHIVE_CREATE OUTPUT "${archive_helper}/safe.zip" PATHS simple.bas.a78
  FORMAT zip WORKING_DIRECTORY "${archive_helper}/stage")
file(WRITE "${archive_helper}/bad.zip" "not a zip")
file(WRITE "${archive_helper}/outside.bin" "outside archive root\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${archive_helper}/stage"
  ${CMAKE_COMMAND} -E tar cf "${archive_helper}/escape.zip" --format=zip
  simple.bas.a78 ../outside.bin
  RESULT_VARIABLE escape_rc OUTPUT_VARIABLE escape_out ERROR_VARIABLE escape_err)
if(NOT escape_rc STREQUAL "0")
  message(FATAL_ERROR "local fixture: archive helper: could not construct the path-escape zip")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E chdir "${archive_helper}/stage"
  ${CMAKE_COMMAND} -E tar cf "${archive_helper}/duplicate.zip" --format=zip
  simple.bas.a78 simple.bas.a78
  RESULT_VARIABLE duplicate_rc OUTPUT_VARIABLE duplicate_out ERROR_VARIABLE duplicate_err)
if(NOT duplicate_rc STREQUAL "0")
  message(FATAL_ERROR "local fixture: archive helper: could not construct the duplicate zip")
endif()
string(REPEAT "x" 1048705 helper_big)
file(WRITE "${archive_helper}/stage/big.bin" "${helper_big}")
file(ARCHIVE_CREATE OUTPUT "${archive_helper}/oversize.zip" PATHS big.bin
  FORMAT zip WORKING_DIRECTORY "${archive_helper}/stage")

compat_archive_members(local "${archive_helper}/safe.zip" helper_members helper_reason)
if(NOT helper_reason STREQUAL "" OR NOT helper_members STREQUAL "simple.bas.a78")
  message(FATAL_ERROR "local fixture: archive helper: the safe zip did not list its member")
endif()
compat_archive_members(local "${archive_helper}/bad.zip" helper_members helper_reason)
if(NOT helper_reason STREQUAL "archive-unreadable")
  message(FATAL_ERROR "local fixture: archive helper: the corrupt zip is \"${helper_reason}\", not archive-unreadable")
endif()
foreach(unsafe escape duplicate)
  compat_archive_members(local "${archive_helper}/${unsafe}.zip" helper_members helper_reason)
  if(NOT helper_reason STREQUAL "archive-unsafe-member")
    message(FATAL_ERROR "local fixture: archive helper: the ${unsafe} zip is \"${helper_reason}\", not archive-unsafe-member")
  endif()
endforeach()
compat_archive_members(local "${archive_helper}/oversize.zip" helper_members helper_reason)
if(NOT helper_reason STREQUAL "archive-oversize")
  message(FATAL_ERROR "local fixture: archive helper: the oversized zip is \"${helper_reason}\", not archive-oversize")
endif()
set(helper_safe "${archive_helper}/safe.zip")
compat_candidate_count(local helper_safe helper_count)
if(NOT helper_count EQUAL 1)
  message(FATAL_ERROR "local fixture: archive helper: the safe zip is ${helper_count} candidates, not 1")
endif()
set(helper_bad "${archive_helper}/bad.zip")
compat_candidate_count(local helper_bad helper_count)
if(NOT helper_count EQUAL 1)
  message(FATAL_ERROR "local fixture: archive helper: the corrupt zip is ${helper_count} candidates, not 1")
endif()
message(STATUS "local fixture: the archive helper as expected")

compat_unread_note(unread_note 0)
if(NOT unread_note STREQUAL "")
  message(FATAL_ERROR "local fixture: unread note: not empty for nothing skipped")
endif()
compat_unread_note(unread_note 2)
if(NOT unread_note STREQUAL "; 2 links or unreadable entries were skipped, so copy or hard-link files in")
  message(FATAL_ERROR "local fixture: unread note: not the count for two skipped")
endif()
message(STATUS "local fixture: the unread note as expected")
foreach(note "${links_note}" "${locked_note}")
  if(NOT note STREQUAL "")
    message(STATUS "${note}")
  endif()
endforeach()

# library.cmake's two configure-time scans (the SHA-1 index of the roots and
# the local pass's candidate count) must go through the shared rule; the
# library CI job runs them only on its pass path, so this source check holds
# their fault direction on every ci lane. The text is normalised first, so an
# edit that keeps the rule still passes: comments are removed, case is folded
# (CMake commands are case-insensitive), whitespace and newlines collapse to a
# space and a space inside a call's parentheses is dropped.
function(library_normalise text out)
  # Placeholders keep the text's own ';', '[' and ']' out of list splitting.
  string(REPLACE ";" "<semi>" text "${text}")
  string(REPLACE "[" "<lb>" text "${text}")
  string(REPLACE "]" "<rb>" text "${text}")
  string(REPLACE "\n" ";" lines "${text}")
  set(plain "")
  foreach(line IN LISTS lines)
    # A '#' outside a quoted string starts a comment that runs to the line's end.
    string(REGEX REPLACE [[^(("[^"]*"|[^"#])*)#.*$]] [[\1]] line "${line}")
    string(APPEND plain "${line}\n")
  endforeach()
  string(TOLOWER "${plain}" plain)
  string(REGEX REPLACE "[ \t\r\n]+" " " plain "${plain}")
  string(REPLACE "( " "(" plain "${plain}")
  string(REPLACE " )" ")" plain "${plain}")
  string(STRIP "${plain}" plain)
  set(${out} "${plain}" PARENT_SCOPE)
endfunction()

# Sets result to an empty string when the text of library.cmake passes and to a
# fixed one-line reason otherwise. Past the files.cmake include it requires: no
# file(GLOB), file(GLOB_RECURSE) or file(SIZE); exactly two compat_files(library
# calls; exactly one compat_candidate_count(library ...) call and no
# list(LENGTH library_dir_files ...) for the local pass's candidate count;
# every loop that runs file(SHA1) over a list that one of those calls returned,
# with the quoted loop variable as the file(SHA1) operand; and
# compat_name_check(library "${library_dir}") before MUHTARI_ROM_DIR is made
# absolute; and the missing-file error appending the compat_unread_note clause.
# The script-mode branch before the include is outside the check.
# Deliberate pins, and how to update them: exactly two compat_files(library
# calls (change the count here when a scan is added or removed), exactly one
# compat_candidate_count(library call (change the count here if the
# configure-time count moves), and file(SHA1) operands that are quoted loop
# variables only (a new SHA-1 site must loop over a compat_files list).
function(library_source_fault text result)
  set(${result} "" PARENT_SCOPE)
  library_normalise("${text}" plain)
  set(include_call "include(\${cmake_current_list_dir}/files.cmake)")
  string(FIND "${plain}" "${include_call}" at)
  if(at EQUAL -1)
    set(${result} "files.cmake is not included" PARENT_SCOPE)
    return()
  endif()
  string(LENGTH "${include_call}" include_length)
  math(EXPR from "${at} + ${include_length}")
  string(SUBSTRING "${plain}" ${from} -1 region)
  foreach(banned "file(glob" "file(size")
    string(FIND "${region}" "${banned}" at)
    if(NOT at EQUAL -1)
      set(${result} "a scan calls ${banned}) directly" PARENT_SCOPE)
      return()
    endif()
  endforeach()
  string(REGEX MATCHALL "compat_files\\(library [^ ]+" calls "${region}")
  list(LENGTH calls call_count)
  if(NOT call_count EQUAL 2)
    set(${result} "compat_files(library is called ${call_count} times, not twice" PARENT_SCOPE)
    return()
  endif()
  string(FIND "${region}" "list(length library_dir_files library_candidates)" old_count)
  if(NOT old_count EQUAL -1)
    set(${result} "the candidate count still uses list(LENGTH library_dir_files ...)" PARENT_SCOPE)
    return()
  endif()
  string(REGEX MATCHALL "compat_candidate_count\\(library [^ ]+" counts "${region}")
  list(LENGTH counts count_calls)
  if(NOT count_calls EQUAL 1)
    set(${result} "compat_candidate_count(library is called ${count_calls} times, not once" PARENT_SCOPE)
    return()
  endif()
  set(rule_lists "")
  foreach(call IN LISTS calls)
    string(REGEX REPLACE "^compat_files\\(library " "" rule_list "${call}")
    list(APPEND rule_lists "${rule_list}")
  endforeach()
  string(REGEX MATCHALL "file\\(sha1 " sha_sites "${region}")
  list(LENGTH sha_sites sha_total)
  set(sha_proven 0)
  string(REGEX MATCHALL "foreach\\([^ ]+ in lists [^ )]+\\)" heads "${region}")
  foreach(head IN LISTS heads)
    string(REGEX REPLACE "^foreach\\(([^ ]+) in lists ([^ )]+)\\)$" "\\1" var "${head}")
    string(REGEX REPLACE "^foreach\\(([^ ]+) in lists ([^ )]+)\\)$" "\\2" list_name "${head}")
    string(FIND "${region}" "${head}" at)
    string(SUBSTRING "${region}" ${at} -1 tail)
    string(FIND "${tail}" "endforeach()" end)
    if(end EQUAL -1)
      set(body "${tail}")
    else()
      string(SUBSTRING "${tail}" 0 ${end} body)
    endif()
    string(REGEX MATCHALL "file\\(sha1 [^ ]+" operands "${body}")
    if(operands STREQUAL "")
      continue()
    endif()
    list(FIND rule_lists "${list_name}" known)
    if(known EQUAL -1)
      set(${result} "a loop hashes a list no compat_files(library call returned" PARENT_SCOPE)
      return()
    endif()
    foreach(operand IN LISTS operands)
      if(NOT operand STREQUAL "file(sha1 \"\${${var}}\"")
        set(${result} "a file(SHA1) operand is not the quoted loop variable" PARENT_SCOPE)
        return()
      endif()
      math(EXPR sha_proven "${sha_proven} + 1")
    endforeach()
  endforeach()
  if(NOT sha_proven EQUAL sha_total)
    set(${result} "a file(SHA1) is outside a loop over a compat_files list" PARENT_SCOPE)
    return()
  endif()
  string(FIND "${region}" "compat_name_check(library \"\${library_dir}\")" named)
  string(FIND "${region}" "cmake_path(absolute_path library_dir" absolute)
  if(named EQUAL -1 OR absolute EQUAL -1 OR named GREATER absolute)
    set(${result} "the raw MUHTARI_ROM_DIR value is not name-checked before it is made absolute" PARENT_SCOPE)
    return()
  endif()
  string(FIND "${region}" "compat_unread_note(library_unread_note \${library_unread})" noted)
  string(FIND "${region}" "\${library_hint}\${library_unread_note}" appended)
  if(noted EQUAL -1 OR appended EQUAL -1)
    set(${result} "the missing-file error does not append the skipped-entry note" PARENT_SCOPE)
    return()
  endif()
endfunction()

file(READ ${compat_dir}/library.cmake library_text)
library_source_fault("${library_text}" fault)
if(NOT fault STREQUAL "")
  message(FATAL_ERROR "local fixture: library source: ${fault}")
endif()

# Edits that keep the rule must pass: the call reflowed, the name check spaced,
# the loop variable renamed, and a comment that mentions file(SIZE.
set(call_old [[compat_files(library library_files library_unread ${library_roots})]])
set(call_new "compat_files(\n  library\n  library_files\n  library_unread\n  \${library_roots}\n)")
set(count_old [[compat_candidate_count(library library_dir_files library_candidates)]])
set(count_new "compat_candidate_count(\n  library\n  library_dir_files\n  library_candidates\n)")
set(name_old [[compat_name_check(library "${library_dir}")]])
set(name_new [[compat_name_check( library "${library_dir}" )]])
set(loop_old "foreach(file IN LISTS library_files)\n  file(SHA1 \"\${file}\" sha)")
set(loop_new "foreach(path IN LISTS library_files)\n  file(SHA1 \"\${path}\" sha)")
set(sha_old [[file(SHA1 "${file}" sha)]])
set(sha_new [[file(SHA1 "${file}" sha)  # not file(SIZE ${file} size)]])
foreach(edit call count name loop sha)
  string(REPLACE "${${edit}_old}" "${${edit}_new}" copy "${library_text}")
  if(copy STREQUAL library_text)
    message(FATAL_ERROR "local fixture: library source: a tolerance copy did not change")
  endif()
  library_source_fault("${copy}" fault)
  if(NOT fault STREQUAL "")
    message(FATAL_ERROR "local fixture: library source: rejected a tolerated edit ${edit}")
  endif()
endforeach()

# Edits that bypass the rule must fail: a raw glob and size loop appended, the
# name check removed, a SHA-1 loop over the unchecked roots appended, and the
# skipped-entry note dropped from the missing-file error.
library_normalise("${library_text}" library_plain)
set(a_copy "${library_text}\nfile(GLOB_RECURSE extra \"\${library_dir}/*\")\nforeach(file IN LISTS extra)\n  file(SIZE \"\${file}\" size)\nendforeach()\n")
string(REPLACE "compat_name_check(library \"\${library_dir}\")" "" b_copy "${library_plain}")
set(c_copy "${library_text}\nforeach(file IN LISTS library_roots)\n  file(SHA1 \"\${file}\" sha)\nendforeach()\n")
string(REPLACE "\${library_unread_note}" "" d_copy "${library_plain}")
string(REPLACE "compat_candidate_count(library library_dir_files library_candidates)"
  "list(length library_dir_files library_candidates)" e_copy "${library_plain}")
foreach(fault_copy a b c d e)
  if(${fault_copy}_copy STREQUAL library_text OR ${fault_copy}_copy STREQUAL library_plain)
    message(FATAL_ERROR "local fixture: library source: a fault copy did not change")
  endif()
  library_source_fault("${${fault_copy}_copy}" fault)
  if(fault STREQUAL "")
    message(FATAL_ERROR "local fixture: library source check missed ${fault_copy}")
  endif()
endforeach()
message(STATUS "local fixture: library.cmake scans only through the shared rule")
