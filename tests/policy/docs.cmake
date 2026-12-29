# The document checks that need no build: size budgets, the compatibility
# page, the claims wording, the public API names and the licence notices. The
# ci and wasm32 lists include this file through tests.cmake, and the hygiene
# lane includes it too, where they also carry the hygiene label.
set(policy_docs_scripts ${CMAKE_CURRENT_LIST_DIR}/../cmake)
set(policy_docs_labels policy)
if(MUHTARI_HYGIENE)
  list(APPEND policy_docs_labels hygiene)
endif()

muhtari_add_test(NAME docs.budgets
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${policy_docs_scripts}/budgets.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)

muhtari_add_test(NAME docs.budgets.controls
  COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/policy/budget controls"
    -P ${CMAKE_CURRENT_LIST_DIR}/budgets.cmake
  LABELS ${policy_docs_labels} TIMEOUT 30)

# docs/compatibility.md equals tools/compat_doc.cmake's output over the
# ledger. The self test names a stale page and a
# ledger that claims more than it shows.
set(policy_compat_in -DLEDGER=${CMAKE_SOURCE_DIR}/tests/compat/ledger.csv
  -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/diag/expected.csv
  -DINVENTORY=${CMAKE_SOURCE_DIR}/tests/inventory/ci.txt)
set(policy_compat_cmd ${CMAKE_COMMAND} ${policy_compat_in}
  -DOUT=${CMAKE_BINARY_DIR}/policy/compatibility.md)
set(policy_compat_tool -P ${CMAKE_SOURCE_DIR}/tools/compat_doc.cmake)
muhtari_add_test(NAME policy.compat_doc_fresh
  COMMAND ${policy_compat_cmd} -DCHECK=${CMAKE_SOURCE_DIR}/docs/compatibility.md ${policy_compat_tool}
  LABELS ${policy_docs_labels} TIMEOUT 10)
# provisional: 10 s kept, ceil(2 x 0.38 s) is 1 s for eleven generator runs; macOS arm64 local, slowest of 10 runs alone (0.32 s) and one full ci run (0.38 s)
muhtari_add_test(NAME policy.compat_doc_fresh.self_test
  COMMAND ${CMAKE_COMMAND} -DTOOL=${CMAKE_SOURCE_DIR}/tools/compat_doc.cmake
    ${policy_compat_in} -DPAGE=${CMAKE_SOURCE_DIR}/docs/compatibility.md
    -DWORK=${CMAKE_BINARY_DIR}/policy/compat_doc_controls
    -P ${policy_docs_scripts}/compat_doc_controls.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)

# Each derived file has a notice, each notice has a file, and the libretro
# .info licence field agrees with both.
muhtari_add_test(NAME policy.notices
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${policy_docs_scripts}/notices.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)

# User-facing files carry the disclaimers and none overclaims. The self test is
# a tree whose README drops its disclaimer, whose .info and sweep page do not
# say that no title is verified playable, and whose page overclaims in mixed
# case; each file must be named.
muhtari_add_test(NAME policy.claims_wording
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${policy_docs_scripts}/claims_wording.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)
set(policy_docs_claims ${CMAKE_BINARY_DIR}/policy/claims_wording_fixture)
file(WRITE ${policy_docs_claims}/README.md "A readme without the disclaimer.\n")
file(WRITE ${policy_docs_claims}/libretro/muhtari_libretro.info.in
  "description = \"No universal title compatibility.\"\n")
file(WRITE ${policy_docs_claims}/docs/sweep-results.md "A sweep page without the statement.\n")
file(WRITE ${policy_docs_claims}/docs/example.md "Plays Every game at speed.\n")
set(policy_docs_cmd ${CMAKE_COMMAND} -DROOT=${policy_docs_claims} -P ${policy_docs_scripts}/claims_wording.cmake)
string(REPLACE ";" "$<SEMICOLON>" policy_docs_cmd "${policy_docs_cmd}")
muhtari_add_test(NAME policy.claims_wording.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${policy_docs_cmd}" -DCODE=1
    "-DREGEX=README[.]md: missing.*info[.]in: missing .no title.*sweep-results[.]md: missing.*example[.]md: overclaims"
    -P ${policy_docs_scripts}/expect_fail.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)

# Every public name in the header appears in the embedding guide, and the
# guide names nothing the header lacks. The self test is a header declaring a
# call its guide omits beside a guide naming a call its header lacks, and
# expects both named.
muhtari_add_test(NAME docs.api_names
  COMMAND ${CMAKE_COMMAND} -DHEADER=${CMAKE_SOURCE_DIR}/include/muhtari.h
    -DDOC=${CMAKE_SOURCE_DIR}/docs/embedding.md -P ${policy_docs_scripts}/api_names.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)
set(policy_docs_names ${CMAKE_BINARY_DIR}/policy/api_names_fixture)
file(WRITE ${policy_docs_names}/muhtari.h "#define MUHTARI_KEPT 1\nint muhtari_added(void);\n")
file(WRITE ${policy_docs_names}/embedding.md "Use `MUHTARI_KEPT` and `muhtari_removed`.\n")
set(policy_docs_cmd ${CMAKE_COMMAND} -DHEADER=${policy_docs_names}/muhtari.h
  -DDOC=${policy_docs_names}/embedding.md -P ${policy_docs_scripts}/api_names.cmake)
string(REPLACE ";" "$<SEMICOLON>" policy_docs_cmd "${policy_docs_cmd}")
muhtari_add_test(NAME docs.api_names.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${policy_docs_cmd}" -DCODE=1
    "-DREGEX=muhtari_added is declared in the header but the guide never names it.*muhtari_removed is named in the guide but the header does not declare it"
    -P ${policy_docs_scripts}/expect_fail.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)
