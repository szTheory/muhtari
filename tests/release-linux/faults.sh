#!/bin/sh
# Fault controls for the published-release frontend check, run as
#   faults.sh [CONTROL...]
# With no arguments every control runs in the requirement's order.
# Fault prevented: a check that cannot fail, and a fault suite that silently
# skips a control. Each control builds its own fixtures under $WORK, exercises
# the real gate or comparator, and is expected to reject. A control that
# passes prints "NOT REJECTED" and makes the whole suite exit non-zero, so a
# weakened check turns this red instead of green.
set -eu

ALL_CONTROLS='flipped-pixel'

usage() {
  echo "usage: faults.sh [CONTROL...]" >&2
  echo "controls: $ALL_CONTROLS" >&2
}

require_value() {
  eval "value=\${$1:-}"
  if [ -z "$value" ]; then
    echo "faults: $1 must be set" >&2
    exit 2
  fi
}

require_file() {
  eval "value=\${$1:-}"
  if [ -z "$value" ] || [ ! -f "$value" ] || [ ! -x "$value" ]; then
    echo "faults: $1 must name an executable file, got '$value'" >&2
    exit 2
  fi
}

# Only the inputs the selected controls use are validated, so a later control
# with its own environment cannot make an earlier subset fail for no reason.
validate_inputs() {
  case "$1" in
    flipped-pixel)
      require_file COMPARE
      require_file BMP_FIXTURE
      require_value WORK
      case "$WORK" in
        /) echo "faults: WORK cannot be the filesystem root" >&2; exit 2 ;;
      esac
      case "${FAULTS_SELFTEST:-}" in
        "" | pass) ;;
        *) echo "faults: FAULTS_SELFTEST must be 'pass' or unset, got '$FAULTS_SELFTEST'" >&2; exit 2 ;;
      esac
      ;;
    *)
      echo "faults: unknown control '$1'" >&2
      usage
      exit 2
      ;;
  esac
}

# One flipped pixel of a BMP the real comparator reads: the comparator must
# exit 1 and name the flipped pixel. FAULTS_SELFTEST=pass feeds two identical
# BMPs instead, so the control passes and run_control proves the suite treats
# a passing control as a broken check. The self-test is never set in CI.
control_flipped_pixel() {
  dir="$WORK/flipped-pixel"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  if ! "$BMP_FIXTURE" write "$dir/expected.bmp" 320 242 000000 > "$log" 2>&1; then
    echo "faults: bmp_fixture write failed; see $log" >&2
    return 1
  fi
  if [ "${FAULTS_SELFTEST:-}" = "pass" ]; then
    cp "$dir/expected.bmp" "$dir/actual.bmp"
  elif ! "$BMP_FIXTURE" flip "$dir/expected.bmp" "$dir/actual.bmp" 160 121 >> "$log" 2>&1; then
    echo "faults: bmp_fixture flip failed; see $log" >&2
    return 1
  fi
  rc=0
  "$COMPARE" "$dir/expected.bmp" "$dir/actual.bmp" >> "$log" 2>&1 || rc=$?
  if [ "$rc" -ne 1 ]; then
    echo "faults: comparator exited $rc, expected 1" >> "$log"
    return 1
  fi
  if ! grep -qF 'first difference at 160,121:' "$log"; then
    echo "faults: comparator did not name the flipped pixel" >> "$log"
    return 1
  fi
  return 0
}

run_control() {
  name=$1
  if control_for "$name"; then
    echo "fault $name: rejected"
  else
    echo "fault $name: NOT REJECTED" >&2
    failed=1
  fi
}

control_for() {
  case "$1" in
    flipped-pixel) control_flipped_pixel ;;
    *) return 1 ;;
  esac
}

if [ "$#" -gt 0 ]; then
  selected=$*
else
  selected=$ALL_CONTROLS
fi

failed=0
for name in $selected; do
  validate_inputs "$name"
  run_control "$name"
done

if [ "$failed" -ne 0 ]; then
  echo "faults: at least one control was not rejected" >&2
  exit 1
fi
