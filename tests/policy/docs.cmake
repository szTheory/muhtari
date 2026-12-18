# The document checks that need no build: size budgets and the compatibility
# page. The ci and wasm32 lists include this file through tests.cmake, and the
# hygiene lane includes it too, where they also carry the hygiene label.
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
