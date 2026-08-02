# Project Arch

<img src="branding/arch-wordmark.svg" alt="Project Arch" width="360">

Project Arch is a multi-platform web browser built entirely from scratch: core engine, JavaScript runtime, rendering pipeline, and networking stack, distributed as fully open source software. It avoids native OS WebViews wherever technically possible, keeping full internal control over the document lifecycle.

Please refer to our smaller README in the docs folder to easily navigate the project documentation.

## Highlights

- ArchJS: a custom JavaScript engine, implemented as a lightweight Abstract Syntax Tree interpreter, with a Gecko-based fallback interface if the from-scratch interpreter falls behind schedule.
- ArchSearch: a custom search routing layer that provides its own front end while routing queries to the Bing search index.
- Native rendering through OpenGL, Vulkan, Metal, or DirectX, selected per platform.
- Broad platform coverage: Windows, Linux, macOS, iOS, Android, BSD, and several legacy targets.

## Repository layout

This repository pulls in each original, from-scratch-built component as its own separately versioned submodule, rather than keeping everything in one monorepo. See `docs/ARCHITECTURE.md` for the full reasoning and the table of which repository lives at which path.

- `engine/`: `core` (no real code yet, stays here), plus four original components each imported as a submodule: `js` (ArchJS), `network` (ArchNet), `search` (ArchSearch), `parser` (ArchHTML), `renderer` (ArchRender)
- `platform/`: per-OS UI wrappers (Windows, Linux, macOS, iOS, Android, BSD)
- `tools/`: build configuration, CI scripts, testing utilities
- `branding/`: the project logo, every variant and format
- `third_party/`: true external libraries, imported as git submodules
- `docs/`: full project documentation

After cloning, run `git submodule update --init --recursive` to fetch everything; see `docs/BUILDING.md`.

## Status

Early architectural scaffolding. See `docs/ARCHITECTURE.md` for the engine design and `docs/BUILDING.md` for compilation instructions.

## License

Project Arch's core engine and UI are licensed under GPL-3.0. See `LICENSE`. APIs and SDKs intended for third-party use are licensed separately under a more permissive license, as described in `docs/ARCHITECTURE.md`.

## Documentation

See `docs/README.md` for the full documentation index.

Author: SSMG4
