# Contributing to Project Arch

## Before you start

Project Arch uses a single monorepo. If a change touches a shared interface between the engine, the renderer, and the networking stack, update all affected components in one pull request so the build stays atomic.

## Code standards

- Core engine, parser, renderer, and networking code is written in C++ and C.
- Platform UI wrappers use the native language required by that platform: Objective-C or Objective-C++ for macOS, Swift or Objective-C for iOS.
- Build configuration, tests, and CI scripts use Python or JavaScript.
- Keep comments short and objective. Reserve comments for clarifying non-obvious, low-level logic, not for narrating what the code already shows.
- Do not use em dashes in code or documentation. Use en dashes, commas, periods, or colons instead.
- Avoid emojis in all repository text.

## Pull requests

Fill out the pull request template completely. Linting, CodeQL analysis, and the debug and release build workflows must pass before a maintainer reviews the change.

Before opening a pull request, run `python3 tools/run_tests.py` locally; it configures, builds, and runs the same test suite CI does. Format C++ changes with the repository's `.clang-format` and check them against `.clang-tidy` before pushing, since `lint.yml` enforces both.

## Issues

Use the bug report or feature request template under `.github/ISSUE_TEMPLATE/`.

## Submodules

External libraries are added under `third_party/` as git submodules, tracked in `.gitmodules`. Proprietary Arch components are never added as submodules.
