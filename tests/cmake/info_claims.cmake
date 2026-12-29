# libretro .info claims check, run as
#   cmake -DINFO=<file.info> -DINVENTORY=<inventory.txt> -P info_claims.cmake
# Fault prevented: the .info promises a capability no test exercises.
# RetroArch turns features on from these keys, so every key set to "true"
# must map to a test, and that test must be in the inventory. With savestate
# "true", the one savestate_features line must name a level that maps to a
# test too: the level, not the "true", turns rewind, run-ahead and netplay on.
# A description over 512 characters, the core-info template's limit, fails too.
foreach(var INFO INVENTORY)
  if(NOT DEFINED ${var} OR NOT EXISTS "${${var}}")
    message(FATAL_ERROR "info_claims: -D${var} must name an existing file")
  endif()
endforeach()

# Claim to the test that proves it. is_experimental is a warning label, not
# a capability, so it needs no test.
set(claim_supports_no_game libretro.host.xrgb8888)
set(claim_memory_descriptors libretro.host.souper)
set(claim_input_descriptors libretro.host.devices)
set(claim_core_options libretro.host.options)
set(claim_firmware0_opt libretro.host.bios)
set(claim_firmware1_opt libretro.host.bios)
set(claim_firmware2_opt libretro.host.hsc_firmware)
set(claim_libretro_saves libretro.host.battery)
set(claim_savestate libretro.host.state)
# Save-state levels. "deterministic" (run-ahead and netplay) has no test.
set(claim_level_basic libretro.host.state)
set(claim_level_serialized libretro.host.state_rewind)
set(exempt is_experimental)

file(STRINGS "${INVENTORY}" inventory)

# Fails unless test is a row of the inventory.
function(info_claims_require claim test)
  string(REPLACE "." "\\." name "${test}")
  set(found ${inventory})
  list(FILTER found INCLUDE REGEX "^${name}\t")
  if(NOT found)
    message(FATAL_ERROR "info_claims: ${claim} needs ${test}, which is not in ${INVENTORY}")
  endif()
endfunction()

file(STRINGS "${INFO}" lines REGEX "^[a-z_0-9]+ = \"true\"$")
foreach(line IN LISTS lines)
  string(REGEX REPLACE " = .*" "" key "${line}")
  if(key IN_LIST exempt)
    continue()
  endif()
  if(NOT DEFINED claim_${key})
    message(FATAL_ERROR "info_claims: ${key} = \"true\" maps to no test")
  endif()
  info_claims_require(${key} ${claim_${key}})
  if(key STREQUAL "savestate")
    file(STRINGS "${INFO}" levels REGEX "^savestate_features = ")
    list(LENGTH levels level_count)
    if(NOT level_count EQUAL 1)
      message(FATAL_ERROR "info_claims: savestate = \"true\" needs one savestate_features line, "
        "found ${level_count}")
    endif()
    string(REGEX REPLACE "^savestate_features = \"([a-z]*)\"$" "\\1" level "${levels}")
    if(NOT DEFINED claim_level_${level})
      message(FATAL_ERROR "info_claims: ${levels} maps to no test")
    endif()
    info_claims_require("${levels}" ${claim_level_${level}})
  endif()
endforeach()
# A file without a description line is not this check's concern.
file(READ "${INFO}" info_text)
if(info_text MATCHES "(^|\n)description = \"([^\"\n]*)\"")
  string(LENGTH "${CMAKE_MATCH_2}" description_length)
  if(description_length GREATER 512)
    message(FATAL_ERROR "info_claims: description is ${description_length} characters, over 512")
  endif()
endif()
list(LENGTH lines count)
message(STATUS "info_claims: ${count} \"true\" line(s), each backed by a test or exempt")
