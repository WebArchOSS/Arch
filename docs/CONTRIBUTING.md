# Contributing to Project Arch

## Before you start

Project Arch is a main repository plus five submodules, one per original component: ArchJS, ArchNet, ArchSearch, ArchHTML, ArchRender. Where you open a pull request depends on what you're changing:

- Changing behavior inside one original component (its lexer, its parser, its URL handling, whatever): open the PR in that component's own repository (e.g. a JS parser fix goes to ArchJS, not here).
- Changing an interface *between* two original components (say, something ArchSearch expects from ArchNet): that needs a PR in each affected component's repository, plus a follow-up PR here bumping the submodule pointer(s) to the new commits once those land. There's no single atomic commit that covers both sides the way there would be in a plain monorepo; see `docs/ARCHITECTURE.md` for why that trade-off was made deliberately.
- Changing `engine/core`, `platform/`, or anything not inside a submodule: that's a normal PR directly in this repository.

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

Two kinds live under `.gitmodules`: each original Arch component (see "Before you start" above) and true third-party libraries under `third_party/`. After cloning, run `git submodule update --init --recursive` to fetch everything (this also pulls ArchSearch's own nested dependency on ArchNet; see ArchSearch's README). To pull in someone else's updates to a submodule rather than push your own, `git submodule update --remote <path>` followed by a commit here that bumps the pointer is the usual flow.
