# tests/engine/search

`query_tests.cpp`: basic query URL construction, percent-encoding of spaces and of structurally-significant characters (`&`, `=`, `+`) in the query text, every optional parameter (market, count, offset, safe search) appearing in the right order when set, an empty-query error case, and full URL serialization via `engine/network`'s `to_string`.

Run directly after building, or via `ctest` from the build directory.
