#!/bin/sh
# Fault controls for the published-release frontend check, run as
#   faults.sh [CONTROL...]
# With no arguments every control runs in the requirement's order.
# Fault prevented: a check that cannot fail, and a fault suite that silently
# skips a control. Each control builds its own fixtures under $WORK, exercises
# the real gate or comparator, and is expected to reject. A control that
# passes prints "NOT REJECTED" and makes the whole suite exit non-zero, so a
# weakened check turns this red instead of green.
#
# Required environment, per control (only the selected controls are validated):
#   bad-retroarch-digest:   PINS, RA_ARCHIVE, WORK
#   bad-release-digest:     RELEASE_DIR, WORK
#   flipped-pixel:          COMPARE, BMP_FIXTURE, WORK
#   renamed-info:           RELEASE_DIR, WORK
set -eu

ALL_CONTROLS='bad-retroarch-digest bad-release-digest flipped-pixel renamed-info'

script_dir=$(cd "$(dirname "$0")" && pwd)
repo_root=$(cd "$script_dir/../.." && pwd)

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

require_input_file() {
  eval "value=\${$1:-}"
  if [ -z "$value" ] || [ ! -f "$value" ]; then
    echo "faults: $1 must name an existing file, got '$value'" >&2
    exit 2
  fi
}

require_dir() {
  eval "value=\${$1:-}"
  if [ -z "$value" ] || [ ! -d "$value" ]; then
    echo "faults: $1 must name an existing directory, got '$value'" >&2
    exit 2
  fi
}

require_work() {
  require_value WORK
  case "$WORK" in
    /) echo "faults: WORK cannot be the filesystem root" >&2; exit 2 ;;
  esac
}

# Only the inputs the selected controls use are validated, so a later control
# with its own environment cannot make an earlier subset fail for no reason.
validate_inputs() {
  case "$1" in
    bad-retroarch-digest)
      require_input_file PINS
      require_input_file RA_ARCHIVE
      require_work
      ;;
    bad-release-digest | renamed-info)
      require_dir RELEASE_DIR
      require_work
      ;;
    flipped-pixel)
      require_file COMPARE
      require_file BMP_FIXTURE
      require_work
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

# Replace the first byte of a file with its bitwise complement, using only od
# and dd. The tampered copy is hashed or listed, never extracted or executed.
flip_first_byte() {
  file=$1
  byte=$(dd if="$file" bs=1 count=1 2>/dev/null | od -An -tu1 | tr -d ' \n')
  if [ -z "$byte" ]; then
    echo "faults: cannot read the first byte of $file" >&2
    return 1
  fi
  inverted=$((255 - byte))
  printf "\\$(printf '%03o' "$inverted")" |
    dd of="$file" bs=1 count=1 conv=notrunc 2>/dev/null
}

# The pin gate must reject a tampered archive: fetch-pin.sh hashes the copy
# against the real row and exits 1 with "sha256 mismatch". The copy is only
# hashed, never extracted or executed.
control_bad_retroarch_digest() {
  dir="$WORK/bad-retroarch-digest"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  want=$(awk '$1 == "retroarch-linux-x64" { print $4; exit }' "$PINS")
  if [ -z "$want" ]; then
    echo "faults: $PINS has no retroarch-linux-x64 row" >> "$log"
    return 1
  fi
  cp "$RA_ARCHIVE" "$dir/tampered.7z"
  if ! flip_first_byte "$dir/tampered.7z" >> "$log" 2>&1; then
    echo "faults: could not tamper with the RetroArch archive" >> "$log"
    return 1
  fi
  printf 'tampered-retroarch 1.22.2 file://%s %s\n' "$dir/tampered.7z" "$want" > "$dir/pins.txt"
  rc=0
  PINS="$dir/pins.txt" sh "$repo_root/scripts/fetch-pin.sh" tampered-retroarch "$dir/dest" \
    >> "$log" 2>&1 || rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "faults: fetch-pin.sh accepted the tampered archive" >> "$log"
    return 1
  fi
  if ! grep -qF 'sha256 mismatch' "$log"; then
    echo "faults: fetch-pin.sh failed without a sha256 mismatch line" >> "$log"
    return 1
  fi
  return 0
}

# The workflow's own digest gate must reject a tampered zip: the real
# SHA256SUMS is kept, the copied libretro zip is altered, and the same
# `grep ... | sha256sum -c -` command must exit non-zero naming that zip. The
# untampered runner zip still passes, so the verdict is the gate's own.
control_bad_release_digest() {
  dir="$WORK/bad-release-digest"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir/release"
  cp "$RELEASE_DIR/muhtari-libretro-linux-x64.zip" "$dir/release/"
  cp "$RELEASE_DIR/muhtari-runner-linux-x64.zip" "$dir/release/"
  cp "$RELEASE_DIR/SHA256SUMS" "$dir/release/"
  if ! flip_first_byte "$dir/release/muhtari-libretro-linux-x64.zip" >> "$log" 2>&1; then
    echo "faults: could not tamper with the libretro zip" >> "$log"
    return 1
  fi
  rc=0
  (cd "$dir/release" &&
    grep -E 'muhtari-(libretro|runner)-linux-x64.zip$' SHA256SUMS | sha256sum -c -) \
    >> "$log" 2>&1 || rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "faults: the digest gate accepted the tampered zip" >> "$log"
    return 1
  fi
  if ! grep -qF 'muhtari-libretro-linux-x64.zip: FAILED' "$log"; then
    echo "faults: the digest gate did not name the tampered zip" >> "$log"
    return 1
  fi
  if ! grep -qF 'muhtari-runner-linux-x64.zip: OK' "$log"; then
    echo "faults: the untampered runner zip did not pass" >> "$log"
    return 1
  fi
  return 0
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

# A rebuilt libretro zip whose .info is renamed must fail the workflow's exact
# member comparison, naming both the missing and the unexpected member. The
# workflow's check_members is inline YAML and cannot be sourced, so this is a
# documented proxy; tests/policy/frontend_linux.cmake pins the production
# member set against tests/cmake/archive_contents.cmake. The rebuilt zip is
# listed, never extracted or executed.
control_renamed_info() {
  dir="$WORK/renamed-info"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  if ! unzip -q "$RELEASE_DIR/muhtari-libretro-linux-x64.zip" -d "$dir/src" >> "$log" 2>&1; then
    echo "faults: cannot extract the libretro zip" >> "$log"
    return 1
  fi
  if ! mv "$dir/src/info/muhtari_libretro.info" "$dir/src/info/renamed.info"; then
    echo "faults: cannot rename the .info member" >> "$log"
    return 1
  fi
  zip_path="$dir/renamed.zip"
  rc=0
  if command -v 7z > /dev/null 2>&1; then
    (cd "$dir/src" &&
      7z a -tzip "$zip_path" LICENSE THIRD-PARTY-NOTICES.md cores/muhtari_libretro.so \
        info/renamed.info) >> "$log" 2>&1 || rc=$?
  else
    (cd "$dir/src" &&
      zip -qr "$zip_path" LICENSE THIRD-PARTY-NOTICES.md cores/muhtari_libretro.so \
        info/renamed.info) >> "$log" 2>&1 || rc=$?
  fi
  if [ "$rc" -ne 0 ]; then
    echo "faults: cannot rebuild the libretro zip" >> "$log"
    return 1
  fi
  expected=$(printf '%s\n' LICENSE THIRD-PARTY-NOTICES.md cores/muhtari_libretro.so \
    info/muhtari_libretro.info | LC_ALL=C sort)
  members=$(unzip -Z1 "$zip_path" | grep -v '/$' | LC_ALL=C sort || true)
  if [ "$members" = "$expected" ]; then
    echo "faults: the member comparison accepted the renamed .info" >> "$log"
    return 1
  fi
  missing=$(printf '%s\n' "$expected" | while IFS= read -r name; do
    printf '%s\n' "$members" | grep -qxF "$name" || printf '%s\n' "$name"
  done)
  unexpected=$(printf '%s\n' "$members" | while IFS= read -r name; do
    [ -z "$name" ] && continue
    printf '%s\n' "$expected" | grep -qxF "$name" || printf '%s\n' "$name"
  done)
  if ! printf '%s\n' "$missing" | grep -qxF 'info/muhtari_libretro.info'; then
    echo "faults: the comparison did not name the missing info/muhtari_libretro.info" >> "$log"
    return 1
  fi
  if ! printf '%s\n' "$unexpected" | grep -qxF 'info/renamed.info'; then
    echo "faults: the comparison did not name the unexpected info/renamed.info" >> "$log"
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
    bad-retroarch-digest) control_bad_retroarch_digest ;;
    bad-release-digest) control_bad_release_digest ;;
    flipped-pixel) control_flipped_pixel ;;
    renamed-info) control_renamed_info ;;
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
