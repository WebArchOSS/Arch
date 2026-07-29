#include "archsearch/query.h"

#include "micro_test.h"

using archsearch::build_search_url;
using archsearch::SearchOptions;

namespace {

void test_basic_query() {
    archnet::Url url;
    std::string error;
    CHECK(build_search_url("cats", SearchOptions{}, url, error));
    CHECK_EQ(url.scheme, "https");
    CHECK_EQ(url.host, "www.bing.com");
    CHECK_EQ(url.path, "/search");
    REQUIRE_EQ(url.query.has_value(), true);
    CHECK_EQ(*url.query, "q=cats");
}

void test_query_with_space() {
    archnet::Url url;
    std::string error;
    CHECK(build_search_url("cats and dogs", SearchOptions{}, url, error));
    CHECK_EQ(*url.query, "q=cats%20and%20dogs");
}

void test_query_with_ampersand_is_escaped() {
    // Without escaping, an '&' in the query would be misread as starting
    // a new query parameter and corrupt the URL.
    archnet::Url url;
    std::string error;
    CHECK(build_search_url("AT&T", SearchOptions{}, url, error));
    CHECK_EQ(*url.query, "q=AT%26T");
}

void test_query_with_equals_and_plus_are_escaped() {
    archnet::Url url;
    std::string error;
    CHECK(build_search_url("a=b+c", SearchOptions{}, url, error));
    CHECK_EQ(*url.query, "q=a%3Db%2Bc");
}

void test_all_options_appear_in_order() {
    SearchOptions options;
    options.market = "en-US";
    options.count = 20;
    options.offset = 10;
    options.safe_search = "strict";

    archnet::Url url;
    std::string error;
    CHECK(build_search_url("weather", options, url, error));
    CHECK_EQ(*url.query, "q=weather&mkt=en-US&count=20&first=10&safeSearch=strict");
}

void test_only_some_options_set() {
    SearchOptions options;
    options.count = 5;

    archnet::Url url;
    std::string error;
    CHECK(build_search_url("news", options, url, error));
    CHECK_EQ(*url.query, "q=news&count=5");
}

void test_empty_query_is_an_error() {
    archnet::Url url;
    std::string error;
    CHECK(!build_search_url("", SearchOptions{}, url, error));
    CHECK(!error.empty());
}

void test_full_url_serialization() {
    archnet::Url url;
    std::string error;
    CHECK(build_search_url("hello world", SearchOptions{}, url, error));
    CHECK_EQ(archnet::to_string(url), "https://www.bing.com/search?q=hello%20world");
}

}  // namespace

int main() {
    RUN_TEST(test_basic_query);
    RUN_TEST(test_query_with_space);
    RUN_TEST(test_query_with_ampersand_is_escaped);
    RUN_TEST(test_query_with_equals_and_plus_are_escaped);
    RUN_TEST(test_all_options_appear_in_order);
    RUN_TEST(test_only_some_options_set);
    RUN_TEST(test_empty_query_is_an_error);
    RUN_TEST(test_full_url_serialization);

    int failures = archtest::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
