# The readable-file rule shared by the local pass (local.cmake) and the library
# preset's configure-time scans (library.cmake). Include it, then call
#   compat_files(<prefix> <files_var> <unread_var> <root>...)
# which sets <files_var> to the regular files under the roots that a scan may
# read (size above 0, at most the image maximum; sorted within a root, the roots
# in the order given, a repeated file at its first place) and <unread_var> to
# the count of links and unreadable entries it skipped. It also sets
# <files_var>_oversize and <files_var>_empty to the counts of readable files left
# out for their size. A link, dangling or not,
# is never followed, and nothing skipped is named. A root whose own name holds
# '[', ']', '*', '?' or ';' stops the scan (compat_name_check does that alone).
# Faults this prevents: a scan that hands a link, an unreadable entry or a name
# a CMake list cannot carry to file(SIZE) or file(SHA1), whose own error text
# prints the full private path, or that miscounts files. IS_READABLE needs
# CMake 3.29; the presets already need more.
# A .zip is a candidate archive, not a cartridge: compat_archive_members lists
# its regular-file members read-only and compat_candidate_count counts them.
# Run with -P, the file is a one-shot entry so a test can drive the rule under
# any prefix from the source tree, where a fault's call-stack text names only
# source files:
#   cmake -DPREFIX=<prefix> -DDIR=<directory> -P files.cmake
# prints "<prefix>: <K> files kept, <U> unread".

# A bracket, an asterisk or a question mark in a root is a glob metacharacter and
# a semicolon a list separator, so a path holding one would be split or matched
# against other directories.
function(compat_name_check prefix path)
  if("${path}" MATCHES "[][;*?]")
    message(FATAL_ERROR "${prefix}: the directory name holds a bracket, wildcard or semicolon")
  endif()
endfunction()

# Sets <var> to a clause for a missing-file error: empty when nothing was
# skipped, otherwise how many links and unreadable entries were, so a file only
# reachable through a link is not reported as plainly absent.
function(compat_unread_note var count)
  set(note "")
  if(count GREATER 0)
    set(note "; ${count} links or unreadable entries were skipped, so copy or hard-link files in")
  endif()
  set(${var} "${note}" PARENT_SCOPE)
endfunction()

# The roots are read from ARGV, not ARGN, so a ';' inside one root stays in it.
function(compat_files prefix files_var unread_var)
  if(ARGC LESS 4)
    message(FATAL_ERROR "files: compat_files needs a root")
  endif()
  math(EXPR last "${ARGC} - 1")
  set(found "")
  foreach(at RANGE 3 ${last})
    set(root "${ARGV${at}}")
    compat_name_check("${prefix}" "${root}")
    file(GLOB_RECURSE under LIST_DIRECTORIES false "${root}/*")
    list(SORT under)
    list(APPEND found "${under}")
  endforeach()
  list(REMOVE_DUPLICATES found)
  set(kept "")
  set(unread 0)
  set(oversize 0)
  set(empty 0)
  foreach(file IN LISTS found)
    if(IS_SYMLINK "${file}")
      math(EXPR unread "${unread} + 1")
      continue()
    endif()
    # A ';' in a name splits it and an unmatched '[' merges the elements that
    # follow. A file name holds no '/', so the piece after a split is never
    # absolute and a merged element holds a ';': either is a name the list could
    # not carry. (EXISTS is no test here: CMake reports a write-only file absent.)
    if("${file}" MATCHES ";" OR NOT IS_ABSOLUTE "${file}")
      message(FATAL_ERROR "${prefix}: a file name holds an unmatched bracket or a semicolon")
    endif()
    if(NOT IS_READABLE "${file}" OR IS_DIRECTORY "${file}")
      math(EXPR unread "${unread} + 1")
      continue()
    endif()
    file(SIZE "${file}" size)
    if(size EQUAL 0)
      math(EXPR empty "${empty} + 1")
    elseif(size GREATER 1048704)
      math(EXPR oversize "${oversize} + 1")
    else()
      list(APPEND kept "${file}")
    endif()
  endforeach()
  set(${files_var} "${kept}" PARENT_SCOPE)
  set(${unread_var} "${unread}" PARENT_SCOPE)
  set(${files_var}_oversize "${oversize}" PARENT_SCOPE)
  set(${files_var}_empty "${empty}" PARENT_SCOPE)
endfunction()

# Lists a .zip's regular-file members without writing to it:
#   compat_archive_members(<prefix> <archive> <members_var> <reason_var>)
# sets <members_var> to the sorted member names and <reason_var> to empty, or
# sets <reason_var> to one reason and leaves <members_var> as far as it got:
#   archive-unreadable   the listing or the type/size listing failed
#   archive-unsafe-member  a name outside letters, digits, '.', '_', '-' and
#                        '/', an absolute or drive-letter name, a '.' or '..'
#                        component, a backslash, a duplicate, or a member that
#                        is not a regular file (a directory entry is skipped)
#   archive-oversize     a member above 1048704 bytes (the image maximum), more
#                        than 1024 members, or more than 67108864 uncompressed
#                        bytes in total (the scratch bound)
# The allowlist is also what keeps the type/size listing parseable: that listing
# is split on whitespace and its last token is the member name, so a name with a
# space would not round-trip. Every stream is captured and the archive path and
# member names are never printed, so a refused archive cannot leak a path into a
# log. Faults this prevents: extracting a path-escape, duplicate, symlink or
# oversized member, and a corrupt archive aborting the run with its path in the
# error text.
function(compat_archive_members prefix archive members_var reason_var)
  set(members "")
  set(reason "")
  execute_process(COMMAND ${CMAKE_COMMAND} -E tar tf "${archive}"
    OUTPUT_VARIABLE list_out ERROR_VARIABLE list_err RESULT_VARIABLE list_rc TIMEOUT 30)
  if(NOT list_rc STREQUAL "0")
    set(reason archive-unreadable)
  else()
    string(REPLACE "\r\n" "\n" list_out "${list_out}")
    string(REGEX REPLACE "\n+$" "" list_out "${list_out}")
    set(lines "")
    if(NOT list_out STREQUAL "")
      string(REPLACE "\n" ";" lines "${list_out}")
    endif()
    foreach(member IN LISTS lines)
      if(member STREQUAL "" OR member MATCHES "/$")
        continue()
      endif()
      if(NOT member MATCHES "^[A-Za-z0-9._/-]+$"
         OR member MATCHES "(^/|^[A-Za-z]:|(^|/)\.\.?(/|$)|\\\\)")
        set(reason archive-unsafe-member)
        break()
      endif()
      list(APPEND members "${member}")
    endforeach()
    if(reason STREQUAL "")
      list(LENGTH members member_total)
      if(member_total GREATER 1024)
        set(reason archive-oversize)
      else()
        # Fold case for the duplicate test: macOS and Windows extract Foo.bin and
        # foo.bin to one file, so the second would overwrite the first and the
        # row keyed to it would read absent rather than be refused.
        set(unique "")
        foreach(member IN LISTS members)
          string(TOLOWER "${member}" folded)
          list(APPEND unique "${folded}")
        endforeach()
        list(REMOVE_DUPLICATES unique)
        list(LENGTH unique unique_total)
        if(NOT member_total EQUAL unique_total)
          set(reason archive-unsafe-member)
        endif()
      endif()
    endif()
  endif()
  if(reason STREQUAL "")
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar tvf "${archive}"
      OUTPUT_VARIABLE detail_out ERROR_VARIABLE detail_err RESULT_VARIABLE detail_rc TIMEOUT 30)
    if(NOT detail_rc STREQUAL "0")
      set(reason archive-unreadable)
    else()
      string(REPLACE "\r\n" "\n" detail_out "${detail_out}")
      string(REGEX REPLACE "\n+$" "" detail_out "${detail_out}")
      set(detail_lines "")
      if(NOT detail_out STREQUAL "")
        string(REPLACE "\n" ";" detail_lines "${detail_out}")
      endif()
      set(total 0)
      set(detail_members "")
      foreach(line IN LISTS detail_lines)
        if(line STREQUAL "")
          continue()
        endif()
        string(REGEX REPLACE "[ \t]+" ";" columns "${line}")
        list(LENGTH columns column_count)
        if(column_count LESS 6)
          set(reason archive-unreadable)
          break()
        endif()
        list(GET columns 0 mode)
        list(GET columns 4 member_size)
        math(EXPR last "${column_count} - 1")
        list(GET columns ${last} detail_member)
        if(detail_member MATCHES "/$")
          continue()
        endif()
        if(NOT mode MATCHES "^-[-rwxStT]+$")
          set(reason archive-unsafe-member)
          break()
        endif()
        if(NOT member_size MATCHES "^[0-9]+$")
          set(reason archive-unreadable)
          break()
        endif()
        if(member_size GREATER 1048704)
          set(reason archive-oversize)
          break()
        endif()
        math(EXPR total "${total} + ${member_size}")
        list(APPEND detail_members "${detail_member}")
      endforeach()
      if(reason STREQUAL "")
        if(total GREATER 67108864)
          set(reason archive-oversize)
        else()
          set(sorted_detail ${detail_members})
          list(SORT sorted_detail)
          set(sorted_members ${members})
          list(SORT sorted_members)
          if(NOT sorted_detail STREQUAL sorted_members)
            set(reason archive-unreadable)
          endif()
        endif()
      endif()
    endif()
  endif()
  list(SORT members)
  set(${members_var} "${members}" PARENT_SCOPE)
  set(${reason_var} "${reason}" PARENT_SCOPE)
endfunction()

# Counts the candidates a scan would judge:
#   compat_candidate_count(<prefix> <files_var> <count_var>)
# adds one per loose file and one per member of a .zip, with a refused archive
# counting as one. It reads each archive through compat_archive_members, so it
# writes nothing.
function(compat_candidate_count prefix files_var count_var)
  set(count 0)
  foreach(file IN LISTS ${files_var})
    get_filename_component(ext "${file}" EXT)
    string(TOLOWER "${ext}" ext)
    if(ext STREQUAL ".zip")
      compat_archive_members("${prefix}" "${file}" members reason)
      list(LENGTH members member_total)
      if(NOT reason STREQUAL "")
        math(EXPR count "${count} + 1")
      else()
        math(EXPR count "${count} + ${member_total}")
      endif()
    else()
      math(EXPR count "${count} + 1")
    endif()
  endforeach()
  set(${count_var} "${count}" PARENT_SCOPE)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
  foreach(var PREFIX DIR)
    if(NOT DEFINED ${var})
      message(FATAL_ERROR "files: -D${var} is required")
    endif()
  endforeach()
  compat_files("${PREFIX}" kept unread "${DIR}")
  list(LENGTH kept kept_count)
  message(STATUS "${PREFIX}: ${kept_count} files kept, ${unread} unread")
endif()
