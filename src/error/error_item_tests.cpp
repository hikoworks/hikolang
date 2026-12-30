#include "error_item.hpp"
#include "tokenizer/tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(error_item_suite)
{
    TEST_CASE(to_string_includes_filename_and_message) {
        auto const source = std::string{" hello"};
        auto [tokens, lines] = hk::tokenizer(source);

        auto error = hk::error_item{source.data() + 1, nullptr, {}, "Missing semicolon.", "Add a semicolon.", "details"};

        REQUIRE(error.to_string(lines, source, "example.hk") ==
            "example.hk:1:2: error: Missing semicolon.\n"
            "    1 |  hello\n"
            "      |  ^\n"
            "  Add a semicolon.\n"
            "  debug: details\n");
    }

    TEST_CASE(location_uses_line_directive_and_utf16_columns) {
        auto const source = std::string{"#line 42 \"origin.hk\"\nα😀bad\n"};
        auto [tokens, lines] = hk::tokenizer(source);
        auto const offset = source.find("bad");
        auto error = hk::error_item{source.data() + offset, source.data() + offset + 3, {},
            "Invalid name.", "Check the name.", {}};

        REQUIRE(error.to_string(lines, source, "generated/file.hk") ==
            (std::filesystem::path{"generated"} / "origin.hk").string() +
            ":42:4: error: Invalid name.\n"
            "   42 | α😀bad\n"
            "      |    ^~~\n"
            "  Check the name.\n");
    }

    TEST_CASE(location_at_crlf_keeps_previous_line) {
        auto const source = std::string{"first\r\nsecond"};
        auto [tokens, lines] = hk::tokenizer(source);
        auto error = hk::error_item{source.data() + 6, nullptr, {}, "Missing semicolon.", "Add a semicolon.", {}};

        REQUIRE(error.to_string(lines, source, "example.hk") ==
            "example.hk:1:6: error: Missing semicolon.\n"
            "    1 | first\n"
            "      |      ^\n"
            "  Add a semicolon.\n");
    }
};
