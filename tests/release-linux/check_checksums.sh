#!/bin/sh
# The published-release checksum gate, run as
#   check_checksums.sh RELEASE_DIR
# Fault prevented: a downloaded release that is never verified against its
# SHA256SUMS, or a SHA256SUMS that no longer lists both Linux x64 zips. The
# workflow's download step and the bad-release-digest fault control both run
# this script, so a change to the gate reaches both. A mismatch exits non-zero.
set -eu
if [ "$#" -ne 1 ]; then
  echo "usage: check_checksums.sh RELEASE_DIR" >&2
  exit 2
fi
dir=$1
if [ ! -f "$dir/SHA256SUMS" ]; then
  echo "check_checksums: $dir/SHA256SUMS is missing" >&2
  exit 1
fi
matched=$(grep -cE 'muhtari-(libretro|runner)-linux-x64.zip$' "$dir/SHA256SUMS" || true)
matched=${matched:-0}
if [ "$matched" -ne 2 ]; then
  echo "check_checksums: SHA256SUMS lists $matched of the two expected Linux zips" >&2
  exit 1
fi
(cd "$dir" && grep -E 'muhtari-(libretro|runner)-linux-x64.zip$' SHA256SUMS | sha256sum -c -)
