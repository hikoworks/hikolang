#include "unescape_string_literal.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(unescape_string_literal_suite) {

TEST_CASE(copies_text_without_escapes)
{
    REQUIRE(hk::unescape_string_literal("").value() == "");
    REQUIRE(hk::unescape_string_literal("hello world").value() == "hello world");
    REQUIRE(hk::unescape_string_literal("first\n\u4e8c\u884c\u76ee").value() == "first\n\u4e8c\u884c\u76ee");
}

TEST_CASE(control_character_escapes)
{
    REQUIRE(hk::unescape_string_literal(R"(a\a\b\f\n\r\t\vz)").value() == "a\a\b\f\n\r\t\vz");
}

TEST_CASE(null_escape)
{
    REQUIRE(hk::unescape_string_literal(R"(a\0b)").value() == std::string("a\0b", 3));
    REQUIRE(hk::unescape_string_literal(R"(\012)").value() == std::string("\0" "12", 3));
}

TEST_CASE(backslash_and_quote_escapes)
{
    REQUIRE(hk::unescape_string_literal(R"(\\)").value() == "\\");
    REQUIRE(hk::unescape_string_literal(R"(\\n)").value() == "\\n");
    REQUIRE(hk::unescape_string_literal(R"(\\\n)").value() == "\\\n");
    REQUIRE(hk::unescape_string_literal(R"(\'\"\`)").value() == "'\"`");
}

TEST_CASE(hexadecimal_code_units)
{
    REQUIRE(hk::unescape_string_literal(R"(\xc3\xA9)").value() == "\u00e9");
    REQUIRE(hk::unescape_string_literal(R"(\x414)").value() == "A4");
    REQUIRE(hk::unescape_string_literal(R"(\x9g\x9)").value() == "\tg\t");
    REQUIRE(hk::unescape_string_literal(R"(\x00)").value() == std::string(1, '\0'));
    // Code-units are not validated as UTF-8.
    REQUIRE(hk::unescape_string_literal(R"(\xff)").value() == "\xff");
}

TEST_CASE(unicode_code_points)
{
    // The first and last code-point of each UTF-8 sequence length.
    REQUIRE(hk::unescape_string_literal(R"(\u{0})").value() == std::string(1, '\0'));
    REQUIRE(hk::unescape_string_literal(R"(\u{7f}\u{80})").value() == "\x7f\xc2\x80");
    REQUIRE(hk::unescape_string_literal(R"(\u{7ff}\u{800})").value() == "\xdf\xbf\xe0\xa0\x80");
    REQUIRE(hk::unescape_string_literal(R"(\u{ffff}\u{10000})").value() == "\xef\xbf\xbf\xf0\x90\x80\x80");
    REQUIRE(hk::unescape_string_literal(R"(\u{10FFFF})").value() == "\xf4\x8f\xbf\xbf");
    // Code-points around the surrogate range.
    REQUIRE(hk::unescape_string_literal(R"(\u{d7ff}\u{e000})").value() == "\ud7ff\ue000");
    REQUIRE(hk::unescape_string_literal(R"(\u{000000041}z)").value() == "Az");
}

TEST_CASE(unicode_names)
{
    REQUIRE(hk::unescape_string_literal(R"(\N{GREEK SMALL LETTER ALPHA}z)").value() == "\u03b1z");
    REQUIRE(hk::unescape_string_literal(R"(\N{GRINNING FACE})").value() == "\U0001f600");
    // A name alias.
    REQUIRE(hk::unescape_string_literal(R"(\N{LATIN CAPITAL LETTER GHA})").value() == "\u01a2");
}

TEST_CASE(invalid_unicode_code_points)
{
    for (auto const escape : {
             R"(\u{})", R"(\u{4g})", R"(\u{-1})", R"(\u{ 41})", R"(\u{d800})", R"(\u{dfff})",
             R"(\u{110000})", R"(\u{100000000})",
         }) {
        auto const result = hk::unescape_string_literal(std::string{"ab"} + escape + "cd");
        REQUIRE(not result.has_value());
        REQUIRE(result.error().offset == 2);
        REQUIRE(result.error().size == std::string_view{escape}.size());
    }
}

TEST_CASE(unknown_unicode_names)
{
    // Control characters have no name that ICU can find.
    for (auto const escape : {R"(\N{})", R"(\N{NO SUCH NAME})", R"(\N{LINE FEED})"}) {
        auto const result = hk::unescape_string_literal(std::string{"ab"} + escape + "cd");
        REQUIRE(not result.has_value());
        REQUIRE(result.error().offset == 2);
        REQUIRE(result.error().size == std::string_view{escape}.size());
    }
}

TEST_CASE(missing_closing_brace)
{
    for (auto const escape : {R"(\u{)", R"(\u{41)", R"(\N{SPACE)"}) {
        auto const result = hk::unescape_string_literal(std::string{"ab"} + escape);
        REQUIRE(not result.has_value());
        REQUIRE(result.error().offset == 2);
        REQUIRE(result.error().size == std::string_view{escape}.size());
    }
}

TEST_CASE(missing_argument)
{
    for (auto const escape : {R"(\x)", R"(\xg)", R"(\u)", R"(\u41)", R"(\N)", R"(\NA)"}) {
        auto const result = hk::unescape_string_literal(std::string{"ab"} + escape);
        REQUIRE(not result.has_value());
        REQUIRE(result.error().offset == 2);
        REQUIRE(result.error().size == 2);
    }
}

TEST_CASE(unknown_escapes)
{
    // The error covers the whole UTF-8 sequence of the escaped character.
    for (auto const escape : {R"(\q)", R"(\?)", R"(\1)", R"(\X)", "\\ ", "\\\u00e9", "\\\U0001f600"}) {
        auto const result = hk::unescape_string_literal(std::string{"ab"} + escape + "cd");
        REQUIRE(not result.has_value());
        REQUIRE(result.error().offset == 2);
        REQUIRE(result.error().size == std::string_view{escape}.size());
    }
}

TEST_CASE(trailing_backslash)
{
    auto const result = hk::unescape_string_literal("ab\\");

    REQUIRE(not result.has_value());
    REQUIRE(result.error().offset == 2);
    REQUIRE(result.error().size == 1);
}

TEST_CASE(reports_the_first_error)
{
    auto const result = hk::unescape_string_literal(R"(\n\q\u{d800})");

    REQUIRE(not result.has_value());
    REQUIRE(result.error().offset == 2);
    REQUIRE(result.error().size == 2);
}

};
