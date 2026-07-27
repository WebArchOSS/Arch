# engine/js (ArchJS)

Custom JavaScript engine, implemented as an Abstract Syntax Tree interpreter, with a fallback interface to Gecko's JavaScript infrastructure planned for if the from-scratch implementation falls behind schedule.

## Status

- `include/archjs/token.h`, `include/archjs/lexer.h`, `src/lexer.cpp`: a real, tested lexer. Tokenizes identifiers, keywords, numeric literals (decimal, hex, octal, binary, legacy octal, separators, exponents, BigInt suffix), string literals (with escapes), template literals (flat, no `${}` substitution yet), and all punctuators.
- `tools/lex_main.cpp`: a small CLI, `archjs_lex`, that prints the token stream for a file or stdin. Useful for manually inspecting lexer behavior.
- Parser, AST, and evaluator: not started.

## Known gaps in the lexer

- No regex literal support. `/` always lexes as division; telling a regex apart from division needs grammatical context, which is the parser's job.
- Template literal substitutions (`${...}`) are not parsed out; the whole template is one opaque token.
- Identifiers are ASCII plus `_` and `$` only; no Unicode identifiers or `\uXXXX` identifier escapes.
- Legacy octal literals and octal string escapes are flagged as errors rather than parsed, since this lexer targets strict-mode JS only.

See `tests/engine/js/lexer_tests.cpp` for the behavior this is actually verified against.
