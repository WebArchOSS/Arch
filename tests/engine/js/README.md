# tests/engine/js

`lexer_tests.cpp` is a real, passing test suite for `engine/js`'s lexer: identifiers and contextual keywords, every numeric literal form, string escapes, flat template literals, maximal-munch punctuator parsing, comment skipping, newline tracking for future ASI support, and the documented regex gap.

Run directly after building, or via `ctest` from the build directory.
