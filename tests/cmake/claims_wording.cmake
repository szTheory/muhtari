# User-facing wording check, run as
#   cmake -DROOT=<source dir> -P claims_wording.cmake
# Fault prevented: README.md or the libretro .info drops its disclaimer that
# the evidence covers only the rows listed; the .info or the sweep page, which
# says why the core is not marked experimental, stops saying that no title is
# verified playable, or the page drafted for libretro's documentation
# (libretro/upstream/muhtari.md) stops saying it; or a user-facing file
# overclaims compatibility. The phrase list below is the whole deny list; it is
# matched without regard to case in README.md, docs/*.md, libretro/*.info.in
# and libretro/upstream/*.md.
if(NOT IS_DIRECTORY "${ROOT}")
  message(FATAL_ERROR "claims_wording: -DROOT=<source dir> is required")
endif()

set(readme_sentence
  "Evidence covers the rows listed; there is no claim of universal title compatibility.")
set(info_sentence "No universal title compatibility.")
set(playable_phrase "no title is verified playable")
set(deny "whole[ -]library" "every game" "all games" "fully compatible" "full compatibility")

set(problems "")
file(GLOB info_files "${ROOT}/libretro/*.info.in")
file(GLOB doc_files "${ROOT}/docs/*.md")
file(GLOB upstream_files "${ROOT}/libretro/upstream/*.md")

# Adds a problem for each phrase after rel that the file does not hold.
function(require_phrases rel)
  if(NOT EXISTS "${ROOT}/${rel}")
    string(APPEND problems "\n  ${rel}: file is missing")
  else()
    file(READ "${ROOT}/${rel}" text)
    foreach(phrase IN LISTS ARGN)
      string(FIND "${text}" "${phrase}" at)
      if(at EQUAL -1)
        string(APPEND problems "\n  ${rel}: missing \"${phrase}\"")
      endif()
    endforeach()
  endif()
  set(problems "${problems}" PARENT_SCOPE)
endfunction()

# The disclaimers are required where users read them.
require_phrases(README.md "${readme_sentence}")
require_phrases(libretro/muhtari_libretro.info.in "${info_sentence}" "${playable_phrase}")
require_phrases(docs/sweep-results.md "${playable_phrase}")
require_phrases(libretro/upstream/muhtari.md "${playable_phrase}")

# No user-facing file overclaims.
set(scanned "")
foreach(file IN ITEMS "${ROOT}/README.md" ${doc_files} ${info_files} ${upstream_files})
  if(NOT EXISTS "${file}")
    continue()
  endif()
  file(RELATIVE_PATH rel "${ROOT}" "${file}")
  list(APPEND scanned "${rel}")
  file(READ "${file}" text)
  string(TOLOWER "${text}" text)
  foreach(phrase IN LISTS deny)
    if(text MATCHES "${phrase}")
      string(APPEND problems "\n  ${rel}: overclaims with \"${phrase}\"")
    endif()
  endforeach()
endforeach()

if(problems)
  message(FATAL_ERROR "claims_wording:${problems}")
endif()
list(LENGTH scanned count)
message(STATUS "claims_wording: ${count} files checked")
