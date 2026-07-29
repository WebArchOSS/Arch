# engine/network

Networking stack: connection handling, TLS, caching, and protocol support.

## Status

- `include/archnet/url.h`, `src/url.cpp`: a real, tested URL parser and serializer. Scheme, userinfo, host (including bracketed IPv6 literals), port (with well-known defaults per scheme), path, query, and fragment, plus percent-encode/decode helpers with three encode sets (`UserInfo`, `PathLike` for a path/query/fragment as a whole, `QueryParam` for one query parameter's value when building a query string from individual key/value pairs, added while building `engine/search` since it needs to escape `&`/`=`/`+` that `PathLike` deliberately leaves alone). `to_string(const Url&)` round-trips a well-formed, already-canonical URL exactly.
- `include/archnet/http_message.h`, `src/http_message.cpp`: real, tested HTTP/1.1 message parsing: request lines, status lines, headers (case-insensitive lookup, duplicate preservation, obs-fold tolerance), body-framing detection (Content-Length vs. chunked vs. neither), and a chunked-transfer-encoding decoder.
- Actual transport (opening a socket, TLS handshake and certificate validation, connection pooling, sending bytes over the wire): not started, and not attempted in this environment. Everything above is pure parsing and framing logic with no I/O, chosen deliberately: the sandbox this was built in has no network egress, so an actual sockets/TLS implementation could not be exercised or verified here in any meaningful way. That work needs a real environment to test against.
- Caching: not started.

## Known simplifications

- `parse_url` is not a full WHATWG URL Standard implementation: no IDNA/punycode for non-ASCII hosts, no relative-URL resolution, no scheme-specific special-casing (`file:`, `blob:`, etc. are all treated the same as any other scheme). IPv6 literals are recognized well enough not to misread their colons as a port separator, but are not validated as well-formed addresses.
- `percent_encode` uses two encode sets (`UserInfo`, `PathLike`) rather than the standard's several slightly-different per-component sets.
- `parse_headers` tolerates obs-fold continuation lines for compatibility, which is a known HTTP request-smuggling vector (RFC 9112 section 5.2) if this code ever sits in front of another HTTP implementation that interprets folding differently; a security-hardened deployment should reject obs-fold outright instead of folding it in.
- `determine_body_framing` only looks at headers: it cannot apply the "HEAD/1xx/204/304 responses never have a body" or "a response with neither header is read until connection close" rules, since those need to know whether this is a request or a response and what the status/method were. See the function's doc comment for exactly what a caller needs to add on top.

See `tests/engine/network/url_tests.cpp` and `tests/engine/network/http_message_tests.cpp` for the behavior this is actually verified against.
