# third_party

External libraries, imported as git submodules and tracked in .gitmodules. No proprietary Arch code lives here.

Empty for a concrete reason, not just because nothing has been decided yet: adding a real submodule needs `git clone`-level network access, which this sandboxed environment doesn't have. The first candidates once that's available are a real C++ test framework (Catch2 or GoogleTest, to replace `tests/support/micro_test.h`'s minimal harness) and, eventually, a TLS library for `engine/network`'s still-missing transport layer.
