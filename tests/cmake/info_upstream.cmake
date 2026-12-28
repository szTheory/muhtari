# Upstream .info check, run as
#   cmake -DGENERATED=<built .info> -DUPSTREAM=<tracked .info> -P info_upstream.cmake
# Fault prevented: the file submitted to libretro claims something the
# generated, tested one does not. The upstream copy differs from the generated
# file in two places only: the generator comment block and its blank line are
# gone, and display_version is "Git".
foreach(var GENERATED UPSTREAM)
  if(NOT DEFINED ${var} OR NOT EXISTS "${${var}}")
    message(FATAL_ERROR "info_upstream: -D${var} must name an existing file")
  endif()
endforeach()
# configure_file writes CRLF on Windows.
file(READ "${GENERATED}" expected)
string(REPLACE "\r\n" "\n" expected "${expected}")
file(READ "${UPSTREAM}" upstream)
string(REPLACE "\r\n" "\n" upstream "${upstream}")

# Cut by length: REGEX REPLACE would let ^ match again after the first cut.
string(REGEX MATCH "^(#[^\n]*\n)+\n" header "${expected}")
if(header STREQUAL "")
  message(FATAL_ERROR "info_upstream: ${GENERATED} does not start with a comment block "
    "and a blank line")
endif()
string(LENGTH "${header}" header_length)
string(SUBSTRING "${expected}" ${header_length} -1 expected)

set(version_line "\ndisplay_version = \"[^\"\n]*\"")
string(REGEX MATCHALL "${version_line}" versions "${expected}")
list(LENGTH versions version_count)
if(NOT version_count EQUAL 1)
  message(FATAL_ERROR "info_upstream: expected one display_version line in ${GENERATED}, "
    "found ${version_count}")
endif()
string(REGEX REPLACE "${version_line}" "\ndisplay_version = \"Git\"" expected "${expected}")

if(NOT expected STREQUAL upstream)
  message(FATAL_ERROR "info_upstream: the two files differ beyond the intended edits:\n"
    "  ${UPSTREAM}\n"
    "  ${GENERATED}")
endif()
message(STATUS "info_upstream: the upstream copy matches the generated file")
