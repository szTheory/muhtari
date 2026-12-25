# The API version check needs no build: it reads the header and the versioned
# API tests. The ci and nofp lists include this file through tests.cmake, and
# the hygiene lane includes it too, where it also carries the hygiene label.
set(abi_api_version_scripts ${CMAKE_CURRENT_LIST_DIR}/../cmake)
set(abi_api_version_expect_fail ${CMAKE_CURRENT_LIST_DIR}/../cmake/expect_fail.cmake)
set(abi_api_version_labels abi)
if(MUHTARI_HYGIENE)
  list(APPEND abi_api_version_labels hygiene)
endif()

# Every header name is in a versioned API test. The self test reads a copy of
# the header with one extra field and expects that field named.
muhtari_add_test(NAME abi.api_version
  COMMAND ${CMAKE_COMMAND} -DHEADER=${PROJECT_SOURCE_DIR}/include/muhtari.h
    -DAPI_DIR=${PROJECT_SOURCE_DIR}/tests/api -P ${abi_api_version_scripts}/api_version.cmake
  LABELS ${abi_api_version_labels} TIMEOUT 10)
file(READ ${PROJECT_SOURCE_DIR}/include/muhtari.h abi_api_version_header)
string(REPLACE "uint32_t max_audio_samples;"
  "uint32_t max_audio_samples;\n    uint32_t untested_field;" abi_api_version_header "${abi_api_version_header}")
file(WRITE ${PROJECT_BINARY_DIR}/tests/abi/extra_field.h "${abi_api_version_header}")
set(abi_api_version_cmd ${CMAKE_COMMAND} -DHEADER=${PROJECT_BINARY_DIR}/tests/abi/extra_field.h
  -DAPI_DIR=${PROJECT_SOURCE_DIR}/tests/api -P ${abi_api_version_scripts}/api_version.cmake)
string(REPLACE ";" "$<SEMICOLON>" abi_api_version_cmd "${abi_api_version_cmd}")
muhtari_add_test(NAME abi.api_version.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${abi_api_version_cmd}" -DCODE=1
    "-DREGEX=in no tests/api/vK.c with K <= 8: untested_field" -P ${abi_api_version_expect_fail}
  LABELS ${abi_api_version_labels} TIMEOUT 10)
