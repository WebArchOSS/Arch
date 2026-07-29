# tests/engine/network

- `url_tests.cpp`: full URLs with every component, default vs. explicit ports, IPv6 host literals, percent-encoding/decoding (including malformed-sequence tolerance), and error cases (missing scheme, empty host, invalid or out-of-range port, unterminated IPv6 literal).
- `http_message_tests.cpp`: request and status line parsing (including the HTTP/2-style bare major version), header parsing (case-insensitive lookup, duplicate preservation, obs-fold continuation, tolerance for bare LF line endings), body-framing detection, and chunked-transfer-encoding decoding (including the classic "Wikipedia" example, chunk extensions, trailers, and malformed input).

Run directly after building, or via `ctest` from the build directory.
