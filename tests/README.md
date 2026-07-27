# Tests

- `engine/` — unit tests, one subdirectory per engine module, mirroring `engine/` at the repository root.
- `integration/` — cross-subsystem tests, such as a full page load exercising the parser, renderer, and networking stack together.

Test targets are wired up per module as each module gains real source files; see the module's own CMakeLists.txt.
