# One isolated, bounded Linux frontend launch, run as
#   cmake -DRETROARCH=... -DCORE=... -DINFO=... -DVERSION=... -DTEMPLATE=...
#         -DRA_DIR=... -DFRAMES=... -DROM=... -DSHOT=... -DSAVE_DIR=...
#         -DTIMEOUT=... -P run_frontend.cmake
# Fault prevented: a launch whose exit status hides a core that never loaded.
# RetroArch can fall through to its menu and still exit 0, so the evidence is
# the log: it must name the core file and the core's own log line, the .info's
# declared version must match the dispatched release, and the log must not
# contain a load failure. All state lives under RA_DIR, which is recreated on
# every run; TIMEOUT bounds the frontend itself.
cmake_minimum_required(VERSION 3.25)
foreach(var RETROARCH CORE INFO VERSION TEMPLATE RA_DIR FRAMES ROM SHOT SAVE_DIR TIMEOUT)
  if("${${var}}" STREQUAL "")
    message(FATAL_ERROR "run_frontend: -D${var} is required")
  endif()
endforeach()
if(NOT TIMEOUT MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "run_frontend: -DTIMEOUT must be a positive integer, not '${TIMEOUT}'")
endif()
if(NOT VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
  message(FATAL_ERROR "run_frontend: -DVERSION must be a release version, not '${VERSION}'")
endif()
if(NOT FRAMES MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "run_frontend: -DFRAMES must be a positive integer, not '${FRAMES}'")
endif()
foreach(var RETROARCH CORE INFO TEMPLATE ROM)
  if(NOT EXISTS "${${var}}" OR IS_DIRECTORY "${${var}}")
    message(FATAL_ERROR "run_frontend: -D${var} does not name a file: ${${var}}")
  endif()
endforeach()
foreach(var RA_DIR SHOT SAVE_DIR)
  get_filename_component(${var} "${${var}}" REALPATH)
endforeach()
cmake_path(GET RA_DIR ROOT_PATH root)
if(RA_DIR STREQUAL root)
  message(FATAL_ERROR "run_frontend: -DRA_DIR cannot be the filesystem root")
endif()
foreach(var "${SAVE_DIR}" "${SHOT}")
  cmake_path(IS_PREFIX RA_DIR "${var}" NORMALIZE inside)
  if(inside)
    message(FATAL_ERROR "run_frontend: ${var} must live outside -DRA_DIR")
  endif()
endforeach()

get_filename_component(core_name "${CORE}" NAME)
get_filename_component(info_name "${INFO}" NAME)
string(REGEX REPLACE "\\.[^.]*$" "" core_stem "${core_name}")
string(REGEX REPLACE "\\.[^.]*$" "" info_stem "${info_name}")
if(NOT core_stem STREQUAL info_stem)
  message(FATAL_ERROR "run_frontend: core '${core_name}' and info '${info_name}' are not the same core")
endif()

# The expected version comes from the release's own .info, never from a
# release string hardcoded here, and it must name the dispatched release.
file(STRINGS "${INFO}" version_lines REGEX "^display_version[ \t]*=")
list(LENGTH version_lines version_count)
if(NOT version_count EQUAL 1)
  message(FATAL_ERROR "run_frontend: ${INFO} must declare exactly one display_version, found ${version_count}")
endif()
list(GET version_lines 0 version_line)
string(REGEX REPLACE "^display_version[ \t]*=[ \t]*\"([^\"]*)\".*$" "\\1" display_version "${version_line}")
if(display_version STREQUAL version_line OR display_version STREQUAL "")
  message(FATAL_ERROR "run_frontend: ${INFO} has a malformed display_version line: ${version_line}")
endif()
if(NOT display_version STREQUAL VERSION)
  message(FATAL_ERROR "run_frontend: ${INFO} declares ${display_version}, dispatched ${VERSION}")
endif()

# The log never prints display_version, so the core's identity is its own
# [libretro INFO] <corename>: line, observed on the hosted run. The corename
# comes from the same .info as the version asserted above.
file(STRINGS "${INFO}" corename_lines REGEX "^corename[ \t]*=")
list(LENGTH corename_lines corename_count)
if(NOT corename_count EQUAL 1)
  message(FATAL_ERROR "run_frontend: ${INFO} must declare exactly one corename, found ${corename_count}")
endif()
list(GET corename_lines 0 corename_line)
string(REGEX REPLACE "^corename[ \t]*=[ \t]*\"([^\"]*)\".*$" "\\1" corename "${corename_line}")
if(corename STREQUAL corename_line OR corename STREQUAL "")
  message(FATAL_ERROR "run_frontend: ${INFO} has a malformed corename line: ${corename_line}")
endif()

file(REMOVE_RECURSE "${RA_DIR}")
foreach(sub home config data cache tmp cores info states shots system)
  file(MAKE_DIRECTORY "${RA_DIR}/${sub}")
endforeach()
file(MAKE_DIRECTORY "${SAVE_DIR}")
file(COPY_FILE "${CORE}" "${RA_DIR}/cores/${core_name}")
file(COPY_FILE "${INFO}" "${RA_DIR}/info/${info_name}")
configure_file("${TEMPLATE}" "${RA_DIR}/test.cfg" @ONLY)
get_filename_component(shot_dir "${SHOT}" DIRECTORY)
file(MAKE_DIRECTORY "${shot_dir}")
file(REMOVE "${SHOT}")

string(TIMESTAMP start "%s")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "HOME=${RA_DIR}/home" "XDG_CONFIG_HOME=${RA_DIR}/config" "XDG_DATA_HOME=${RA_DIR}/data"
    "XDG_CACHE_HOME=${RA_DIR}/cache" "TMPDIR=${RA_DIR}/tmp"
    "${RETROARCH}" --verbose --config "${RA_DIR}/test.cfg" -L "${RA_DIR}/cores/${core_name}"
    "--max-frames=${FRAMES}" --max-frames-ss "--max-frames-ss-path=${SHOT}" "${ROM}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE log
  ERROR_VARIABLE log
  TIMEOUT ${TIMEOUT})
string(TIMESTAMP finish "%s")
math(EXPR seconds "${finish} - ${start}")
file(WRITE "${RA_DIR}/retroarch.log" "${log}")
if(NOT result STREQUAL "0")
  message(FATAL_ERROR "run_frontend: the frontend exited with '${result}'. Its log:\n${log}")
endif()
if(NOT EXISTS "${SHOT}")
  message(FATAL_ERROR "run_frontend: the frontend wrote no screenshot at ${SHOT}. Its log:\n${log}")
endif()
file(SIZE "${SHOT}" shot_size)
if(shot_size EQUAL 0)
  message(FATAL_ERROR "run_frontend: the screenshot at ${SHOT} is empty. Its log:\n${log}")
endif()

# Exit status alone is not evidence: require the core file's name and the
# core's own log line, and reject the documented load failures.
string(REPLACE "\n" ";" log_lines "${log}")
set(core_path_line "")
set(core_version_line "")
foreach(line IN LISTS log_lines)
  if(core_path_line STREQUAL "")
    string(FIND "${line}" "${core_name}" core_at)
    if(NOT core_at EQUAL -1)
      set(core_path_line "${line}")
    endif()
  endif()
  if(core_version_line STREQUAL "")
    string(FIND "${line}" "[libretro INFO] ${corename}:" version_at)
    if(NOT version_at EQUAL -1)
      set(core_version_line "${line}")
    endif()
  endif()
endforeach()
if(core_path_line STREQUAL "")
  message(FATAL_ERROR "run_frontend: the log never names ${core_name}. Its log:\n${log}")
endif()
if(core_version_line STREQUAL "")
  message(FATAL_ERROR "run_frontend: the log never names the core ${corename}. Its log:\n${log}")
endif()
foreach(pattern "Failed to load" "Failed to open libretro core" "Failed to load content")
  string(FIND "${log}" "${pattern}" bad_at)
  if(NOT bad_at EQUAL -1)
    message(FATAL_ERROR "run_frontend: the log contains '${pattern}'. Its log:\n${log}")
  endif()
endforeach()

message(STATUS "core_path_line ${core_path_line}")
message(STATUS "core_version_line ${core_version_line}")
message(STATUS "core_display_version ${display_version}")
message(STATUS "frontend_seconds ${seconds}")
message(STATUS "run_frontend: ${FRAMES} frames, screenshot ${SHOT} (${shot_size} bytes)")
