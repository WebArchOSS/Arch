#include "archsearch/query.h"

namespace archsearch {

bool build_search_url(const std::string& query, const SearchOptions& options, archnet::Url& out,
                       std::string& error) {
    if (query.empty()) {
        error = "search query must not be empty";
        return false;
    }

    out = archnet::Url{};
    out.scheme = "https";
    out.host = "www.bing.com";
    out.path = "/search";

    std::string q = "q=" + archnet::percent_encode(query, archnet::EncodeSet::QueryParam);
    if (options.market) {
        q += "&mkt=" + archnet::percent_encode(*options.market, archnet::EncodeSet::QueryParam);
    }
    if (options.count) {
        q += "&count=" + std::to_string(*options.count);
    }
    if (options.offset) {
        q += "&first=" + std::to_string(*options.offset);
    }
    if (options.safe_search) {
        q += "&safeSearch=" + archnet::percent_encode(*options.safe_search, archnet::EncodeSet::QueryParam);
    }

    out.query = q;
    return true;
}

}  // namespace archsearch
