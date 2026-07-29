# engine/search (ArchSearch)

Default search routing layer: its own front end, routing queries to the Bing search index.

## Status

- `include/archsearch/query.h`, `src/query.cpp`: a real, tested query URL builder. Given a search query and optional parameters (market/locale, results count, pagination offset, safe search level), builds the exact `https://www.bing.com/search?...` URL as an `archnet::Url`, correctly percent-encoding the query so that structural characters (`&`, `=`, `+`) in the user's search text can't corrupt the query string (see `engine/network`'s `EncodeSet::QueryParam`, added for exactly this).
- Actually sending the request: not started. That is `engine/network`'s job once it has real transport, which it does not yet (no sockets/TLS; see `engine/network/README.md`). ArchSearch's job, per `docs/ARCHITECTURE.md`, is specifically the front end and query construction, not the index or the network dispatch, so this is scoped correctly, not incomplete.

See `tests/engine/search/query_tests.cpp` for the behavior this is actually verified against, including the case that motivated `EncodeSet::QueryParam`: a query containing "AT&T" must not have its `&` end up unescaped in the resulting query string.
