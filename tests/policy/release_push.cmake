# The release-push guard, run as
#   cmake -DROOT=<source dir> -P release_push.cmake
#   cmake -DROOT=<source dir> -DSELFTEST=ON -DWORK=<scratch dir>
#         -P release_push.cmake
# Fault prevented: a release-please push to main running the direct heavy jobs
# a second time beside release.yml's called CI, or a guard that skips real
# changes. It reads ci.yml and requires release_push in the changes outputs,
# the push branch conditioned on !inputs.ref, and the release_push guard on
# every direct job except changes (ci-required included). It reads release.yml
# and nightly.yml and requires their triggers and call jobs to stay enabled.
# The self-test requires the unmodified ci.yml to pass, then removes the build
# guard and the !inputs.ref condition and requires each to be named.
cmake_minimum_required(VERSION 3.25)

# One top-level job block: its header and every line indented four spaces or
# more, up to the next job or key.
function(release_push_block name content out)
  string(REGEX MATCH "\n  ${name}:\n((    [^\n]*\n|\n)*)" block "${content}")
  set(${out} "${block}" PARENT_SCOPE)
endfunction()

# Every problem with the guard, one per line; empty means it holds. content is
# ci.yml's text so a fixture can pass a modified copy; root supplies the two
# external workflows.
function(release_push_problems content root out)
  set(bad "")
  release_push_block(changes "${content}" changes_job)
  if(changes_job STREQUAL "")
    list(APPEND bad "job changes is missing")
  else()
    if(NOT changes_job MATCHES "\n      release_push: .*steps\\.classify\\.outputs\\.release_push")
      list(APPEND bad "changes must output release_push")
    endif()
    if(NOT changes_job MATCHES "github.event_name == 'push' && !inputs.ref")
      list(APPEND bad "changes must condition its push branch on !inputs.ref")
    endif()
  endif()

  string(FIND "${content}" "\njobs:\n" jobs_at)
  if(jobs_at EQUAL -1)
    list(APPEND bad "ci.yml has no jobs")
  else()
    string(SUBSTRING "${content}" ${jobs_at} -1 jobs_text)
    string(REGEX MATCHALL "\n  [a-z0-9-]+:\n" job_lines "${jobs_text}")
    foreach(job_line IN LISTS job_lines)
      string(STRIP "${job_line}" job_name)
      string(REPLACE ":" "" job_name "${job_name}")
      if(job_name STREQUAL "changes")
        continue()
      endif()
      release_push_block("${job_name}" "${content}" block)
      if(NOT block MATCHES "\n    if:[^\n]*needs\\.changes\\.outputs\\.release_push != 'true'")
        list(APPEND bad "job ${job_name} is missing the release_push guard")
      endif()
    endforeach()
  endif()

  file(READ "${root}/.github/workflows/release.yml" release)
  if(NOT release MATCHES "\n  push:\n    branches: \\[main\\]\n")
    list(APPEND bad "release.yml must keep its push-to-main trigger")
  endif()
  if(NOT release MATCHES "\n  schedule:\n")
    list(APPEND bad "release.yml must keep its schedule trigger")
  endif()
  release_push_block(release-ci "${release}" release_ci)
  release_push_block(release-equality "${release}" release_equality)
  if(NOT release_ci MATCHES "uses: \\./\\.github/workflows/ci\\.yml")
    list(APPEND bad "release.yml must keep its release-ci call")
  endif()
  if(NOT release_equality MATCHES "uses: \\./\\.github/workflows/be-equality\\.yml")
    list(APPEND bad "release.yml must keep its release-equality call")
  endif()

  file(READ "${root}/.github/workflows/nightly.yml" nightly)
  if(NOT nightly MATCHES "\n  schedule:\n")
    list(APPEND bad "nightly.yml must keep its schedule trigger")
  endif()
  if(NOT nightly MATCHES "\n  pull_request:\n")
    list(APPEND bad "nightly.yml must keep its pull-request trigger")
  endif()
  release_push_block(platforms "${nightly}" platforms_job)
  if(NOT platforms_job MATCHES "uses: \\./\\.github/workflows/ci\\.yml")
    list(APPEND bad "nightly.yml must keep its platforms call")
  endif()

  set(${out} "${bad}" PARENT_SCOPE)
endfunction()

if(SELFTEST)
  if("${ROOT}" STREQUAL "")
    message(FATAL_ERROR "release_push: -DROOT is required with -DSELFTEST=ON")
  endif()
  file(READ "${ROOT}/.github/workflows/ci.yml" workflow)

  # The unmodified workflow must pass: a newly added job without the guard is
  # caught here, not only by the fault copies below.
  release_push_problems("${workflow}" "${ROOT}" problems)
  if(problems)
    list(JOIN problems "\n  " problems)
    message(FATAL_ERROR "release_push self-test: the unmodified ci.yml is broken:\n  ${problems}")
  endif()

  # Fixture: the build job loses its guard.
  release_push_block(build "${workflow}" build_block)
  if(build_block STREQUAL "")
    message(FATAL_ERROR "release_push self-test: ci.yml has no build job")
  endif()
  string(REPLACE " && needs.changes.outputs.release_push != 'true'" "" build_noguard "${build_block}")
  if(build_noguard STREQUAL build_block)
    message(FATAL_ERROR "release_push self-test: removing the build guard changed nothing")
  endif()
  string(REPLACE "${build_block}" "${build_noguard}" no_build_guard "${workflow}")
  release_push_problems("${no_build_guard}" "${ROOT}" problems)
  list(JOIN problems "\n  " joined)
  if(NOT joined MATCHES "job build is missing the release_push guard")
    message(FATAL_ERROR "release_push self-test: a removed build guard was not named:\n  ${joined}")
  endif()

  # Fixture: the push branch loses its !inputs.ref bypass.
  string(REPLACE "github.event_name == 'push' && !inputs.ref" "github.event_name == 'push'" no_bypass "${workflow}")
  if("${no_bypass}" STREQUAL "${workflow}")
    message(FATAL_ERROR "release_push self-test: removing the inputs.ref bypass changed nothing")
  endif()
  release_push_problems("${no_bypass}" "${ROOT}" problems)
  list(JOIN problems "\n  " joined)
  if(NOT joined MATCHES "!inputs.ref")
    message(FATAL_ERROR "release_push self-test: a removed inputs.ref bypass was not named:\n  ${joined}")
  endif()

  message(STATUS "release_push self-test: a removed build guard and a lost inputs.ref bypass are named")
  return()
endif()

if("${ROOT}" STREQUAL "")
  message(FATAL_ERROR "release_push: -DROOT is required")
endif()
file(READ "${ROOT}/.github/workflows/ci.yml" workflow)
release_push_problems("${workflow}" "${ROOT}" problems)
if(problems)
  list(JOIN problems "\n  " problems)
  message(FATAL_ERROR "release_push:\n  ${problems}")
endif()
message(STATUS "release_push: every direct job is guarded and Release and Nightly stay enabled")
