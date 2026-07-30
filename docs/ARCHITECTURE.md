# Architecture

## Repository model

Project Arch is a single monorepo. A from-scratch browser needs tight coupling between the JavaScript engine, the rendering pipeline, and the networking stack, so keeping them in one repository lets an interface change land in one atomic commit across engine, renderer, and platform wrappers, rather than coordinating multiple submodule updates. Third-party libraries are the only thing brought in as submodules, tracked in `.gitmodules`.

## Language matrix

| Layer | Language(s) |
| --- | --- |
| Core engine, parser, renderer, networking | C++, C |
| macOS UI wrapper | Objective-C, Objective-C++ |
| iOS UI wrapper | Swift, Objective-C |
| Build tooling, CI, tests | Python, JavaScript |

## Core components

### ArchJS
A custom JavaScript engine implemented as a lightweight Abstract Syntax Tree interpreter, under `engine/js/`. If the from-scratch interpreter is not ready in time for a milestone, the engine interface must expose a fallback path to Gecko's JavaScript infrastructure so the rest of the browser is not blocked.

### Native rendering pipeline
Layout and painting go through low-level graphics abstractions rather than a native OS WebView: OpenGL, Vulkan, Metal, or DirectX, depending on the platform. Backends live under `engine/renderer/{gl,vulkan,metal,d3d}/`. A WebView is acceptable only when no other technical pathway exists on a given platform.

### ArchSearch
The default search routing layer, under `engine/search/`. It presents its own front end and query-handling logic rather than copying Google's visual theme or assets, and routes queries to the Bing search index. It is the default search engine for new profiles.

## Platform and ABI matrix

**Primary:** Android (SDK 26 / Android 8 through SDK 37 / Android 17), Windows 10 through Windows 11, Windows 7 through 8.1, Linux (Fedora, Ubuntu, Linux Mint, Arch Linux, and other major distributions).

**Intermediate:** iOS 8 through iOS 26.1 (including older hardware such as the iPhone 5s and 2015-era iPads), macOS (broad backward compatibility across Intel and Apple Silicon), BSD (FreeBSD, OpenBSD, NetBSD).

**Secondary:** Android Legacy (SDK 8 / Android 2.2 through SDK 25 / Android 7.1, lightweight standalone profile), Windows XP through Vista and Windows Server 2003 through 2025 and beyond, ChromeOS.

**ABIs:** ARM (armeabi-v7a, arm64, arm64-v8a), x86 (x86, x86_64, x64), Aarch (Aarch32, Aarch64).

## Licensing

- Core browser and engine: GPL-3.0. Any fork or modified version must remain open source under the same terms.
- APIs, extension SDKs, and standalone libraries meant for third-party consumption: a permissive license such as MIT or LGPL, so external developers are not forced to open-source their own independent work.

## Directory layout

```
CMakeLists.txt  root build entry point (engine + tests only)
VERSION         current version string

engine/
  CMakeLists.txt
  core/       glue between subsystems
  parser/     HTML and CSS parsing
  renderer/   CMakeLists.txt, gl/, vulkan/, metal/, d3d/ backends
  network/    networking stack
  js/         ArchJS
  search/     ArchSearch

platform/
  windows/ linux/ macos/ ios/ android/ bsd/
  (built through Xcode or Gradle where the OS requires it; see docs/BUILDING.md)

tests/
  CMakeLists.txt
  engine/     unit tests, one directory per engine module above
  integration/  cross-subsystem tests

resources/    shared cross-platform assets (icons, ArchSearch front-end templates)
tools/        build configuration, CI scripts, test tooling
third_party/  submodules for external libraries
docs/         project documentation
```

Every leaf module under `engine/` other than `engine/js`, `engine/network`, `engine/search`, and `engine/parser` currently builds a placeholder static library from a single empty translation unit, purely so `cmake -B build -S .` configures cleanly today, with one exception at a non-leaf level: `engine/renderer` itself now has a real, tested backend-agnostic display list, while its `gl/`, `vulkan/`, `metal/`, and `d3d/` subdirectories remain placeholders, since those genuinely need a GPU, a display server, and platform SDKs this sandboxed environment doesn't have (see `engine/renderer/README.md`). `engine/js` has a real, tested lexer and a parser covering both expressions and statements; `engine/network` has real, tested URL and HTTP/1.1 message parsing (no actual transport yet; see `engine/network/README.md` for why); `engine/search` has a real, tested Bing query URL builder on top of it; `engine/parser` has a real, tested HTML tokenizer (no tree construction or CSS parsing yet). Each remaining placeholder is meant to be deleted the moment real source files land in that module.

This document will grow as each subsystem moves from placeholder to implementation.
