# tests/integration

Cross-subsystem tests: full page loads, navigation, and scenarios that span the parser, renderer, and networking stack together.

Empty for now because there's no `engine/core` yet to integrate those subsystems in the first place; see `engine/core/README.md`. Once that exists, this is where a test like "fetch a response, tokenize and parse it into a DOM, run its scripts, lay it out, and check the resulting display list" belongs, rather than in any single subsystem's own test directory.
