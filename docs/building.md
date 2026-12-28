# Building from source

The [latest release](https://github.com/szTheory/muhtari/releases/latest) has ready-made archives. Build from source
for a system they do not cover.

## Requirements

- CMake 3.25 or newer.
- A C compiler and a C++ compiler.

## Build

From the top of the source tree:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DMUHTARI_TESTS=OFF
cmake --build build
```

`-DMUHTARI_TESTS=OFF` builds the products only, so nothing is downloaded.

| Product | Path |
| --- | --- |
| C library | `build/libmuhtari.a` (`muhtari.lib` with MSVC) |
| Runner | `build/runner/muhtari-run` (`muhtari-run.exe` on Windows) |
| libretro core | `build/libretro/muhtari_libretro.so` (`.dylib` on macOS, `.dll` on Windows) |
| Core information file | `build/libretro/muhtari_libretro.info` |

Visual Studio and Xcode choose the configuration at build time: run `cmake --build build --config Release`. The
library, runner and core then land in a `Release` directory under `build`, `build/runner` and `build/libretro`.

Next: [RetroArch setup](libretro.md), [runner options](runner.md) or [using the library](embedding.md).

## Compilers

The source has been built with GCC 9.4, 12 and 13, and with MinGW GCC cross-compiling for Windows. A nightly job
compares what libretro's GCC 9.4, GCC 12.4 and MinGW compilers build with a tested build
([maintaining](maintaining.md#libretro-recipe)); GCC 13 has had a build check only. GCC 9.4 prints conversion
warnings and MinGW prints two warnings; the build still succeeds.

## Developing muhtari

`cmake --workflow --preset ci` builds and runs the tests, after you fetch the pinned test tools. It needs CMake 4.3
and Ninja and treats warnings as errors, so it is not the way to build with the compilers above. See
[testing](testing.md#the-entry-point) for the fetch commands.
