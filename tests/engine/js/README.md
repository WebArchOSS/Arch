# tests/engine/js

`lexer_tests.cpp` is a real, passing test suite for `engine/js`'s lexer: identifiers (ASCII, raw Unicode bytes, and `\uXXXX` escapes), contextual keywords, every numeric literal form, string escapes including legacy octal, template literals with nested substitutions (including nested braces, strings, and nested templates inside a substitution), regex literals and the regex-vs-divide heuristic, maximal-munch punctuator parsing, comment skipping, and newline tracking for future ASI support.

Run directly after building, or via `ctest` from the build directory.
