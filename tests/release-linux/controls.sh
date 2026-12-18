#!/bin/sh
# Two expected failures from the same extracted frontend, run as
#   controls.sh FRONTEND CORE INFO TEMPLATE RA_DIR FRAMES ROM SHOT SAVE_DIR
# Fault prevented: a later check that accepts any nonzero exit, or one that
# cannot tell a missing core from refused content. Each run's exit status and
# its failure-class line are printed; the script exits 0 only when both
# classes are observed, so a changed message fails here rather than silently
# weakening the check.
set -eu
if [ "$#" -ne 9 ]; then
  echo "usage: controls.sh FRONTEND CORE INFO TEMPLATE RA_DIR FRAMES ROM SHOT SAVE_DIR" >&2
  exit 2
fi
frontend=$1
core=$2
info=$3
template=$4
ra_dir=$5
frames=$6
rom=$7
shot=$8
save_dir=$9
: "$shot"

case "$frames" in
  "" | *[!0-9]* | 0)
    echo "controls: FRAMES must be a positive integer, not '$frames'" >&2
    exit 2
    ;;
esac

mkdir -p "$ra_dir/cores" "$ra_dir/info" "$ra_dir/home" "$ra_dir/config" \
  "$ra_dir/data" "$ra_dir/cache" "$ra_dir/tmp" "$ra_dir/states" "$ra_dir/shots" \
  "$ra_dir/system" "$save_dir"
cp "$core" "$ra_dir/cores/"
cp "$info" "$ra_dir/info/"
core_basename=${core##*/}
sed -e "s|@RA_DIR@|$ra_dir|g" -e "s|@SAVE_DIR@|$save_dir|g" "$template" > "$ra_dir/test.cfg"
cfg=$ra_dir/test.cfg

# Bounded exactly like the successful launch: a frontend that hangs is a
# failure, not a pass.
timeout_seconds=60

run_case() {
  name=$1
  pattern=$2
  core_path=$3
  content=$4
  log="$ra_dir/$(printf '%s' "$name" | tr ' ' '-').log"
  rc=0
  env HOME="$ra_dir/home" XDG_CONFIG_HOME="$ra_dir/config" XDG_DATA_HOME="$ra_dir/data" \
    XDG_CACHE_HOME="$ra_dir/cache" TMPDIR="$ra_dir/tmp" \
    timeout "$timeout_seconds" "$frontend" --verbose --config "$cfg" -L "$core_path" \
    "--max-frames=$frames" "$content" > "$log" 2>&1 || rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "$name: expected a nonzero exit, got 0" >&2
    sed 's/^/  /' "$log" >&2
    return 1
  fi
  line=$(grep -E "$pattern" "$log" | head -n 1) || {
    echo "$name: exit $rc but no line matching '$pattern'" >&2
    sed 's/^/  /' "$log" >&2
    return 1
  }
  echo "$name: exit $rc"
  echo "$name: $line"
}

# The .a78 name reaches the core, which refuses the non-cartridge bytes.
printf 'not a 7800 or 2600 cartridge image\n' > "$ra_dir/refused.a78"

run_case "missing core" \
  'Failed to open libretro core|Frontend is built for dynamic libretro cores|file too short' \
  "$ra_dir/missing.so" "$rom"
run_case "refused content" \
  'content refused|Failed to load content' \
  "$ra_dir/cores/$core_basename" "$ra_dir/refused.a78"
