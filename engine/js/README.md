# engine/js (ArchJS)

Custom JavaScript engine, implemented as an Abstract Syntax Tree interpreter, with a fallback interface to Gecko's JavaScript infrastructure planned for if the from-scratch implementation falls behind schedule.

## Status

- `include/archjs/token.h`, `include/archjs/lexer.h`, `src/lexer.cpp`: a real, tested lexer. Tokenizes identifiers (including Unicode and `\uXXXX` escapes), keywords, all numeric literal forms, string literals, template literals (with `${...}` substitutions split out, nesting and all), and regex literals, in addition to every punctuator.
- `include/archjs/ast.h`, `include/archjs/parser.h`, `src/parser.cpp`, `src/ast.cpp`: a real, tested parser covering both expressions and statements.
  - Expressions: literals, array/object literals (spread, shorthand, computed keys), all unary/binary/logical/assignment operators with correct precedence and associativity, the conditional operator, member access and optional chaining, calls, `new`, the comma operator, and template literals (each substitution recursively re-lexed and parsed as its own expression).
  - Statements: `var`/`let`/`const` declarations, blocks, `if`/`else`, `while`, `do...while`, all three `for` forms (classic, `for-in`, `for-of`, including the classic `noIn` disambiguation), function declarations, `return`/`break`/`continue`/`throw` (each with its ASI-specific restricted-production rule), `try`/`catch`/`finally` (including the optional catch binding), `switch`, and labeled statements.
  - `ast.cpp` provides `dump()`, an s-expression pretty-printer used by tests and by `archjs_parse`.
- `tools/lex_main.cpp` (`archjs_lex`) and `tools/parse_main.cpp` (`archjs_parse`): small CLIs for manually inspecting tokens and full-program ASTs.
- Function/class expressions, destructuring, generators/async, classes, modules, and the evaluator: not started. See `parser.h`'s class comment for the exact, current list of deliberate gaps (no function expressions at all, no object literal methods, no tagged templates, `super` unrecognized, `new new Foo()` unsupported).

## Honest simplifications

These were deliberate calls, not oversights, and are covered by tests:

- Regex-vs-divide disambiguation uses the standard previous-token heuristic (see `Lexer`'s class comment in `lexer.h`). It gets ordinary code right. One specific case, prefix vs postfix `++`/`--` immediately before a `/`, is left as "keep whatever state was true before it" rather than guessed, since fully resolving it needs the parser.
- Unicode identifiers are accepted via a byte-range heuristic (any byte with the top bit set counts), not real Unicode ID_Start/ID_Continue tables. It will not reject genuine Unicode letters; it may accept a handful of non-identifier Unicode characters it shouldn't.
- A `${...}` substitution's own text is captured as a raw source range in `Token::template_parts`. The parser now lexes and parses that range as its own expression (recursively, so nested templates just work); the boundary-finding in the lexer (nested braces, strings, and nested templates included) is what makes that possible.
- Legacy octal numeric literals and legacy octal string escapes are parsed and given a real value, with an error flag (`NumericError`/`StringError`) set, rather than rejected outright, since this lexer targets strict-mode JS only and a caller can decide what to do with the flag.
- The parser's error handling is single-shot: the first error is recorded and parsing makes a best effort to keep going, but there's no real panic-mode recovery. The only safety net is forcing at least one token of progress per statement, so malformed input can't hang the parser; the resulting partial tree after an error is not meant to be pretty, just non-hanging.
- Automatic semicolon insertion (ASI) is implemented for the common cases (before `}`, at end of input, across a line terminator) plus the specific restricted productions that need it (`return`/`throw`/`break`/`continue`'s argument, postfix `++`/`--`). It deliberately reproduces the well-known "gotcha" where a missing semicolon before a line starting with `(` does *not* get one inserted, because the grammar can still continue the previous statement as a call; see `test_asi_gotcha_does_not_insert_semicolon_when_grammar_can_continue`.
- `do...while`'s trailing `;` uses the same ASI rule as everything else, rather than the spec's slightly more permissive rule specific to that statement. This only differs in a rare case (two `do...while` statements on the same line with no separating punctuation).

See `tests/engine/js/lexer_tests.cpp`, `tests/engine/js/parser_tests.cpp`, and `tests/engine/js/statement_tests.cpp` for the behavior this is actually verified against.
