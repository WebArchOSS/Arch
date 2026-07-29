#pragma once

#include <optional>
#include <string>

#include "archnet/url.h"

namespace archsearch {

// Optional parameters for a Bing web search request. A field left unset
// is simply omitted from the resulting query string, letting Bing apply
// its own default.
struct SearchOptions {
    std::optional<std::string> market;       // e.g. "en-US"; Bing's "mkt" parameter
    std::optional<int> count;                // results per page; Bing's "count" parameter
    std::optional<int> offset;               // pagination offset; Bing's "first" parameter
    std::optional<std::string> safe_search;  // "off" | "moderate" | "strict"; Bing's "safeSearch"
};

// Builds the URL for a Bing web search for `query`. This is ArchSearch's
// entire job as described in docs/ARCHITECTURE.md: a front end that
// constructs the query URL, not a search index of its own. Actually
// sending this request over the network is engine/network's job once it
// has real transport (see engine/network/README.md for why that doesn't
// exist yet); this function only builds the URL.
//
// Returns false, leaving `error` set and `out` unspecified, only if
// `query` is empty. There is no other way for this to fail: arbitrary
// text is always a valid query value once percent-encoded.
bool build_search_url(const std::string& query, const SearchOptions& options, archnet::Url& out,
                       std::string& error);

}  // namespace archsearch
