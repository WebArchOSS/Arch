# Architecture

## Repository model

Project Arch is a hybrid: a main repository (this one) that pulls in each original, from-scratch-built component as its own repository via a git submodule, rather than a single monorepo containing everything.

**Submodules, one per original component:**

| Path | Repository | Namespace |
| --- | --- | --- |
| `engine/js` | [ArchJS](https://github.com/WebArchOSS/ArchJS) | `archjs` |
| `engine/network` | [ArchNet](https://github.com/WebArchOSS/ArchNet) | `archnet` |
| `engine/search` | [ArchSearch](https://github.com/WebArchOSS/ArchSearch) | `archsearch` |
| `engine/parser` | [ArchHTML](https://github.com/WebArchOSS/ArchHTML) | `archhtml` |
| `engine/renderer` | [ArchRender](https://github.com/WebArchOSS/ArchRender) | `archrender` |

Each is independently buildable and independently tested (its own `CMakeLists.txt`, its own `tests/`, its own CI), and each keeps its own commit history, issues, and pull requests separate from Arch's. ArchSearch is the one exception with a dependency on another original component (ArchNet, for its `Url` type): it vendors ArchNet as its own nested submodule for standalone builds, guarded by CMake's `if(NOT TARGET arch_network)` so the same code builds cleanly both on its own and as a sibling submodule inside Arch, without ever defining `arch_network` twice. See ArchSearch's own README for the details.

**What stays directly in this repository:** `engine/core` (no real code yet: see its README for why splitting it out now would be premature), `platform/` (each platform wrapper's own SDK dependency makes a separate repo less valuable at this stage), and everything that isn't engine code at all: `docs/`, `tools/`, `resources/`, `branding/`, and true third-party libraries (tracked the same way, via `.gitmodules`).

**Why split originals out at all, given the tight coupling between them:** an interface change that spans, say, ArchNet and ArchSearch now means a pull request in each of those repos plus a submodule-pointer bump in Arch, rather than one atomic commit here. That's a real cost, accepted deliberately in exchange for each original component being independently versioned, independently reusable, and independently developed, rather than only ever existing bundled inside this specific browser.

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
.gitmodules     submodule declarations: originals (ArchJS, ArchNet,
                ArchSearch, ArchHTML, ArchRender) and, eventually, real
                third-party dependencies

engine/
  CMakeLists.txt
  core/       glue between subsystems (no real code yet, not a submodule)
  parser/     ArchHTML submodule: HTML tokenizer
  renderer/   ArchRender submodule: CMakeLists.txt, display list,
              gl/, vulkan/, metal/, d3d/ backends
  network/    ArchNet submodule: URL and HTTP/1.1 message parsing
  js/         ArchJS submodule: lexer, expression and statement parser
  search/     ArchSearch submodule: Bing query URL construction

platform/
  windows/ linux/ macos/ ios/ android/ bsd/
  (built through Xcode or Gradle where the OS requires it; see docs/BUILDING.md)

tests/
  CMakeLists.txt
  support/      shared minimal test harness, also vendored into each
                submodule for its own standalone testing
  engine/core/  still empty; nothing to test until engine/core has code
  integration/  cross-subsystem tests (not yet written)

resources/    shared cross-platform assets (icons, ArchSearch front-end templates)
branding/     the project logo, every variant and format
tools/        build configuration, CI scripts, test tooling
third_party/  submodules for true external libraries
docs/         project documentation
```

Note what's absent from `tests/`: no `tests/engine/js`, `tests/engine/network`, `tests/engine/search`, or `tests/engine/parser` directories. Each of those submodules carries its own `tests/` internally and registers its tests automatically once `engine/CMakeLists.txt`'s `add_subdirectory` calls pull that submodule in; there's no need for a parallel entry at the top level for something a submodule already owns.

`engine/core` is still a placeholder static library from a single empty translation unit, purely so `cmake -B build -S .` configures cleanly today; see its README for exactly what it's blocked on. Every other `engine/` entry is a submodule with real, tested code, except that `engine/renderer`'s own `gl/`, `vulkan/`, `metal/`, and `d3d/` subdirectories (inside the ArchRender submodule) remain placeholders themselves, for reasons specific to each: see `engine/renderer/README.md`.

This document will grow as each subsystem moves from placeholder to implementation, and as engine/core eventually earns its own submodule split the same way the others did.
