#!/bin/sh
# The published runner's first-use sweep check, run as
#   check_sweep.sh RUNNER FIXTURE RUNGS EXIT [REASON]
# Fault prevented: the installed runner's sweep reports the wrong rungs, class
# or reason, or the wrong exit status, or its shareable output leaks a path,
# file name or hash. The workflow's post-publish step and the wrong-sweep fault
# control both run this script, so a changed expectation reaches both. A
# mismatch names the field and exits non-zero.
# In reason mode the fixture must sweep to a refusal, so RUNGS is '-' (a
# refused image reaches no rung) and the expected class is refused.
set -eu

if [ "$#" -lt 4 ]; then
  echo "usage: check_sweep.sh RUNNER FIXTURE RUNGS EXIT [REASON]" >&2
  echo "       RUNGS is '-' when REASON is given: a refused image reaches no rung" >&2
  exit 2
fi
runner=$1
fixture=$2
rungs=$3
want_exit=$4
reason=${5:-}

if [ -n "$reason" ]; then
  want_class=refused
  want_reason=$reason
  expected_line="image refused - $reason path $fixture"
  expected_files="sweep: 1 files: 0 done, 0 fail, 1 refused, 0 skipped"
else
  want_class=done
  want_reason=-
  expected_line="image done $rungs - path $fixture"
  expected_files="sweep: 1 files: 1 done, 0 fail, 0 refused, 0 skipped"
fi

# 1 when a rung name appears in RUNGS, 0 otherwise. Wrapping the list in '+'
# makes the token test exact, so 'changes' cannot match inside 'xchanges'.
rung() {
  case "+$rungs+" in
    *"+$1+"*) echo 1 ;;
    *) echo 0 ;;
  esac
}
rung_summary="sweep: rungs loads=$(rung loads) draws=$(rung draws) changes=$(rung changes) sound=$(rung sound) responds=$(rung responds)"

if [ -n "$reason" ]; then
  expected_summary="$expected_files
$rung_summary
sweep: reason $reason: 1"
else
  expected_summary="$expected_files
$rung_summary"
fi
expected_out="$expected_line
$expected_summary"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  field=$1
  want=$2
  got=$3
  echo "check_sweep: $field: expected '$want', got '$got'" >&2
  exit 1
}

rc=0
"$runner" --sweep "$fixture" >"$tmp/out" 2>"$tmp/err" || rc=$?
out=$(cat "$tmp/out")
err=$(cat "$tmp/err")

# The first line's first four space-separated fields are image, class, rungs
# and reason; everything after the literal 'path' token is the path, which may
# hold spaces, so the named checks read only those fields. Globbing is off so a
# '*' in the path cannot expand.
first=$(printf '%s\n' "$out" | sed -n '1p')
set -f
old_ifs=$IFS
IFS=' '
# shellcheck disable=SC2086 # deliberate word splitting of the first line
set -- $first
IFS=$old_ifs
set +f
f_class=${2:-}
f_rungs=${3:-}
f_reason=${4:-}

if [ "$f_class" != "$want_class" ]; then
  fail class "$want_class" "$f_class"
fi
if [ "$f_rungs" != "$rungs" ]; then
  fail rungs "$rungs" "$f_rungs"
fi
if [ "$f_reason" != "$want_reason" ]; then
  fail reason "$want_reason" "$f_reason"
fi
if [ "$first" != "$expected_line" ]; then
  fail line "$expected_line" "$first"
fi
if [ "$rc" != "$want_exit" ]; then
  fail exit "$want_exit" "$rc"
fi
if [ -n "$err" ]; then
  fail stderr "empty" "$err"
fi
if [ "$out" != "$expected_out" ]; then
  fail summary "$expected_out" "$out"
fi

# The shareable run must print only the summary lines, so no path, file name
# or hash can appear, and it exits the same status as the ordinary run.
rc=0
"$runner" --sweep "$fixture" --share >"$tmp/share.out" 2>"$tmp/share.err" || rc=$?
share_out=$(cat "$tmp/share.out")
share_err=$(cat "$tmp/share.err")
if [ "$rc" != "$want_exit" ]; then
  fail share "exit $want_exit" "exit $rc"
fi
if [ -n "$share_err" ]; then
  fail share "empty standard error" "$share_err"
fi
if [ "$share_out" != "$expected_summary" ]; then
  fail share "$expected_summary" "$share_out"
fi

echo "check_sweep: $fixture rungs $rungs exit $want_exit"
