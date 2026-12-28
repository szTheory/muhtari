#!/bin/sh
# Build the libretro recipe's Linux x64 job on libretro's oldest toolchain.
#
#   scripts/libretro-linux.sh [--source DIR]
#
# Fault prevented: a change that libretro's oldest Linux toolchain rejects
# reaching main. The build runs in libretro's Ubuntu 16.04 image (GCC 9.4)
# with the CMake release its current Dockerfile installs, both pinned in
# pins.txt, and needs Docker. CORENAME, CORE_ARGS and EXTRA_PATH come from
# .core-defs in .gitlab-ci.yml (LIBRETRO_RECIPE names another file). DIR is
# the tree to build, by default this repository; the recipe and the pins
# always come from this repository. Exit status 1 on any failure, 2 on misuse.
#
# The build lines are those of libretro's Linux template, read at
# https://git.libretro.com/libretro-infrastructure/ci-templates/-/raw/38f5c4574c657860e37c888fb029621f79a3656c/linux-cmake.yml
# Nothing fetches the template and no copy of it is kept here.
set -eu
LC_ALL=C
export LC_ALL

die() {
  echo "libretro-linux: $*" >&2
  exit 1
}

usage() {
  echo "usage: libretro-linux.sh [--source DIR]" >&2
  exit 2
}

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
source_dir=$root
while [ $# -gt 0 ]; do
  case $1 in
    --source)
      [ $# -ge 2 ] || usage
      source_dir=$2
      shift 2
      ;;
    *) usage ;;
  esac
done
recipe=${LIBRETRO_RECIPE:-$root/.gitlab-ci.yml}
pins=$root/pins.txt
[ -f "$recipe" ] || die "no recipe at $recipe"

# The value of key $1 in the .core-defs variables block, as "=value", one line
# for each time the key is listed.
core_def() {
  awk -v key="$1" '
    /^[^ \t#]/ { block = ($0 == ".core-defs:"); vars = 0; next }
    block && /^  [^ ]/ { vars = ($0 == "  variables:"); next }
    block && vars && index($0, "    " key ":") == 1 {
      value = substr($0, length(key) + 6)
      sub(/^ +/, "", value)
      sub(/ +$/, "", value)
      print "=" value
    }
  ' "$recipe"
}

# Sets value from key $1. A quoted or commented value holds a character the
# set below lacks, so the shell never sees anything it would have to parse.
read_def() {
  got=$(core_def "$1")
  case $got in
    '') die "$1 is missing from .core-defs" ;;
    *'
'*) die "$1 is listed twice in .core-defs" ;;
  esac
  value=${got#=}
  [ -n "$value" ] || die "$1 is empty in .core-defs"
  outside='[!A-Za-z0-9_./=+ -]'
  # shellcheck disable=SC2254 # outside is a pattern
  case $value in
    *$outside*) die "$1 holds a quote or another character outside letters, digits, _ . / = + - and space" ;;
  esac
}

read_def CORENAME
corename=$value
read_def CORE_ARGS
core_args=$value
read_def EXTRA_PATH
extra_path=$value

# Anything more in the job would change what libretro runs and not what this
# script runs.
job=$(awk '
  /^[^ \t#]/ { inside = ($0 == "libretro-build-linux-x64:"); next }
  inside && !/^[ \t]*(#|$)/ { sub(/^[ \t]+/, ""); print }
' "$recipe")
[ "$job" = "extends: [.libretro-linux-cmake-x86_64, .core-defs]" ] ||
  die "job libretro-build-linux-x64 must be exactly 'extends: [.libretro-linux-cmake-x86_64, .core-defs]'"

# Field $2 of the pins.txt row named $1.
pin() { awk -v n="$1" -v f="$2" '$1 == n { print $f; exit }' "$pins"; }

cmake_version=$(pin cmake-libretro-linux-x86_64 2)
image_page=$(pin libretro-linux-x64-image 3)
image_digest=$(pin libretro-linux-x64-image 4)
[ -n "$cmake_version" ] || die "no row cmake-libretro-linux-x86_64 in pins.txt"
[ -n "$image_digest" ] || die "no row libretro-linux-x64-image in pins.txt"
image=${image_page#https://hub.docker.com/r/}@sha256:$image_digest

source_dir=$(CDPATH='' cd -- "$source_dir" && pwd) || die "no source tree"
cmake_dir=$root/build/pins/cmake-libretro-linux-x86_64
if [ ! -f "$cmake_dir/bin/cmake" ]; then
  PINS=$pins sh "$root/scripts/fetch-pin.sh" cmake-libretro-linux-x86_64 "$cmake_dir" >/dev/null
fi

# What runs in the image. The recipe's values arrive as environment variables.
# The template's NUMPROC is nproc/5, which is 0 below five cores, so every
# build here uses nproc.
# shellcheck disable=SC2016 # the container's shell expands these
inside='
PATH=/opt/cmake/bin:$PATH
got=$(cmake --version | sed -n "1s/^cmake version //p")
echo "libretro-linux: gcc $(gcc -dumpfullversion), cmake $got"
if [ "$got" != "$CMAKE_WANT" ]; then
  echo "libretro-linux: cmake is $got, not $CMAKE_WANT" >&2
  exit 1
fi
mkdir -p /tmp/work
cd /tmp/work
ARCH=x86_64
LIBNAME=${CORENAME}_libretro.so
BUILD_DIR=build/linux-$ARCH
CMAKE_SOURCE_ROOT=/src

# The template script.
cmake -DCMAKE_BUILD_TYPE=Release $CORE_ARGS "$CMAKE_SOURCE_ROOT" -B$BUILD_DIR
cmake --build $BUILD_DIR --target ${CORENAME}_libretro --config Release -- -j "$(nproc)"
mv $BUILD_DIR/$EXTRA_PATH/$LIBNAME $LIBNAME
strip --strip-unneeded $LIBNAME

# The runner and everything else a source build makes by default.
cmake --build $BUILD_DIR -- -j "$(nproc)"
test -s $LIBNAME
test -x $BUILD_DIR/runner/muhtari-run
echo "libretro-linux: built ${LIBNAME} and all default targets"
'

docker run --rm --platform linux/amd64 --network none --cap-drop ALL \
  --security-opt no-new-privileges \
  -v "$source_dir:/src:ro" -v "$cmake_dir:/opt/cmake:ro" \
  -e LC_ALL=C -e CMAKE_WANT="$cmake_version" \
  -e CORENAME="$corename" -e CORE_ARGS="$core_args" -e EXTRA_PATH="$extra_path" \
  "$image" sh -eu -c "$inside"
