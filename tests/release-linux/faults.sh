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
#   removed-core:           FRONTEND, CORE, INFO, TEMPLATE, FRAMES, ROM, TIMEOUT, WORK
#   wrong-version:          FRONTEND, CORE, INFO, TEMPLATE, FRAMES, ROM, VERSION, TIMEOUT, WORK
#   blank-screenshot:       COMPARE, BMP_FIXTURE, WORK
#   flipped-pixel:          COMPARE, BMP_FIXTURE, WORK
#   renamed-info:           RELEASE_DIR, WORK
#   missing-screenshot:     CORE, INFO, TEMPLATE, FRAMES, ROM, VERSION, TIMEOUT, WORK
#   injected-delay-timeout: CORE, INFO, TEMPLATE, FRAMES, ROM, VERSION, WORK
#   wrong-sweep:            WORK and either RUNNER (a muhtari-runner-<os>-<arch>.zip
#                           archive) or RELEASE_DIR
#   bad-asset-digest:       WORK
#   missing-asset-digest:   WORK
#   bad-attestation:        WORK
set -eu

ALL_CONTROLS='bad-retroarch-digest bad-release-digest removed-core wrong-version blank-screenshot flipped-pixel renamed-info missing-screenshot injected-delay-timeout wrong-sweep bad-asset-digest missing-asset-digest bad-attestation'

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
  # Controls read and write through $WORK after changing directory, so a
  # relative WORK would resolve against the wrong place; canonicalize it once.
  mkdir -p "$WORK"
  WORK=$(cd "$WORK" && pwd)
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
    removed-core)
      require_file FRONTEND
      require_input_file CORE
      require_input_file INFO
      require_input_file TEMPLATE
      require_input_file ROM
      require_value FRAMES
      require_value TIMEOUT
      require_work
      ;;
    wrong-version)
      require_file FRONTEND
      require_input_file CORE
      require_input_file INFO
      require_input_file TEMPLATE
      require_input_file ROM
      require_value FRAMES
      require_value VERSION
      require_value TIMEOUT
      require_work
      ;;
    blank-screenshot)
      require_file COMPARE
      require_file BMP_FIXTURE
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
    missing-screenshot)
      require_input_file CORE
      require_input_file INFO
      require_input_file TEMPLATE
      require_input_file ROM
      require_value FRAMES
      require_value VERSION
      require_value TIMEOUT
      require_work
      ;;
    injected-delay-timeout)
      require_input_file CORE
      require_input_file INFO
      require_input_file TEMPLATE
      require_input_file ROM
      require_value FRAMES
      require_value VERSION
      require_work
      ;;
    wrong-sweep)
      require_work
      if [ -z "${RUNNER:-}" ]; then
        require_dir RELEASE_DIR
      else
        require_input_file RUNNER
      fi
      ;;
    bad-asset-digest | missing-asset-digest | bad-attestation)
      require_work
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

# One bounded run_frontend.cmake invocation, so every frontend control shares
# the same launch recipe and deadline. The caller asserts on $dir/frontend.log.
frontend_case() {
  dir=$1
  retroarch=$2
  core=$3
  info=$4
  version=$5
  ra=$6
  frames=$7
  rom=$8
  shot=$9
  save=${10}
  deadline=${11}
  rc=0
  cmake -DRETROARCH="$retroarch" -DCORE="$core" -DINFO="$info" -DVERSION="$version" \
    -DTEMPLATE="$TEMPLATE" -DRA_DIR="$ra" -DFRAMES="$frames" -DROM="$rom" \
    -DSHOT="$shot" -DSAVE_DIR="$save" -DTIMEOUT="$deadline" \
    -P "$repo_root/tests/release-linux/run_frontend.cmake" > "$dir/frontend.log" 2>&1 || rc=$?
  return "$rc"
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

# The workflow's own checksum gate must reject a tampered zip: the real
# SHA256SUMS is kept, the copied libretro zip is altered, and the same
# tests/release-linux/check_checksums.sh the workflow runs must exit non-zero
# naming that zip. The untampered runner zip still passes, so the verdict is
# the gate's own.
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
  sh "$script_dir/check_checksums.sh" "$dir/release" >> "$log" 2>&1 || rc=$?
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

# A missing core path must exit non-zero with one of the recorded failure-class
# lines, exactly as tests/release-linux/controls.sh observes on the hosted run.
control_removed_core() {
  dir="$WORK/removed-core"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir/ra/cores" "$dir/ra/info" "$dir/ra/home" "$dir/ra/config" \
    "$dir/ra/data" "$dir/ra/cache" "$dir/ra/tmp" "$dir/ra/states" "$dir/ra/shots" \
    "$dir/ra/system" "$dir/saves"
  cp "$CORE" "$dir/ra/cores/"
  cp "$INFO" "$dir/ra/info/"
  sed -e "s|@RA_DIR@|$dir/ra|g" -e "s|@SAVE_DIR@|$dir/saves|g" "$TEMPLATE" > "$dir/ra/test.cfg"
  rc=0
  env HOME="$dir/ra/home" XDG_CONFIG_HOME="$dir/ra/config" XDG_DATA_HOME="$dir/ra/data" \
    XDG_CACHE_HOME="$dir/ra/cache" TMPDIR="$dir/ra/tmp" \
    timeout "$TIMEOUT" "$FRONTEND" --verbose --config "$dir/ra/test.cfg" \
    -L "$dir/missing.so" "--max-frames=$FRAMES" "$ROM" > "$log" 2>&1 || rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "faults: the frontend accepted a missing core" >> "$log"
    return 1
  fi
  if ! grep -m1 -E 'Failed to open libretro core|Frontend is built for dynamic libretro cores|file too short' \
    "$log" > /dev/null; then
    echo "faults: the frontend failed without a named class line" >> "$log"
    return 1
  fi
  return 0
}

# run_frontend.cmake must reject an .info whose display_version disagrees with
# the dispatched tag before it launches anything. The real frontend path is the
# pre-launch placeholder and is never executed.
control_wrong_version() {
  dir="$WORK/wrong-version"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir/info"
  awk '/^display_version[[:space:]]*=/ { sub(/"[^"]*"/, "\"0.0.0\"") } { print }' "$INFO" \
    > "$dir/info/muhtari_libretro.info"
  if ! grep -q 'display_version.*0\.0\.0' "$dir/info/muhtari_libretro.info"; then
    echo "faults: could not replace display_version in the .info copy" >> "$log"
    return 1
  fi
  if frontend_case "$dir" "$FRONTEND" "$CORE" "$dir/info/muhtari_libretro.info" "$VERSION" \
    "$dir/ra" "$FRAMES" "$ROM" "$dir/shot.png" "$dir/saves" "$TIMEOUT"; then
    echo "faults: run_frontend.cmake accepted the wrong version" >> "$log"
    return 1
  fi
  if ! grep -qF "declares 0.0.0, dispatched $VERSION" "$dir/frontend.log"; then
    echo "faults: run_frontend.cmake failed without the version mismatch line" >> "$log"
    cat "$dir/frontend.log" >> "$log" 2>/dev/null || true
    return 1
  fi
  return 0
}

# The comparator must reject a genuinely blank, one-colour screenshot against
# a detailed expected frame and name the first differing pixel. The expected
# frame is a deterministic pattern of the same 320x242 size, standing in for
# the runner's frame (the runner writes PNG, so a BMP needs a converter this
# control cannot require); it exercises a uniform-versus-detail difference
# rather than a single flipped pixel.
control_blank_screenshot() {
  dir="$WORK/blank-screenshot"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  if ! "$BMP_FIXTURE" write "$dir/blank.bmp" 320 242 000000 > "$log" 2>&1; then
    echo "faults: bmp_fixture write failed" >> "$log"
    return 1
  fi
  if ! "$BMP_FIXTURE" pattern "$dir/expected.bmp" 320 242 >> "$log" 2>&1; then
    echo "faults: bmp_fixture pattern failed" >> "$log"
    return 1
  fi
  rc=0
  "$COMPARE" "$dir/expected.bmp" "$dir/blank.bmp" >> "$log" 2>&1 || rc=$?
  if [ "$rc" -ne 1 ]; then
    echo "faults: comparator exited $rc on a blank screenshot, expected 1" >> "$log"
    return 1
  fi
  if ! grep -qF 'first difference at 0,0:' "$log"; then
    echo "faults: comparator did not name the first difference" >> "$log"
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
# comparison is tests/release-linux/check_members.sh, which the workflow's
# member step runs too, so a gutted production comparison fails this control;
# tests/policy/frontend_linux.cmake pins the member set against
# tests/cmake/archive_contents.cmake. The rebuilt zip is listed, never
# extracted or executed.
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
  rc=0
  sh "$script_dir/check_members.sh" "$zip_path" \
    LICENSE THIRD-PARTY-NOTICES.md cores/muhtari_libretro.so info/muhtari_libretro.info \
    >> "$log" 2>&1 || rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "faults: the member comparison accepted the renamed .info" >> "$log"
    return 1
  fi
  if ! grep -qxF '  info/muhtari_libretro.info' "$log"; then
    echo "faults: the comparison did not name the missing info/muhtari_libretro.info" >> "$log"
    return 1
  fi
  if ! grep -qxF '  info/renamed.info' "$log"; then
    echo "faults: the comparison did not name the unexpected info/renamed.info" >> "$log"
    return 1
  fi
  return 0
}

# run_frontend.cmake must reject a frontend that exits 0 and writes no
# screenshot. The shim names the core and the core's log line, so the missing
# file is the only fault left for the check to find.
control_missing_screenshot() {
  dir="$WORK/missing-screenshot"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  shim="$dir/shim"
  cat > "$shim" <<'SHIM'
#!/bin/sh
core=""
while [ "$#" -gt 0 ]; do
  case "$1" in
    -L) core=$2; shift 2 ;;
    *) shift ;;
  esac
done
echo "[INFO] [Core] Loading dynamic libretro core from: \"$core\"."
echo "[libretro INFO] muhtari: requested devices 0x0, sound 0x0"
exit 0
SHIM
  chmod +x "$shim"
  if frontend_case "$dir" "$shim" "$CORE" "$INFO" "$VERSION" "$dir/ra" "$FRAMES" "$ROM" \
    "$dir/shot.png" "$dir/saves" "$TIMEOUT"; then
    echo "faults: run_frontend.cmake accepted a frontend that wrote no screenshot" >> "$log"
    return 1
  fi
  if ! grep -qF 'the frontend wrote no screenshot' "$dir/frontend.log"; then
    echo "faults: run_frontend.cmake failed without the missing-screenshot line" >> "$log"
    cat "$dir/frontend.log" >> "$log" 2>/dev/null || true
    return 1
  fi
  return 0
}

# run_frontend.cmake must time out a frontend that outlives a two-second
# deadline. The shim's sleep is bounded, so the control fails rather than
# stalls.
control_injected_delay_timeout() {
  dir="$WORK/injected-delay-timeout"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  shim="$dir/shim"
  cat > "$shim" <<'SHIM'
#!/bin/sh
sleep 3
core=""
while [ "$#" -gt 0 ]; do
  case "$1" in
    -L) core=$2; shift 2 ;;
    *) shift ;;
  esac
done
echo "[INFO] [Core] Loading dynamic libretro core from: \"$core\"."
echo "[libretro INFO] muhtari: requested devices 0x0, sound 0x0"
exit 0
SHIM
  chmod +x "$shim"
  if frontend_case "$dir" "$shim" "$CORE" "$INFO" "$VERSION" "$dir/ra" "$FRAMES" "$ROM" \
    "$dir/shot.png" "$dir/saves" 2; then
    echo "faults: run_frontend.cmake accepted a frontend that outlived the deadline" >> "$log"
    return 1
  fi
  if ! grep -qF 'Process terminated due to timeout' "$dir/frontend.log"; then
    echo "faults: run_frontend.cmake failed without the timeout result" >> "$log"
    cat "$dir/frontend.log" >> "$log" 2>/dev/null || true
    return 1
  fi
  return 0
}

# The published runner's sweep check must reject a wrong rung, a wrong exit
# status, a wrong class, a wrong reason, a bogus platform, a missing archive and
# an archive without the expected binary, each by name. The real archive checker
# runs the built or released runner archive on the committed fixture; the reason
# case points FIXTURE at a non-image under $WORK, which the runner refuses as
# invalid-image, so the checker reaches its reason comparison. A run that accepts
# any wrong expectation fails the control, and a named mismatch that is missing
# fails it too, so a gutted checker cannot stay green.
control_wrong_sweep() {
  dir="$WORK/wrong-sweep"
  log="$dir/fault.log"
  rm -rf "$dir"
  mkdir -p "$dir"
  if [ -n "${RUNNER:-}" ]; then
    archive=$RUNNER
    case "$(basename "$archive")" in
      muhtari-runner-linux-x64.zip) platform=linux-x64 ;;
      muhtari-runner-linux-arm64.zip) platform=linux-arm64 ;;
      muhtari-runner-macos-x64.zip) platform=macos-x64 ;;
      muhtari-runner-macos-arm64.zip) platform=macos-arm64 ;;
      muhtari-runner-windows-x64.zip) platform=windows-x64 ;;
      muhtari-runner-windows-arm64.zip) platform=windows-arm64 ;;
      *)
        echo "faults: RUNNER must name a muhtari-runner-<os>-<arch>.zip archive, got '$(basename "$archive")'" >&2
        return 1
        ;;
    esac
  else
    archive="$RELEASE_DIR/muhtari-runner-linux-x64.zip"
    platform=linux-x64
    if [ ! -f "$archive" ]; then
      echo "faults: the released runner archive '$archive' is missing" >&2
      return 1
    fi
  fi
  # The member-less case runs the real archive with the opposite binary family's
  # platform, so platform validation passes and extraction finds no expected
  # binary.
  case "$platform" in
    windows-*) other=linux-x64 ;;
    *) other=windows-x64 ;;
  esac
  fixture="$repo_root/tests/diag/pal.a78"
  # A refused fixture never reaches a rung, so its checker arguments are
  # RUNGS='-' and the refusal's exit status 77.
  notimage="$dir/notimage"
  printf 'not an image\n' > "$notimage"
  # expect_reject WANT FIXTURE ARGS...: the archive checker must exit non-zero
  # and name WANT. FIXTURE is exported only to this one child run, and
  # case_extractor forces the checker's extractor when a case needs the fallback.
  case_extractor=
  expect_reject() {
    want=$1
    case_fixture=$2
    shift 2
    rc=0
    out=$(FIXTURE="$case_fixture" EXTRACTOR="$case_extractor" \
      sh "$repo_root/tests/release/check_runner_archive.sh" "$@" 2>&1) || rc=$?
    if [ "$rc" -eq 0 ]; then
      echo "faults: check_runner_archive.sh accepted $want" >> "$log"
      printf '%s\n' "$out" >> "$log"
      return 1
    fi
    if ! printf '%s\n' "$out" | grep -qF "$want"; then
      echo "faults: check_runner_archive.sh did not name $want" >> "$log"
      printf '%s\n' "$out" >> "$log"
      return 1
    fi
    # A forced extractor case records its output, so the log shows which
    # extractor ran.
    if [ -n "$case_extractor" ]; then
      printf '%s\n' "$out" >> "$log"
    fi
    return 0
  }
  expect_reject 'check_sweep: rungs:' "$fixture" "$archive" "$platform" "loads+draws+changes" 0 || return 1
  expect_reject 'check_sweep: exit:' "$fixture" "$archive" "$platform" "loads+draws+changes+sound" 77 || return 1
  expect_reject 'check_sweep: class:' "$fixture" "$archive" "$platform" "loads+draws+changes+sound" 0 invalid-image || return 1
  expect_reject 'check_sweep: reason:' "$notimage" "$archive" "$platform" - 77 truncated-image || return 1
  expect_reject 'check_runner_archive: platform:' "$fixture" "$archive" bogus "loads+draws+changes+sound" 0 || return 1
  expect_reject 'check_runner_archive: archive:' "$fixture" "$dir/missing.zip" "$platform" "loads+draws+changes+sound" 0 || return 1
  # Force the cmake -E tar fallback so the seam runs on a host that has unzip,
  # and keep the case rejecting by name.
  case_extractor=cmake
  expect_reject 'check_runner_archive: member:' "$fixture" "$archive" "$other" "loads+draws+changes+sound" 0 || return 1
  if ! grep -qF 'extractor cmake -E tar' "$log"; then
    echo "faults: the cmake extractor fallback did not run" >> "$log"
    return 1
  fi
  case_extractor=
  return 0
}

# Build a synthetic release directory with the three gated assets and a POSIX sh
# gh shim beside them. The shim is passed only as GH="$dir/gh"; it is never added
# to PATH. SHIM_MODE selects the digest and attestation behaviour.
release_bytes_fixture() {
  dir=$1
  mkdir -p "$dir"
  for asset in muhtari-libretro-linux-x64.zip muhtari-runner-linux-x64.zip SHA256SUMS; do
    printf 'synthetic %s\n' "$asset" > "$dir/$asset"
  done
  shim="$dir/gh"
  cat > "$shim" <<'SHIM'
#!/bin/sh
mode=${SHIM_MODE:-good}
dir=${SHIM_DIR:?}
case "$1" in
  api)
    jq=$4
    asset=$(printf '%s\n' "$jq" | sed -n 's/.*\.name == "\([^"]*\)".*/\1/p')
    case "$mode" in
      empty-digest) exit 0 ;;
      wrong-digest) echo "sha256:0000000000000000000000000000000000000000000000000000000000000000" ;;
      *)
        sums=$(sha256sum "$dir/$asset")
        echo "sha256:${sums%% *}"
        ;;
    esac
    ;;
  attestation)
    case "$mode" in
      bad-attestation) exit 1 ;;
    esac
    # The signer workflow and main source-ref are what stop a rehearsal
    # attestation counting as release provenance, so a verify call without
    # either must fail loudly rather than pass the good run.
    case " $* " in
      *" --signer-workflow "*) ;;
      *)
        echo "gh shim: attestation verify without --signer-workflow" >&2
        exit 1
        ;;
    esac
    case " $* " in
      *" --source-ref refs/heads/main "*) exit 0 ;;
    esac
    echo "gh shim: attestation verify without --source-ref refs/heads/main" >&2
    exit 1
    ;;
  *) exit 1 ;;
esac
SHIM
  chmod +x "$shim"
}

# Run the released-bytes script against the fixture in one shim mode, appending
# its output to LOG and returning the script's exit status.
release_bytes_run() {
  run_dir=$1
  shim_mode=$2
  run_log=$3
  rc=0
  GH="$run_dir/gh" SHIM_DIR="$run_dir" SHIM_MODE="$shim_mode" GITHUB_REPOSITORY=szTheory/muhtari \
    sh "$script_dir/check_release_bytes.sh" v-test "$run_dir" >> "$run_log" 2>&1 || rc=$?
  return "$rc"
}

# Each released-bytes control runs the same script and shim in a good mode and
# asserts it passes, then runs a tampered mode and asserts it fails by name, so
# a check that cannot fail turns this red instead of green.
release_bytes_control() {
  control_name=$1
  tamper_mode=$2
  want=$3
  dir="$WORK/$control_name"
  log="$dir/fault.log"
  rm -rf "$dir"
  release_bytes_fixture "$dir"
  if ! release_bytes_run "$dir" good "$log"; then
    echo "faults: check_release_bytes.sh rejected the good shim" >> "$log"
    return 1
  fi
  if ! grep -qF 'asset digest:' "$log" || ! grep -qF 'attestation verify:' "$log"; then
    echo "faults: the good run printed no digest or attestation line" >> "$log"
    return 1
  fi
  if release_bytes_run "$dir" "$tamper_mode" "$log"; then
    echo "faults: check_release_bytes.sh accepted $want" >> "$log"
    return 1
  fi
  if ! grep -qF "$want" "$log"; then
    echo "faults: check_release_bytes.sh did not name $want" >> "$log"
    return 1
  fi
  return 0
}

control_bad_asset_digest() {
  release_bytes_control bad-asset-digest wrong-digest \
    'check_release_bytes: muhtari-libretro-linux-x64.zip sha256'
}

control_missing_asset_digest() {
  release_bytes_control missing-asset-digest empty-digest \
    'check_release_bytes: muhtari-libretro-linux-x64.zip has no release asset digest'
}

control_bad_attestation() {
  release_bytes_control bad-attestation bad-attestation \
    'check_release_bytes: muhtari-libretro-linux-x64.zip: attestation does not verify'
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
    removed-core) control_removed_core ;;
    wrong-version) control_wrong_version ;;
    blank-screenshot) control_blank_screenshot ;;
    flipped-pixel) control_flipped_pixel ;;
    renamed-info) control_renamed_info ;;
    missing-screenshot) control_missing_screenshot ;;
    injected-delay-timeout) control_injected_delay_timeout ;;
    wrong-sweep) control_wrong_sweep ;;
    bad-asset-digest) control_bad_asset_digest ;;
    missing-asset-digest) control_missing_asset_digest ;;
    bad-attestation) control_bad_attestation ;;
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
