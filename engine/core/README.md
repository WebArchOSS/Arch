# engine/core

Glue code tying the parser, renderer, networking stack, and ArchJS together behind stable internal interfaces.

## Why this is still a placeholder, specifically

Core's job is to connect subsystems that don't fully exist yet in the form core needs them:

- `engine/parser` has a real HTML tokenizer, but not tree construction (there is no DOM to hand to anything).
- `engine/renderer` has a real display list, but nothing produces one yet: that needs a CSS parser (doesn't exist) and a layout algorithm (box model, cascade, doesn't exist) sitting between the DOM and the display list.
- `engine/network` has real parsing but no actual transport (see its README), so there's no real response body for anything downstream to consume yet.
- `engine/js` can lex, parse, and produce an AST, but has no evaluator, so "run this script" isn't a real capability yet either.

Writing "core" integration code today would mean gluing together pieces that are each individually incomplete, which produces glue that has to be rewritten the moment any one piece changes shape. That's a worse outcome than waiting: better to write this once real DOM construction and a layout algorithm exist on the other side of it.

## What this will actually need to expose, once it's not a placeholder

A rough sketch, so the eventual shape isn't a total surprise:

- A `Document` type owning a DOM tree (built from `archhtml`'s tokens) plus its associated CSS (from a not-yet-written CSS parser), exposing enough to drive layout.
- A `run_script(Document&, std::string_view source)` entry point wrapping `archjs::Parser` today and a real evaluator later, called whenever HTML parsing encounters a `<script>` element.
- A `paint(const Document&) -> std::vector<archrender::DisplayItem>` entry point: the layout algorithm's actual output, consumed by whichever `engine/renderer` backend the platform wrapper selected.
- Wiring `engine/network`'s parsing to a real transport once one exists, so a fetched response can become a `Document`.

None of this can be built honestly without the pieces it depends on existing first.
