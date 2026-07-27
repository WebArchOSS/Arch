# engine/js (ArchJS)

Custom JavaScript engine, implemented as an Abstract Syntax Tree interpreter, with a fallback interface to Gecko's JavaScript infrastructure planned for if the from-scratch implementation falls behind schedule.

## Status

- `include/archjs/token.h`, `include/archjs/lexer.h`, `src/lexer.cpp`: a real, tested lexer. Tokenizes identifiers (including Unicode and `\uXXXX` escapes), keywords, all numeric literal forms, string literals, template literals (with `${...}` substitutions split out, nesting and all), and regex literals, in addition to every punctuator.
- `tools/lex_main.cpp`: a small CLI, `archjs_lex`, that prints the token stream for a file or stdin.
- Parser, AST, and evaluator: not started.

## Honest simplifications in the lexer

These were deliberate calls, not oversights, and are covered by tests:

- Regex-vs-divide disambiguation uses the standard previous-token heuristic (see `Lexer`'s class comment in `lexer.h`). It gets ordinary code right. One specific case, prefix vs postfix `++`/`--` immediately before a `/`, is left as "keep whatever state was true before it" rather than guessed, since fully resolving it needs the parser.
- Unicode identifiers are accepted via a byte-range heuristic (any byte with the top bit set counts), not real Unicode ID_Start/ID_Continue tables. It will not reject genuine Unicode letters; it may accept a handful of non-identifier Unicode characters it shouldn't.
- A `${...}` substitution's own text is captured as a raw source range in `Token::template_parts`, not tokenized further. A parser will lex that range separately once one exists; the boundary-finding (nested braces, strings, and nested templates included) is already correct.
- Legacy octal numeric literals and legacy octal string escapes are parsed and given a real value, with an error flag (`NumericError`/`StringError`) set, rather than rejected outright, since this lexer targets strict-mode JS only and a caller can decide what to do with the flag.

See `tests/engine/js/lexer_tests.cpp` for the behavior this is actually verified against, including the nested-template and regex-vs-divide cases above.
