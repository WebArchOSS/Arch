add_subdirectory(support)

# Test targets are added here as each engine module gains real source files
# and a corresponding test suite.
add_subdirectory(engine/js)
add_subdirectory(engine/network)
add_subdirectory(engine/search)
add_subdirectory(engine/parser)
add_subdirectory(engine/renderer)
