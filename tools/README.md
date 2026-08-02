# tools

Build configuration, CI scripts, and test tooling.

## run_tests.py

Configures, builds, and runs the full ctest suite:

```
python3 tools/run_tests.py
python3 tools/run_tests.py --build-dir build --build-type Release
python3 tools/run_tests.py --clean
```

Requires CMake on PATH; see `docs/BUILDING.md`. Also runs `git submodule update --init --recursive` automatically if `engine/js` looks uninitialized (pass `--no-submodules` to skip that). This is what `debug-build.yml`, `release-build.yml`, and `installer-build.yml` all call in CI, so local runs match CI exactly.

## Linting

`lint.yml` runs `clang-format` (config: `.clang-format`) and `clang-tidy` (config: `.clang-tidy`) against everything under `engine/` and `tests/`, and `ruff` against this directory's Python. There is no JavaScript tooling here yet, so `eslint` has nothing to check; add it once one exists.
