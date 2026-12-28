#include "error_item.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(error_item_suite)
{
    TEST_CASE(to_string_includes_filename_and_message) {
        char const source[] = " hello";
        auto lines = hk::line_table{};
        lines.add(source + 6, "example.hk", 0, hk::line_table::sync_type::eof);
        lines.add(source + 1, "example.hk", 0, hk::line_table::sync_type::sof);

        auto error = hk::error_item{hk::hkc_error::missing_semicolon, source + 1, nullptr, "details"};

        REQUIRE(error.to_string(lines) ==
            "example.hk:1:1: E21001 Missing semicolon after statement.: details"
            "    0 | hello\n"
            "      | ^\n");
    }
};
