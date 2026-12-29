#include "error_item.hpp"
#include "tokenizer/tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(error_item_suite)
{
    TEST_CASE(to_string_includes_filename_and_message) {
        char const source[] = " hello";
        auto [tokens, lines] = hk::tokenizer("example.hk", source);

        auto error = hk::error_item{hk::hkc_error::missing_semicolon, source + 1, nullptr, "details"};

        REQUIRE(error.to_string(lines, source, "example.hk") ==
            "example.hk:1:2: E21001 Missing semicolon after statement.: details\n"
            "    1 |  hello\n"
            "      |  ^\n");
    }

    TEST_CASE(location_uses_line_directive_and_utf16_columns) {
        auto const source = std::string{"#line 42 \"origin.hk\"\nα😀bad\n"};
        auto [tokens, lines] = hk::tokenizer("generated/file.hk", source);
        auto const offset = source.find("bad");
        auto error = hk::error_item{hk::hkc_error::invalid_fqname, source.data() + offset, source.data() + offset + 3};

        REQUIRE(error.to_string(lines, source, "generated/file.hk") ==
            (std::filesystem::path{"generated"} / "origin.hk").string() +
            ":42:4: E22001 Invalid syntax of a fully qualified name.\n"
            "   42 | α😀bad\n"
            "      |    ^~~\n");
    }

    TEST_CASE(location_at_crlf_keeps_previous_line) {
        auto const source = std::string{"first\r\nsecond"};
        auto [tokens, lines] = hk::tokenizer("example.hk", source);
        auto error = hk::error_item{hk::hkc_error::missing_semicolon, source.data() + 6, nullptr};

        REQUIRE(error.to_string(lines, source, "example.hk") ==
            "example.hk:1:6: E21001 Missing semicolon after statement.\n"
            "    1 | first\n"
            "      |      ^\n");
    }
};
