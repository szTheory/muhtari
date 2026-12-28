#!/bin/sh
# Build the libretro recipe's Linux and Windows jobs on libretro's toolchains.
#
#   scripts/libretro-linux.sh [--source DIR]
#     [--target linux-x64|linux-aarch64|windows-x64] [--control | --qualify OUT]
#
# Fault prevented: a change that libretro's oldest Linux toolchain rejects
# reaching main. With no arguments the Linux x64 job's build runs in
# libretro's Ubuntu 16.04 image (GCC 9.4) with the CMake release its current
# Dockerfile installs. --target picks the Linux aarch64 job (GCC 12.4) or the
# Windows x64 job (MinGW GCC 16.2) instead, each in libretro's image for it
# with the image's own CMake. Images and CMake are pinned in pins.txt, and the
# build needs Docker. CORENAME, CORE_ARGS and EXTRA_PATH come from .core-defs
# in .gitlab-ci.yml (LIBRETRO_RECIPE names another file). DIR is the tree to
# build, by default this repository; the recipe and the pins always come from
# this repository. Exit status 1 on any failure, 2 on misuse.
#
# --control, for linux-x64 only, shows that the check can fail. It requires
# broken copies of the recipe and refused arguments to be named, then adds
# -Wmissing-variable-declarations to the build without editing a source and
# passes only when GCC rejects it by name.
#
# --qualify OUT also prepares a qualification of what that compiler builds.
# Fault prevented: a libretro compiler changing the core's output. After the
# recipe and default targets it builds, with the tests on, the drivers that
# tests/cmake/hashes.cmake runs, and leaves the recipe's core, muhtari-run and
# those drivers in OUT, which must be absent or empty. The source tree needs
# build/pins/{wasmtime,7800basic,openbios,rcheevos}. Judge OUT with
# tests/libretro/foreign_core.cmake.
#
# The build lines are those of libretro's Linux and Windows templates, read at
# https://git.libretro.com/libretro-infrastructure/ci-templates/-/raw/38f5c4574c657860e37c888fb029621f79a3656c/linux-cmake.yml
# https://git.libretro.com/libretro-infrastructure/ci-templates/-/raw/38f5c4574c657860e37c888fb029621f79a3656c/windows-cmake-mingw.yml
# Nothing fetches the templates and no copy of them is kept here.
set -eu
LC_ALL=C
export LC_ALL

die() {
  echo "libretro-linux: $*" >&2
  exit 1
}

usage() {
  echo "usage: libretro-linux.sh [--source DIR]" \
    "[--target linux-x64|linux-aarch64|windows-x64] [--control | --qualify OUT]" >&2
  exit 2
}

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
source_dir=$root
target=linux-x64
control=0
qualify=''
while [ $# -gt 0 ]; do
  case $1 in
    --source)
      [ $# -ge 2 ] || usage
      source_dir=$2
      shift 2
      ;;
    --target)
      [ $# -ge 2 ] || usage
      target=$2
      shift 2
      ;;
    --control)
      control=1
      shift
      ;;
    --qualify)
      [ $# -ge 2 ] && [ -n "$2" ] || usage
      qualify=$2
      shift 2
      ;;
    *) usage ;;
  esac
done

# Everything the three jobs differ in. cmake_pin is empty where the image's own
# CMake is used, and wasmtime_pin is the one that configuring the test drivers
# needs on the host of that build.
cmake_pin=''
cmake_command=cmake
exe=''
lib_suffix=so
wasmtime_pin=wasmtime-x86_64-linux
case $target in
  linux-x64)
    template=.libretro-linux-cmake-x86_64
    platform=linux/amd64
    cmake_pin=cmake-libretro-linux-x86_64
    compiler_command=cc
    compiler_want=9.4.0
    build_dir=build/linux-x86_64
    ;;
  linux-aarch64)
    template=.libretro-linux-cmake-aarch64
    platform=linux/arm64
    cmake_want=4.5.1
    compiler_command=cc
    compiler_want=12.4.0
    build_dir=build/linux-aarch64
    wasmtime_pin=wasmtime-aarch64-linux
    ;;
  windows-x64)
    template=.libretro-windows-cmake-x86_64
    platform=linux/amd64
    cmake_command=x86_64-w64-mingw32.static-cmake
    cmake_want=3.31.12
    compiler_command=x86_64-w64-mingw32.static-gcc
    compiler_want=16.2.0
    build_dir=build/windows-x86_64
    lib_suffix=dll
    exe=.exe
    ;;
  *) usage ;;
esac
[ "$control" = 0 ] || { [ -z "$qualify" ] && [ "$target" = linux-x64 ]; } || usage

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
job=$(awk -v name="libretro-build-$target:" '
  /^[^ \t#]/ { inside = ($0 == name); next }
  inside && !/^[ \t]*(#|$)/ { sub(/^[ \t]+/, ""); print }
' "$recipe")
[ "$job" = "extends: [$template, .core-defs]" ] ||
  die "job libretro-build-$target must be exactly 'extends: [$template, .core-defs]'"

# So would more outside the job: .core-defs holds only the three keys, include
# only names the templates, and no other top-level key is allowed. A wrapped
# value shows up as an extra line.
extra=$(awk '
  /^[ \t]*(#|$)/ { next }
  /^[^ \t]/ {
    block = $0
    if ($0 !~ /^(\.core-defs|include|stages|libretro-build-[a-z0-9-]+):$/) print
    next
  }
  block == ".core-defs:" && !/^  variables:$/ && !/^    (CORENAME|CORE_ARGS|EXTRA_PATH):( |$)/ { print }
  block == "include:" && !/^  - project: .libretro-infrastructure\/ci-templates.$/ &&
    !/^    file: .\/[a-z0-9-]+\.yml.$/ { print }
' "$recipe")
[ -z "$extra" ] || die "the recipe holds a line the script does not reproduce: $extra"

# The macOS x64 job replaces CORE_ARGS to add its architecture, so a flag added
# to .core-defs must be repeated there.
osx=$(awk '
  /^[^ \t#]/ { inside = ($0 == "libretro-build-osx-x64:"); next }
  inside && sub(/^    CORE_ARGS: */, "=")
' "$recipe")
case "${osx:-=$core_args} " in
  "=$core_args "*) ;;
  *) die "the macOS x64 CORE_ARGS must start with the .core-defs value" ;;
esac

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# Runs this script for target $3 (linux-x64 if not given) on a copy of the
# recipe edited by sed program $1 and requires it to fail with the message $2.
# The source tree named does not exist, so a copy that passes the recipe checks
# still stops before Docker.
recipe_fault() {
  sed "$1" "$recipe" >"$tmp/recipe.yml"
  if cmp -s "$recipe" "$tmp/recipe.yml"; then
    die "control: the edit for '$2' changed nothing"
  fi
  rc=0
  out=$(LIBRETRO_RECIPE=$tmp/recipe.yml sh "$0" --target "${3:-linux-x64}" --source "$tmp/none" 2>&1) ||
    rc=$?
  case $rc:$out in
    0:*) die "control: a recipe that should fail with '$2' passed" ;;
    *"libretro-linux: $2"*) echo "libretro-linux: control: rejected: $2" ;;
    *) die "control: want '$2', got exit $rc: $out" ;;
  esac
}

# Runs this script with the arguments after $2 and requires exit status $1 and
# the message $2. Each of these refusals comes before any download or Docker.
refusal() {
  want=$1
  message=$2
  shift 2
  rc=0
  out=$(sh "$0" "$@" 2>&1) || rc=$?
  case $rc:$out in
    "$want":*"$message"*) echo "libretro-linux: control: rejected: $message" ;;
    *) die "control: want exit $want and '$message', got exit $rc: $out" ;;
  esac
}

if [ "$control" = 1 ]; then
  # A run below that a broken check let through must not start the control
  # again.
  [ -z "${LIBRETRO_CONTROL_CHILD:-}" ] || die "control: a run that should be refused reached the control"
  export LIBRETRO_CONTROL_CHILD=1
  recipe_fault 's/^    CORE_ARGS: \(.*\)$/    CORE_ARGS: "\1"/' 'CORE_ARGS holds a quote'
  recipe_fault '/^    EXTRA_PATH:/d' 'EXTRA_PATH is missing'
  recipe_fault 's/\(extends: \[\.libretro-linux-cmake-x86_64, \.core-defs\)\]/\1, .more]/' \
    'job libretro-build-linux-x64 must be exactly'
  # A wrapped value, another variable, a before_script, a global variable and
  # another include would each change libretro's build and not this one.
  refused='the recipe holds a line the script does not reproduce'
  recipe_fault '/^\.core-defs:/,/^include:/s/^    CORE_ARGS: .*/&\
      -DMORE=1/' "$refused:       -DMORE=1"
  recipe_fault 's/^    EXTRA_PATH: .*/&\
    CFLAGS: -O0/' "$refused:     CFLAGS: -O0"
  recipe_fault 's/^\.core-defs:$/&\
  before_script: []/' "$refused:   before_script: []"
  recipe_fault 's/^stages:$/variables:\
  CFLAGS: -std=c89\
&/' "$refused: variables:"
  recipe_fault 's/^stages:$/  - local: more.yml\
&/' "$refused:   - local: more.yml"
  recipe_fault '/^\.core-defs:/,/^include:/s/^    CORE_ARGS: .*/& -DMORE=1/' \
    'the macOS x64 CORE_ARGS must start with the .core-defs value'
  refusal 2 'usage: libretro-linux.sh' --source "$tmp/none" --target bogus
  refusal 2 'usage: libretro-linux.sh' --source "$tmp/none" --control --qualify "$tmp/out"
  refusal 2 'usage: libretro-linux.sh' --source "$tmp/none" --control --target linux-aarch64
  recipe_fault 's/\(extends: \[\.libretro-linux-cmake-aarch64, \.core-defs\)\]/\1, .more]/' \
    'job libretro-build-linux-aarch64 must be exactly' linux-aarch64
  recipe_fault 's/\(extends: \[\.libretro-windows-cmake-x86_64, \.core-defs\)\]/\1, .more]/' \
    'job libretro-build-windows-x64 must be exactly' windows-x64
  mkdir "$tmp/empty" "$tmp/full"
  : >"$tmp/full/file"
  refusal 1 '--qualify needs an empty directory' --source "$tmp/empty" --qualify "$tmp/full"
  refusal 1 'missing build/pins/wasmtime' --source "$tmp/empty" --qualify "$tmp/out"
fi

# Field $2 of the pins.txt row named $1.
pin() { awk -v n="$1" -v f="$2" '$1 == n { print $f; exit }' "$pins"; }

if [ -n "$cmake_pin" ]; then
  cmake_want=$(pin "$cmake_pin" 2)
  [ -n "$cmake_want" ] || die "no row $cmake_pin in pins.txt"
fi
image_page=$(pin "libretro-$target-image" 3)
image_digest=$(pin "libretro-$target-image" 4)
[ -n "$image_digest" ] || die "no row libretro-$target-image in pins.txt"
image_name=${image_page#https://hub.docker.com/r/}
# An official image's page is under /_/.
image=${image_name#https://hub.docker.com/_/}@sha256:$image_digest

source_dir=$(CDPATH='' cd -- "$source_dir" && pwd) || die "no source tree"

# Every refusal of --qualify comes before anything is downloaded or run. The
# test drivers need these pins to configure.
if [ -n "$qualify" ]; then
  if [ -e "$qualify" ]; then
    [ -d "$qualify" ] && [ -z "$(ls -A "$qualify")" ] || die "--qualify needs an empty directory"
  fi
  for row in "wasmtime:$wasmtime_pin" 7800basic:7800basic-wasm \
    openbios:7800openbios-asm rcheevos:rcheevos; do
    dir=build/pins/${row%:*}
    [ -d "$source_dir/$dir" ] ||
      die "missing $dir in $source_dir; fetch it with: scripts/fetch-pin.sh ${row#*:} $source_dir/$dir"
  done
  mkdir -p "$qualify"
  qualify=$(CDPATH='' cd -- "$qualify" && pwd)
fi

cmake_dir=''
if [ -n "$cmake_pin" ]; then
  cmake_dir=$root/build/pins/$cmake_pin
  if [ ! -f "$cmake_dir/bin/cmake" ]; then
    PINS=$pins sh "$root/scripts/fetch-pin.sh" "$cmake_pin" "$cmake_dir" >/dev/null ||
      die "cannot fetch CMake"
  fi
fi

# What runs in the image. The recipe's values arrive as environment variables.
# The template's NUMPROC is nproc/5, which is 0 below five cores, so every
# build here uses nproc.
# shellcheck disable=SC2016 # the container's shell expands these
inside='
PATH=/opt/cmake/bin:$PATH
# The compiler CMake picks. A newer one would not show what this one rejects.
compiler=$($COMPILER -dumpfullversion)
# The MinGW wrapper prints lines of its own before the version.
got=$($CMAKE --version 2>/dev/null | sed -n "s/^cmake version //p" | head -n 1)
echo "libretro-linux: $COMPILER $compiler, cmake $got"
if [ "$compiler" != "$COMPILER_WANT" ]; then
  echo "libretro-linux: $COMPILER is $compiler, not GCC $COMPILER_WANT" >&2
  exit 1
fi
if [ "$got" != "$CMAKE_WANT" ]; then
  echo "libretro-linux: cmake is $got, not $CMAKE_WANT" >&2
  exit 1
fi
mkdir -p /tmp/work
cd /tmp/work
if [ "$CONTROL" = 1 ]; then
  echo "add_compile_options(-Wmissing-variable-declarations)" >control.cmake
  CORE_ARGS="$CORE_ARGS -DCMAKE_PROJECT_muhtari_INCLUDE=/tmp/work/control.cmake"
fi
LIBNAME=${CORENAME}_libretro.$LIB_SUFFIX
CMAKE_SOURCE_ROOT=/src

# The template script.
$CMAKE -DCMAKE_BUILD_TYPE=Release $CORE_ARGS "$CMAKE_SOURCE_ROOT" -B$BUILD_DIR
$CMAKE --build $BUILD_DIR --target ${CORENAME}_libretro --config Release -- -j "$(nproc)"
mv $BUILD_DIR/$EXTRA_PATH/$LIBNAME $LIBNAME
strip --strip-unneeded $LIBNAME

# The runner and everything else a source build makes by default.
$CMAKE --build $BUILD_DIR -- -j "$(nproc)"
test -s $LIBNAME
test -x $BUILD_DIR/runner/muhtari-run$EXE
echo "libretro-linux: built ${LIBNAME} and all default targets"

# The recipe turns the tests off, so the drivers that write hashes.txt come
# from a second build directory. OUT holds them in the layout of a build tree,
# with the core as the recipe leaves it.
if [ "$QUALIFY" = 1 ]; then
  $CMAKE -DCMAKE_BUILD_TYPE=Release $CORE_ARGS -DMUHTARI_TESTS=ON "$CMAKE_SOURCE_ROOT" \
    -B$BUILD_DIR-tests
  $CMAKE --build $BUILD_DIR-tests \
    --target muhtari-test-diag muhtari-test-state muhtari-test-ym2151 -- -j "$(nproc)"
  mkdir /out/libretro /out/runner /out/tests
  cp $LIBNAME /out/libretro/
  cp $BUILD_DIR/runner/muhtari-run$EXE /out/runner/
  for driver in diag state ym2151; do
    cp $BUILD_DIR-tests/tests/muhtari-test-$driver$EXE /out/tests/
  done
  echo "libretro-linux: left the core, the runner and the drivers to qualify"
fi
'

# $1 is 1 for the control build.
build() {
  control_build=$1
  qualify_build=0
  set --
  if [ -n "$cmake_dir" ]; then
    set -- -v "$cmake_dir:/opt/cmake:ro"
  fi
  if [ -n "$qualify" ]; then
    # The caller's user, so that OUT does not end up owned by root.
    qualify_build=1
    set -- "$@" --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$qualify:/out"
  fi
  docker run --rm --platform "$platform" --network none --cap-drop ALL \
    --security-opt no-new-privileges "$@" -v "$source_dir:/src:ro" \
    -e LC_ALL=C -e CMAKE="$cmake_command" -e CMAKE_WANT="$cmake_want" \
    -e COMPILER="$compiler_command" -e COMPILER_WANT="$compiler_want" \
    -e BUILD_DIR="$build_dir" -e LIB_SUFFIX="$lib_suffix" -e EXE="$exe" \
    -e CONTROL="$control_build" -e QUALIFY="$qualify_build" \
    -e CORENAME="$corename" -e CORE_ARGS="$core_args" -e EXTRA_PATH="$extra_path" \
    "$image" sh -eu -c "$inside"
}

if [ "$control" = 0 ]; then
  # Report a rejected build as status 1, not as the container's status.
  rc=0
  build 0 || rc=$?
  [ "$rc" -eq 0 ] || die "the build failed with status $rc"
  exit 0
fi
rc=0
build 1 >"$tmp/build.log" 2>&1 || rc=$?
if [ "$rc" -ne 0 ] &&
  grep -q 'unrecognized command.line option.*-Wmissing-variable-declarations' "$tmp/build.log"; then
  echo "libretro-linux: control: rejected -Wmissing-variable-declarations"
  exit 0
fi
cat "$tmp/build.log" >&2
die "control: the build did not fail naming -Wmissing-variable-declarations (exit $rc)"
