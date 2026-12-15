# Check the initial, moved and post-release square in the owned scene.
set(payload 10c7f3926e432424ce8f3af357c7aea9255f526bbd164f194ac0ccd7af27bf16)
set(left 06aecc00aeec4bb5f2baff5c04df24cb3b978271f359051fd95f178dc9bc9d2f)
set(right a3866d71c6eb023ffbbfe6e985d532c1ee4b4d0c86547d77c6145c53bc90f45b)
set(neutral "|......|......|...BB|\n")

function(check_replay branch input expected)
  string(REPEAT "${neutral}" 19 lead)
  string(REPEAT "${input}" 9 hold)
  string(REPEAT "${neutral}" 6 tail)
  set(movie "${OUT}/${branch}.movie")
  file(WRITE "${movie}" "muhtari-movie 1\nport1 proline\nport2 proline\nregion ntsc\nboot fast\nrom-sha256 ${payload}\n${lead}${hold}${tail}")
  execute_process(COMMAND ${EMULATOR} "${RUNNER}" --movie "${movie}"
    --hash-frame 19 --hash-frame 27 --hash-frame 34 "${ROM}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE hashes ERROR_VARIABLE err)
  if(NOT rc STREQUAL "0" OR NOT err STREQUAL "")
    message(FATAL_ERROR "SuperGame motion ${branch}: exit ${rc}\n${err}")
  endif()

  set(wanted "frame 19 sha256 ${left}\nframe 27 sha256 ${expected}\nframe 34 sha256 ${expected}\n")
  string(REPLACE "\r\n" "\n" hashes "${hashes}")
  string(REGEX MATCHALL "frame [0-9]+ sha256 [0-9a-f]+\n" frame_lines "${hashes}")
  list(JOIN frame_lines "" observed)
  if(NOT observed STREQUAL wanted)
    message(FATAL_ERROR "SuperGame motion ${branch} frame hashes differed\nExpected:\n${wanted}Got:\n${hashes}")
  endif()
endfunction()

check_replay(action "|...R..|......|...BB|\n" "${right}")
check_replay(omission "${neutral}" "${left}")
