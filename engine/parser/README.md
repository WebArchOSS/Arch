# engine/parser

HTML and CSS parsing, producing the trees consumed by the renderer.

## Status

- `include/archhtml/token.h`, `include/archhtml/tokenizer.h`, `src/tokenizer.cpp`: a real, tested HTML tokenizer. Tags (start/end, attributes in all three value forms, self-closing, boolean attributes, duplicate-attribute handling), comments, DOCTYPE (with a simplified quirks-mode flag), character references (a small hardcoded named set plus full decimal/hex numeric support), and RAWTEXT handling for `script`/`style`/`textarea`/`title`/`xmp`/`iframe`/`noembed`/`noframes`/`noscript` so `<` inside those elements' content is never misread as a tag.
- `tools/tokenize_main.cpp` (`archhtml_tokenize`): a small CLI that prints the token stream for a file or stdin.
- Tree construction (turning the token stream into an actual DOM): not started. This is a separate, larger piece: implied tags (e.g. browsers silently insert `<tbody>`), the adoption agency algorithm for misnested formatting elements, and foreign content mode for embedded SVG/MathML all live there, not in the tokenizer.
- CSS parsing: not started.

## Known simplifications

- Named character references cover a small, common hardcoded set (around 15 entries), not the full WHATWG table (which has roughly 2000). Numeric references (`&#65;`, `&#x41;`) are fully supported. Only the semicolon-terminated named forms are recognized; the legacy no-semicolon forms some very old HTML relies on (e.g. `&amp` without a `;`) are not.
- DOCTYPE parsing captures the name and flags anything beyond a bare `<!DOCTYPE html>` as `force_quirks`, rather than implementing the full quirks-mode detection algorithm (which also inspects PUBLIC/SYSTEM identifiers against a legacy compatibility table).
- "Bogus comment" recovery (for something like `<?xml ... ?>` or a stray `<!` that isn't a real comment or DOCTYPE) is simplified: still recovered as a Comment token, but not guaranteed to match every corner of the spec's parse-error state transitions.
- `textarea` and `title` are technically RCDATA in the real spec (character references ARE decoded inside them), not RAWTEXT; this tokenizer treats all nine raw-text-ish elements the same way (no decoding) for simplicity.
- CDATA sections (`<![CDATA[...]]>`) are only meaningful inside foreign content (SVG/MathML) in real HTML; since foreign content isn't implemented, one appearing in ordinary HTML is treated as a bogus comment, which matches how a real tokenizer treats it outside foreign content anyway.

A genuine bug was caught here by testing rather than assumed away: a `</` appearing inside `<script>` content that wasn't actually the closing tag (e.g. inside a JS string literal) could send the tokenizer into an infinite loop, rewinding to the exact same failing position on every call. Fixed by committing the falsely-matched text and continuing forward instead of rewinding; see `test_raw_text_with_false_positive_closing_sequence_inside` in the test file.

See `tests/engine/parser/tokenizer_tests.cpp` for the behavior this is actually verified against.
