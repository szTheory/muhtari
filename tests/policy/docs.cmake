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
# a tree whose README drops its disclaimer, whose .info, sweep page and
# libretro page do not say that no title is verified playable, and whose
# documents overclaim in mixed case; each file must be named.
muhtari_add_test(NAME policy.claims_wording
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${policy_docs_scripts}/claims_wording.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)
set(policy_docs_claims ${CMAKE_BINARY_DIR}/policy/claims_wording_fixture)
file(WRITE ${policy_docs_claims}/README.md "A readme without the disclaimer.\n")
file(WRITE ${policy_docs_claims}/libretro/muhtari_libretro.info.in
  "description = \"No universal title compatibility.\"\n")
file(WRITE ${policy_docs_claims}/docs/sweep-results.md "A sweep page without the statement.\n")
file(WRITE ${policy_docs_claims}/docs/example.md "Plays Every game at speed.\n")
file(WRITE ${policy_docs_claims}/libretro/upstream/muhtari.md "A page without the statement.\n")
file(WRITE ${policy_docs_claims}/libretro/upstream/README.md "The core is Fully Compatible.\n")
set(policy_docs_cmd ${CMAKE_COMMAND} -DROOT=${policy_docs_claims} -P ${policy_docs_scripts}/claims_wording.cmake)
string(REPLACE ";" "$<SEMICOLON>" policy_docs_cmd "${policy_docs_cmd}")
muhtari_add_test(NAME policy.claims_wording.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${policy_docs_cmd}" -DCODE=1
    "-DREGEX=README[.]md: missing.*info[.]in: missing .no title.*sweep-results[.]md: missing.*upstream/muhtari[.]md: missing.*example[.]md: overclaims.*upstream/README[.]md: overclaims"
    -P ${policy_docs_scripts}/expect_fail.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)

# The compared parts of the page drafted for libretro's documentation agree
# with the sources libretro_page.cmake names. The self test is a tree whose page
# disagrees in each kind of way the check looks for, so each message must
# appear, in the script's order.
muhtari_add_test(NAME policy.libretro_page
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${policy_docs_scripts}/libretro_page.cmake
  LABELS ${policy_docs_labels} TIMEOUT 10)
set(policy_docs_page ${CMAKE_BINARY_DIR}/policy/libretro_page_fixture)
file(WRITE ${policy_docs_page}/libretro/libretro.c [==[
#define LR_WIDTH 320u
#define LR_HEIGHT 242u
#define LR_MAX_HEIGHT 293u
static const struct retro_controller_description pad_types[] = {
    {"Auto", 1u},
    {"Gun", 2u},
};
static struct retro_core_option_v2_definition options_v2[] = {
    {.key = "muhtari_one",
     .values = {{"a", "Alpha"}, {"b", "Beta"}, {NULL, NULL}},
     .default_value = "a"},
    {.key = "muhtari_values",
     .values = {{"a", "Alpha"},
                {"b", "Beta"},
                {NULL, NULL}},
     .default_value = "a"},
    {.key = "muhtari_two", .values = {{"a", "Alpha"}, {NULL, NULL}}, .default_value = "a"},
    {.key = "muhtari_twice", .values = {{"a", "Alpha"}, {NULL, NULL}}, .default_value = "a"},
    {.key = NULL},
};
]==])
file(WRITE ${policy_docs_page}/src/instance.c [==[
    info.fps_num = 60u;
    info.fps_den = 1u;
    info.par_num = 6u;
    info.par_den = 7u;
    info.sample_rate_num = 48000u;
        info.height = 292u;
        info.fps_num = 50u;
        info.fps_den = 1u;
        info.par_num = 1u;
        info.par_den = 1u;
]==])
file(WRITE ${policy_docs_page}/ASSET_POLICY.md [==[
| BIOS (libretro `some.rom`) | `00000000` | `aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa` |
]==])
file(WRITE ${policy_docs_page}/libretro/upstream/muhtari_libretro.info [==[
# Fixture
display_name = "Right name"
license = "MIT, Zlib"
database = "Some database"
supported_extensions = "a78|bin"
savestate = "true"
savestate_features = "serialized"
libretro_saves = "true"
core_options = "true"
cheats = "false"
disk_control = "false"
load_subsystem = "false"
firmware0_path = "gone.rom"
firmware0_opt = "true"
firmware1_path = "some.rom"
firmware1_opt = "true"
]==])
file(WRITE ${policy_docs_page}/libretro/upstream/muhtari.md [==[
# Wrong name

MIT, version 9.8.7

## Extensions

- .a78
- .rom

## BIOS

| some.rom | A BIOS | bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb |

## Features

| Saves | ✔ |
| States | ✕ |
| Rewind | ✔ |
| Netplay | ✔ |
| Core Options | ✔ |
| RetroArch Cheats | ✕ |
| Disk Control | ✕ |

## Core options

- **One** [muhtari_one] (Alpha|**Beta**)
- **Values** [muhtari_values] (**Alpha**|Gamma)
- **Twice** [muhtari_twice] (**Alpha**)
- **Twice** [muhtari_twice] (**Alpha**)
- **Three** [muhtari_three] (**Alpha**)

## User 1 - 2 device types

- **Auto** - Joypad - The default.
- Wheel - Mouse - Not in the core.

```
Copyright (c) One
```
]==])
file(WRITE ${policy_docs_page}/THIRD-PARTY-NOTICES.md [==[
- **Licence:** BSD-3-Clause

```
Copyright (c) One
```

- **Licence:** BSD-3-Clause

```
Copyright (c) Two
```
]==])
file(WRITE ${policy_docs_page}/tests/inventory/ci.txt "libretro.host.state\tlibretro\n")
set(policy_docs_cmd ${CMAKE_COMMAND} -DROOT=${policy_docs_page} -P ${policy_docs_scripts}/libretro_page.cmake)
string(REPLACE ";" "$<SEMICOLON>" policy_docs_cmd "${policy_docs_cmd}")
string(JOIN ".*" policy_docs_messages
  "option muhtari_one: page default"
  "option muhtari_values: page values 'Alpha[|]Gamma', core values 'Alpha[|]Beta'"
  "option muhtari_two: missing from the page"
  "option muhtari_twice: listed more than once"
  "option muhtari_three: not in the core"
  "device Gun: missing from the page"
  "device Wheel: not in the core"
  "page: firmware path gone[.]rom missing"
  "page: firmware some[.]rom md5 'b+', ASSET_POLICY[.]md 'a+'"
  "page: firmware some[.]rom Optional mark"
  "page: extension [.]bin missing"
  "page: extension [.]rom not in the info file"
  "page: database link Some database missing"
  "page: heading # Right name missing"
  "page: licence MIT not linked"
  "page: licence Zlib missing"
  "core provided FPS is 60/1 for NTSC games and 50/1 for PAL games"
  "core provided aspect ratio is 960/847 for NTSC games and 80/73 for PAL games"
  "page: feature States: marked"
  "page: feature Netplay: marked"
  "page: feature Subsystem: no row"
  "page: BSD-3-Clause text missing: Copyright .c. Two"
  "page: product version 9[.]8[.]7"
  "rewind: marked supported, but libretro[.]host[.]state_rewind")
muhtari_add_test(NAME policy.libretro_page.self_test
  COMMAND ${CMAKE_COMMAND} "-DCMD=${policy_docs_cmd}" -DCODE=1
    "-DREGEX=${policy_docs_messages}"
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
