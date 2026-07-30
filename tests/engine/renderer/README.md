# tests/engine/renderer

`display_list_tests.cpp`: transform composition verified with concrete point math (identity, translate, scale, composed in both orders to confirm the order isn't accidentally symmetric), draw calls recorded in order, balanced and nested push/pop for clip/transform/opacity, every unbalanced-push-without-matching-pop error case (including a bare pop with no preceding push), and the dump pretty-printer's indentation.

Run directly after building, or via `ctest` from the build directory.
