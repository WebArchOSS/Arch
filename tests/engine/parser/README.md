# tests/engine/parser

`tokenizer_tests.cpp`: a full document (DOCTYPE through nested tags), every attribute value form plus boolean attributes and duplicate-attribute handling, comments (including unterminated at EOF), DOCTYPE (simple form, case-insensitivity, and the `force_quirks` flag for a form with a PUBLIC identifier), named and numeric character references (including an unknown-name fallback to literal text), RAWTEXT handling for `script`/`style` (including the false-positive `</` case that was a real infinite-loop bug before it was fixed), bogus-comment recovery, a lone `<` as literal text, the ignored empty end tag `</>`, and a set of adversarial inputs whose only real assertion is that tokenization terminates at all.

Run directly after building, or via `ctest` from the build directory.
