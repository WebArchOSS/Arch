# Building Project Arch

The root CMake configuration exists and configures cleanly today. `engine/js`, `engine/network`, `engine/search`, `engine/parser`, and `engine/renderer` are each a separate submodule (ArchJS, ArchNet, ArchSearch, ArchHTML, ArchRender; see `docs/ARCHITECTURE.md`) with real, tested code and, for the first four, real CLI tools (`archjs_lex`, `archjs_parse`, `archhtml_tokenize`). `engine/core` and the GPU-specific renderer backends inside ArchRender (`gl/`, `vulkan/`, `metal/`, `d3d/`) still build placeholder static libraries from a single empty source file, since each is blocked on something concrete (see their READMEs). There is still no distributable browser: no UI, no DOM tree construction, no CSS, no layout, and no JS evaluator yet, only the pieces listed above. Per-platform toolchain integration below is provisional and will be updated as the real UI wrappers land.

## Common prerequisites

- CMake
- A C++ toolchain (see per-platform notes below)
- Python 3, for build scripts and CI tooling
- Git, with submodules initialized: `git submodule update --init --recursive` (this fetches ArchJS, ArchNet, ArchSearch, ArchHTML, and ArchRender, plus ArchSearch's own nested dependency on ArchNet, and any real third-party libraries under `third_party/`)

## Windows

- Toolchain: MSVC (Windows 10/11) or MinGW for the legacy profile (Windows 7 through 8.1)
- `cmake -B build -S .`
- `cmake --build build --config Release`

## Linux

- Toolchain: GCC or Clang
- `cmake -B build -S .`
- `cmake --build build`
- Packaging targets produce DEB, RPM, or AppImage output, matching the Installer Build CI.

## macOS

- Toolchain: Xcode command line tools, Objective-C++ for the UI wrapper
- `cmake -B build -S . -G Xcode`
- Signing and notarization are required for distribution; see `docs/SECURITY.md` and the repository's CI secrets configuration for certificate handling.

## iOS

- Toolchain: Xcode, Swift or Objective-C for the UI wrapper
- Build through the Xcode project generated for the `platform/ios/` target.

## Android

- Toolchain: Android NDK and SDK, covering SDK 26 through SDK 37 for the primary profile, and SDK 8 through SDK 25 for the legacy profile
- Gradle drives the build from `platform/android/`.

## BSD

- Toolchain: Clang or GCC, following the same CMake flow as Linux, with BSD-specific system calls isolated in `engine/network/` and `platform/bsd/`.

This document will expand with exact flags and troubleshooting notes as each platform's build stabilizes.
