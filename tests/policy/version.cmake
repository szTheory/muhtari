# Check both the shipped version and the two candidates for the next release.
set(version_labels policy)
if(MUHTARI_HYGIENE)
  list(APPEND version_labels hygiene)
endif()
set(version_script ${CMAKE_CURRENT_LIST_DIR}/../cmake/single_version.cmake)
muhtari_add_test(NAME release.single_version_source
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${version_script}
  LABELS ${version_labels} TIMEOUT 30)
muhtari_add_test(NAME release.single_version_source.next
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DNEXT=ON -P ${version_script}
  LABELS ${version_labels} TIMEOUT 30)
