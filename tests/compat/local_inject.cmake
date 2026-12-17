# The local driver's fault injector (local_fixture.cmake only). Passed to
# local.cmake as its EMULATOR:
#   cmake -P local_inject.cmake -- <program> <args>...
# MUHTARI_INJECT_RULES is a list of rules, each "TOKENS|ACTION[|ARG|STATUS]".
# A rule applies when every comma-separated token is one of the arguments, or
# ends one after a "/". The first rule that applies wins:
#   crash              exit 139 with no output
#   hang|SECONDS       print nothing for SECONDS, then exit 0, so a killed
#                      or an outlived run leaves no process behind
#   line|TEXT|STATUS   print TEXT and exit with STATUS
# With no rule the program runs, through MUHTARI_INJECT_EMULATOR when a
# cross-compiled one needs it, and its output and status pass through.
set(args "")
set(forward FALSE)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE ${last})
  if(forward)
    # A ";why=" predicate must stay one argument.
    string(REPLACE ";" "\\;" arg "${CMAKE_ARGV${i}}")
    list(APPEND args "${arg}")
  elseif(CMAKE_ARGV${i} STREQUAL "--")
    set(forward TRUE)
  endif()
endforeach()

set(rules "$ENV{MUHTARI_INJECT_RULES}")
foreach(rule IN LISTS rules)
  string(REPLACE "|" ";" rule "${rule}")
  list(POP_FRONT rule tokens action)
  string(REPLACE "," ";" tokens "${tokens}")
  set(applies TRUE)
  foreach(token IN LISTS tokens)
    set(found FALSE)
    foreach(arg IN LISTS args)
      string(FIND "/${arg}" "/${token}" at REVERSE)
      string(LENGTH "/${arg}" arg_length)
      string(LENGTH "/${token}" token_length)
      math(EXPR tail "${arg_length} - ${token_length}")
      if(NOT at EQUAL -1 AND at EQUAL tail)
        set(found TRUE)
        break()
      endif()
    endforeach()
    if(NOT found)
      set(applies FALSE)
      break()
    endif()
  endforeach()
  if(NOT applies)
    continue()
  endif()
  if(action STREQUAL "crash")
    cmake_language(EXIT 139)
  elseif(action STREQUAL "hang")
    list(GET rule 0 seconds)
    string(TIMESTAMP started "%s")
    set(now ${started})
    math(EXPR until "${started} + ${seconds}")
    while(now LESS until)
      string(TIMESTAMP now "%s")
    endwhile()
    cmake_language(EXIT 0)
  elseif(action STREQUAL "line")
    list(GET rule 0 text)
    list(GET rule 1 status)
    execute_process(COMMAND ${CMAKE_COMMAND} -E echo "${text}")
    cmake_language(EXIT ${status})
  endif()
  message(FATAL_ERROR "local inject: unknown action")
endforeach()

execute_process(COMMAND $ENV{MUHTARI_INJECT_EMULATOR} ${args} RESULT_VARIABLE status)
if(NOT status MATCHES "^[0-9]+$")
  set(status 139)
endif()
cmake_language(EXIT ${status})
