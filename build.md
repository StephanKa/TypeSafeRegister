# Build and Test

## Prerequisites

- CMake 3.23 or newer, Conan 2, Git, and a compiler supported by the selected preset.
- Python packages for the generator:

  ```powershell
  python -m pip install cmsis-svd jinja2 conan
  ```

- CMSIS SVD data. Set `CMSIS_SVD_DATA_DIR` to a checkout containing `data/`, or let CMake acquire it by adding `-DFETCH_CMSIS_SVD_DATA=ON` during configuration.

## Windows with MinGW

The current local Windows-friendly preset uses MSYS2 MinGW GCC and Ninja:

```powershell
cmake --preset win32-gcc-x64-mingw-debug
cmake --build --preset win32-gcc-x64-mingw-debug
ctest --preset win32-gcc-x64-mingw-debug --output-on-failure
```

`win32-gcc-x64-mingw-debug` adds `C:/msys64/mingw64/bin` to `PATH`. Use the matching release preset for release builds.

### Experimental C++26 SVD Reflection

With GCC 16 or newer, request the reflection example using the existing MinGW preset:

```powershell
cmake --preset win32-gcc-x64-mingw-cpp26-reflection
cmake --build --preset win32-gcc-x64-mingw-cpp26-reflection
```

CMake probes `-std=c++26 -freflection` and only adds `SvdReflectionExample` when the compiler accepts the reflection API. The main library and existing examples remain at C++23 and continue to use Python generation so their current generated API is preserved; Python dependencies and CMSIS-SVD data are still required.

## Visual Studio

```powershell
cmake --preset windows-2022-debug
cmake --build --preset windows-2022-debug
ctest --preset windows-2022-debug --output-on-failure
```

Available Visual Studio preset families are `windows-2019-*` and `windows-2022-*`.

## Linux

The CI compiler families are GCC 14-16 and Clang 20-22. For example:

```bash
cmake --preset clang-22-debug
cmake --build --preset clang-22-debug
ctest --preset clang-22-debug --output-on-failure
```

## Formatting and Static Analysis

After configuring a build directory, invoke the project targets:

```powershell
cmake --build build/debug/win32-gcc-x64-mingw-debug --target clang-format-check
cmake --build build/debug/win32-gcc-x64-mingw-debug --target clang-format-check-fix
```

On Linux with Clang 22, configure `clang-22-debug-static-analysis` to enable clang-tidy, cppcheck, and include-what-you-use, then build it:

```bash
cmake --preset clang-22-debug-static-analysis -DCXX_STANDARD=17
cmake --build --preset clang-22-debug-static-analysis
```

## Cross Compilation

`gcc-arm-debug` and `gcc-arm-release` use the ARM Cortex-M4 GNU toolchain. These builds intentionally do not build or run host tests.

## Optional vcpkg and libFuzzer paths

Conan remains the default dependency provider. To opt into vcpkg, set `VCPKG_ROOT` and use:

```bash
cmake --preset clang-22-debug-vcpkg -DFETCH_CMSIS_SVD_DATA=ON
cmake --build --preset clang-22-debug-vcpkg
ctest --preset clang-22-debug-vcpkg --output-on-failure
```

The opt-in fuzz executable is limited to Clang/libFuzzer:

```bash
cmake --preset clang-22-fuzz -DFETCH_CMSIS_SVD_DATA=ON
cmake --build --preset clang-22-fuzz
./build/debug/clang-22-fuzz/fuzz_test/TypeSafeRegisterFuzzer -max_total_time=10
```

## CPack and SBOM

CPack is opt-in and defaults to ZIP on Windows and TGZ elsewhere:

```bash
cmake --preset clang-22-release -DENABLE_PACKAGING=ON
cmake --build --preset clang-22-release
cpack --config build/release/clang-22-release/CPackConfig.cmake
```

SPDX SBOM generation is additionally gated to CMake 4.5 or newer:

```bash
cmake --preset clang-22-release -DENABLE_PACKAGING=ON -DENABLE_SBOM=ON
cmake --install build/release/clang-22-release --prefix build/release/clang-22-release/install
```