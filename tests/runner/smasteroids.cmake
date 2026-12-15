# Verify the independently observed P1 projectile using the pinned sample.
set(payload ea064a0e2f00b0b2a0e45402277a2b8e812d413a19fa906d88b1af490536b717)
set(before c09246048f61d72306530b39db615b40bbf054c37b41053863fa3bc8550953e9)
set(fired 1ce588838a9e2cbda94639bfa51dbbedc87345416ada4aa90e65d40c1c2160e7)
set(omitted 4bbe5e2a42c3372377f3ac7c62c1cb5a9f3a7d093a47453604da4e0f44b5aefe)
set(released 237a3ae51a3525a9ae4c33922a71fcbaebb472a1e86d3d3b24864959c18604f6)
set(neutral "|......|......|...BB|\n")

function(check_replay branch input expected)
  string(REPEAT "${neutral}" 19 lead)
  string(REPEAT "${input}" 9 hold)
  string(REPEAT "${neutral}" 2 tail)
  set(movie "${OUT}/${branch}.movie")
  file(WRITE "${movie}" "muhtari-movie 1\nport1 proline\nport2 proline\nregion ntsc\nboot fast\nrom-sha256 ${payload}\n${lead}${hold}${tail}")
  execute_process(COMMAND ${EMULATOR} "${RUNNER}" --movie "${movie}"
    --hash-frame 19 --hash-frame 27 --hash-frame 30 "${ROM}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE hashes ERROR_VARIABLE err)
  if(NOT rc STREQUAL "0" OR NOT err STREQUAL "")
    message(FATAL_ERROR "smasteroids ${branch} replay: exit ${rc}\n${err}")
  endif()

  set(wanted "frame 19 sha256 ${before}\nframe 27 sha256 ${expected}\nframe 30 sha256 ${released}\n")
  string(REPLACE "\r\n" "\n" hashes "${hashes}")
  string(REGEX MATCHALL "frame [0-9]+ sha256 [0-9a-f]+\n" frame_lines "${hashes}")
  list(JOIN frame_lines "" observed)
  if(NOT observed STREQUAL wanted)
    message(FATAL_ERROR "smasteroids ${branch} frame hashes differed\nExpected:\n${wanted}Got:\n${hashes}")
  endif()
endfunction()

check_replay(positive "|.....2|......|...BB|\n" "${fired}")
check_replay(omission "${neutral}" "${omitted}")
