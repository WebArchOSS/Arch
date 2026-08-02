add_subdirectory(support)

# engine/js, engine/network, engine/search, engine/parser, and
# engine/renderer no longer have entries here: each is now a submodule
# (ArchJS, ArchNet, ArchSearch, ArchHTML, ArchRender respectively) with
# its own tests/ directory and its own CMakeLists.txt, which registers
# its tests automatically once engine/CMakeLists.txt's add_subdirectory
# calls pull each submodule in. tests/support remains here for future
# cross-subsystem integration tests (see tests/integration/), which
# don't belong inside any single submodule.
