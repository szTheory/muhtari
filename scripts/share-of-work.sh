#!/bin/sh
# Prints a milestone's share of work, measured as added plus deleted lines,
# across source, verification, docs, planning and other.
# Fault prevented: a milestone audit reporting a stale share, silently dropping
# a bucket, or printing a number from an empty or unreadable change set.
# usage: share-of-work.sh CODE_RANGE [PLANNING_RANGE]
# PLANNING_RANGE is read from the private .planning repository beside the code
# repository; without it the planning bucket is zero. Report only, not a gate.
set -eu

fail() { echo "share-of-work: $*" >&2; exit 1; }

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
  fail 'usage: share-of-work.sh CODE_RANGE [PLANNING_RANGE]'
fi
code_range=$1
planning_range=${2-}

top=$(git rev-parse --show-toplevel 2>/dev/null) || fail 'not a git repository'
work=$(mktemp -d "${TMPDIR:-/tmp}/share-of-work.XXXXXX") || fail 'cannot create scratch directory'
tmp=$work/numstat
trap 'rm -rf "$work"' EXIT HUP INT TERM

git log --numstat --no-renames --format= "$code_range" > "$tmp" 2>/dev/null \
  || fail "cannot read code range '$code_range'"

source_lines=0
verification_lines=0
docs_lines=0
other_lines=0
while IFS='	' read -r added deleted path || [ -n "${path-}" ]; do
  [ -n "${path-}" ] || continue
  case "$added" in -) added=0 ;; esac
  case "$deleted" in -) deleted=0 ;; esac
  case "$added$deleted" in
    ''|*[!0-9]*) fail "malformed numstat line for '$path'" ;;
  esac
  changed=$((added + deleted))
  case "$path" in
    src/*|include/*|runner/*|libretro/*|host/*|examples/*)
      source_lines=$((source_lines + changed)) ;;
    tests/*)
      verification_lines=$((verification_lines + changed)) ;;
    docs/*|README.md|AGENTS.md|CLAUDE.md|PROVENANCE.md|THIRD-PARTY-NOTICES.md|ASSET_POLICY.md|CHANGELOG.md)
      docs_lines=$((docs_lines + changed)) ;;
    *)
      other_lines=$((other_lines + changed)) ;;
  esac
done < "$tmp"

planning_lines=0
planning_note=false
if [ -n "$planning_range" ]; then
  [ -e "$top/.planning/.git" ] || fail "no planning repository at '$top/.planning'"
  git -C "$top/.planning" log --numstat --no-renames --format= "$planning_range" \
    > "$tmp" 2>/dev/null || fail "cannot read planning range '$planning_range'"
  while IFS='	' read -r added deleted path || [ -n "${path-}" ]; do
    [ -n "${path-}" ] || continue
    case "$added" in -) added=0 ;; esac
    case "$deleted" in -) deleted=0 ;; esac
    case "$added$deleted" in
      ''|*[!0-9]*) fail "malformed planning numstat line for '$path'" ;;
    esac
    planning_lines=$((planning_lines + added + deleted))
  done < "$tmp"
else
  planning_note=true
fi

total=$((source_lines + verification_lines + docs_lines + planning_lines + other_lines))
[ "$total" -gt 0 ] || fail "no changed lines in '$code_range'"

# Tenths, rounded so the five printed shares total exactly 1000.
source_t=$((1000 * source_lines / total))
verification_t=$((1000 * verification_lines / total))
docs_t=$((1000 * docs_lines / total))
planning_t=$((1000 * planning_lines / total))
other_t=$((1000 * other_lines / total))
remainder=$((1000 - source_t - verification_t - docs_t - planning_t - other_t))
largest=$source_lines
largest_name=source
if [ "$verification_lines" -gt "$largest" ]; then
  largest=$verification_lines; largest_name=verification
fi
if [ "$docs_lines" -gt "$largest" ]; then
  largest=$docs_lines; largest_name=docs
fi
if [ "$planning_lines" -gt "$largest" ]; then
  largest=$planning_lines; largest_name=planning
fi
if [ "$other_lines" -gt "$largest" ]; then
  largest=$other_lines; largest_name=other
fi
case "$largest_name" in
  source) source_t=$((source_t + remainder)) ;;
  verification) verification_t=$((verification_t + remainder)) ;;
  docs) docs_t=$((docs_t + remainder)) ;;
  planning) planning_t=$((planning_t + remainder)) ;;
  other) other_t=$((other_t + remainder)) ;;
esac

printf 'source %d %d.%d%%\n' "$source_lines" $((source_t / 10)) $((source_t % 10))
printf 'verification %d %d.%d%%\n' "$verification_lines" $((verification_t / 10)) $((verification_t % 10))
printf 'docs %d %d.%d%%\n' "$docs_lines" $((docs_t / 10)) $((docs_t % 10))
printf 'planning %d %d.%d%%\n' "$planning_lines" $((planning_t / 10)) $((planning_t % 10))
printf 'other %d %d.%d%%\n' "$other_lines" $((other_t / 10)) $((other_t % 10))
printf 'total %d 100.0%%\n' "$total"
if [ "$planning_note" = true ]; then
  echo "note: planning lives in the private repository; pass PLANNING_RANGE to count it"
fi
