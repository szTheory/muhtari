#!/bin/sh
# The published-release member comparison, run as
#   check_members.sh ZIP MEMBER...
# Fault prevented: a release zip holding an unexpected member, or missing one
# the archive definition requires. The workflow's member step and the
# renamed-info fault control both run this script, so a change to the
# comparison reaches both. unzip lists directories as name/ entries, so the
# suffix filter leaves the file set comparable. A mismatch names the missing
# and unexpected members and exits non-zero.
set -eu
if [ "$#" -lt 2 ]; then
  echo "usage: check_members.sh ZIP MEMBER..." >&2
  exit 2
fi
zip=$1
shift
members=$(unzip -Z1 "$zip" | grep -v '/$' | LC_ALL=C sort || true)
expected=$(printf '%s\n' "$@" | LC_ALL=C sort)
if [ "$members" != "$expected" ]; then
  echo "check_members: $zip members differ from the archive definition" >&2
  echo "missing:" >&2
  printf '%s\n' "$expected" | while IFS= read -r name; do
    printf '%s\n' "$members" | grep -qxF "$name" || printf '  %s\n' "$name"
  done >&2
  echo "unexpected:" >&2
  printf '%s\n' "$members" | while IFS= read -r name; do
    [ -z "$name" ] && continue
    printf '%s\n' "$expected" | grep -qxF "$name" || printf '  %s\n' "$name"
  done >&2
  exit 1
fi
echo "zip members: $zip exact"
