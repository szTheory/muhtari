#!/bin/sh
# The published runner's first-use sweep check from a runner archive, run as
#   check_runner_archive.sh ARCHIVE PLATFORM RUNGS EXIT [REASON]
# Fault prevented: a platform's packaged runner cannot be extracted, or its
# --sweep output disagrees with the committed expectation, and no lane notices
# because each lane kept its own copy. This script extracts the packaged binary
# from the archive and delegates every rung, class, exit and summary assertion
# to check_sweep.sh, so one expectation body serves the production lane and
# every fault control. PLATFORM is one of the six lane names and selects the
# packaged binary; a missing archive, an unknown platform or an archive without
# the expected binary fails by name.
# In reason mode RUNGS is '-' (a refused image reaches no rung) and the
# expected class is refused, exactly as check_sweep.sh defines.
# EXTRACTOR is a fault-control seam: unset or 'auto' prefers unzip and falls
# back to cmake -E tar xf when unzip is absent (the windows-2025 image ships
# Git for Windows 2.56.1.windows.2, which has no unzip); 'cmake' forces the
# fallback. The extractor that ran is printed, and neither extractor yielding
# the expected binary fails by name, so a missing tool never skips silently.
set -eu

if [ "$#" -lt 4 ]; then
  echo "usage: check_runner_archive.sh ARCHIVE PLATFORM RUNGS EXIT [REASON]" >&2
  echo "       RUNGS is '-' when REASON is given: a refused image reaches no rung" >&2
  exit 2
fi
archive=$1
platform=$2
rungs=$3
want_exit=$4
reason=${5:-}

case "$platform" in
  linux-x64 | linux-arm64 | macos-x64 | macos-arm64) binary=bin/muhtari-run ;;
  windows-x64 | windows-arm64) binary=bin/muhtari-run.exe ;;
  *)
    echo "check_runner_archive: platform: expected one of linux-x64 linux-arm64 macos-x64 macos-arm64 windows-x64 windows-arm64, got '$platform'" >&2
    exit 1
    ;;
esac

if [ ! -f "$archive" ]; then
  echo "check_runner_archive: archive: no such file '$archive'" >&2
  exit 1
fi
script_dir=$(cd "$(dirname "$0")" && pwd)
repo_root=$(cd "$script_dir/../.." && pwd)
# Make a relative archive absolute before changing directory, so an archive
# beside the checkout and an absolute archive are the same input.
case "$archive" in
  /*) ;;
  *) archive="$PWD/$archive" ;;
esac

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
extract_rc=0
if { [ -z "${EXTRACTOR:-}" ] || [ "${EXTRACTOR}" = auto ]; } && command -v unzip > /dev/null 2>&1; then
  extractor=unzip
  unzip -q "$archive" "$binary" -d "$tmp" || extract_rc=$?
else
  # Copy first so a native cmake on Windows sees a bare file name, not an MSYS
  # absolute path; scripts/fetch-pin.sh reads its zip the same way.
  extractor="cmake -E tar"
  cp "$archive" "$tmp/archive.zip"
  (cd "$tmp" && "${CMAKE:-cmake}" -E tar xf archive.zip "$binary") || extract_rc=$?
fi
if [ "$extract_rc" -ne 0 ] || [ ! -f "$tmp/$binary" ]; then
  echo "check_runner_archive: member: '$archive' lacks $binary (extractor $extractor)" >&2
  exit 1
fi
echo "check_runner_archive: extracted $binary with $extractor"
chmod +x "$tmp/$binary" 2>/dev/null || true

# The fixture path stays relative to the repo root so the runner echoes the same
# path on every platform; FIXTURE is only the fault control's reason-case
# override. The call is not exec, so the EXIT trap removes the temp directory
# and check_sweep.sh's status propagates.
cd "$repo_root"
fixture=${FIXTURE:-tests/diag/pal.a78}
sh "$script_dir/check_sweep.sh" "$tmp/$binary" "$fixture" "$rungs" "$want_exit" ${reason:+"$reason"}
echo "check_runner_archive: $archive ($platform) rungs $rungs exit $want_exit"
