# Fault prevented: a required no-build documentation check silently leaving the
# hygiene inventory on a push. The configure-time equality check sees a name
# that leaves only the registration or only the inventory, but not one that
# leaves both together, and the pull-request ratchet has no base on a push.
#
#   cmake -DINVENTORY=<inventory> -P hygiene_docs.cmake
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED INVENTORY OR "${INVENTORY}" STREQUAL "")
  message(FATAL_ERROR "hygiene_docs: -DINVENTORY is required")
endif()
if(NOT EXISTS "${INVENTORY}")
  message(FATAL_ERROR "hygiene_docs: ${INVENTORY} is missing")
endif()

# Each data row is "name<TAB>labels"; the name is the text before the first tab.
file(STRINGS "${INVENTORY}" hygiene_docs_rows REGEX "^[^#]")
set(hygiene_docs_present "")
foreach(line IN LISTS hygiene_docs_rows)
  string(FIND "${line}" "\t" hygiene_docs_at)
  if(hygiene_docs_at EQUAL -1)
    set(hygiene_docs_name "${line}")
  else()
    string(SUBSTRING "${line}" 0 ${hygiene_docs_at} hygiene_docs_name)
  endif()
  string(STRIP "${hygiene_docs_name}" hygiene_docs_name)
  if(NOT "${hygiene_docs_name}" STREQUAL "")
    list(APPEND hygiene_docs_present "${hygiene_docs_name}")
  endif()
endforeach()

set(hygiene_docs_required
  policy.claims_wording
  policy.claims_wording.self_test
  docs.api_names
  docs.api_names.self_test
  policy.notices
  policy.libretro_page policy.libretro_page.self_test
  abi.api_version
  abi.api_version.self_test)
set(hygiene_docs_missing "")
foreach(name IN LISTS hygiene_docs_required)
  if(NOT name IN_LIST hygiene_docs_present)
    list(APPEND hygiene_docs_missing "${name}")
  endif()
endforeach()
if(hygiene_docs_missing)
  list(JOIN hygiene_docs_missing ", " hygiene_docs_missing_text)
  message(FATAL_ERROR "hygiene_docs: no longer lists: ${hygiene_docs_missing_text}")
endif()
message(STATUS "hygiene_docs: the hygiene inventory lists every required documentation check")
