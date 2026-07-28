# tests/engine/js

- `lexer_tests.cpp`: identifiers (ASCII, raw Unicode bytes, and `\uXXXX` escapes), contextual keywords, every numeric literal form, string escapes including legacy octal, template literals with nested substitutions (nested braces, strings, and nested templates inside a substitution), regex literals and the regex-vs-divide heuristic, maximal-munch punctuator parsing, comment skipping, and newline tracking for ASI.
- `parser_tests.cpp`: operator precedence and associativity (including right-associative `**` and assignment), ternary chaining, member/call/optional-chaining chains, `new` (including its documented `new new Foo()` gap and why `new (expr)()` isn't affected by it), array and object literals (holes, spread, shorthand, computed keys), template literal substitutions parsed recursively (nested templates included), the postfix-vs-ASI newline rule, and basic syntax error reporting.

Run directly after building, or via `ctest` from the build directory.
