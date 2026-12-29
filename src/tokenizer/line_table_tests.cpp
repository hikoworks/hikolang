#include "line_table.hpp"
#include "tokenize.hpp"
#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_line_table_suite) {

TEST_CASE(physical_lines_cover_line_endings_and_end_of_input)
{
    auto const text = std::string_view{"a\r\nb\rc\nd\ve\ff"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{"source.iko", text, tokens};

    REQUIRE(table.get(text, 0).column_nr == 0);
    REQUIRE(table.get(text, 2).line_nr == 0);
    REQUIRE(table.get(text, 3).line_nr == 1);
    REQUIRE(table.get(text, 5).line_nr == 2);
    REQUIRE(table.get(text, 7).line_nr == 3);
    REQUIRE(table.get(text, 9).line_nr == 4);
    REQUIRE(table.get(text, 11).line_nr == 5);
    REQUIRE(table.get(text, text.size()).column_nr == 1);

    auto empty_tokens = hk::tokenize("");
    auto empty = hk::line_table{"source.iko", "", empty_tokens};
    REQUIRE(empty.get("", 0).line_nr == 0);

    auto trailing_tokens = hk::tokenize("a\n");
    auto trailing = hk::line_table{"source.iko", "a\n", trailing_tokens};
    REQUIRE(trailing.get("a\n", 2).column_nr == 0);
    REQUIRE(trailing.get("a\n", 2).line_nr == 1);
}

TEST_CASE(columns_count_utf16_code_units)
{
    auto const text = std::string_view{"aα😀z\n😀x"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{"source.iko", text, tokens};

    REQUIRE(table.get(text, text.find("α")).column_nr == 1);
    REQUIRE(table.get(text, text.find("😀")).column_nr == 2);
    REQUIRE(table.get(text, text.find("z")).column_nr == 4);
    REQUIRE(table.get(text, text.find("x")).column_nr == 2);
    REQUIRE(table.get(text, text.size()).column_nr == 3);
}

TEST_CASE(directive_with_path_updates_origin_and_marks_tokens)
{
    auto const text = std::string_view{"#line 42 \"../origin.iko\"\r\nalpha\nbeta\n"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{std::filesystem::path{"generated"} / "source.iko", text, tokens};

    REQUIRE(tokens.size() == 9);
    REQUIRE(tokens[0].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[1].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[2].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[3].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[4] == '\n');
    REQUIRE(tokens[5].string_view(text) == "alpha");
    auto const alpha = table.get(text, text.find("alpha"));
    REQUIRE(alpha.line_nr == 1);
    REQUIRE(alpha.origin_line_nr == 42);
    REQUIRE(alpha.origin_path.string() == std::filesystem::path{"origin.iko"}.string());
    auto const beta = table.get(text, text.find("beta"));
    REQUIRE(beta.line_nr == 2);
    REQUIRE(beta.origin_line_nr == 43);
    REQUIRE(beta.origin_path == alpha.origin_path);
}

TEST_CASE(directive_without_path_records_line_number)
{
    auto const text = std::string_view{"#line 17\nvalue"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{"source.iko", text, tokens};

    REQUIRE(tokens.size() == 5);
    REQUIRE(tokens[0].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[1].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[2].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[3] == '\n');
    auto const value = table.get(text, text.find("value"));
    REQUIRE(value.line_nr == 1);
    REQUIRE(value.origin_line_nr == 17);
    REQUIRE(value.origin_path.empty());
}

TEST_CASE(directive_without_path_retains_previous_origin_path)
{
    auto const text = std::string_view{"#line 42 \"origin.iko\"\nfirst\n#line 0\nsecond\nthird"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{std::filesystem::path{"generated"} / "source.iko", text, tokens};

    auto const first = table.get(text, text.find("first"));
    auto const second = table.get(text, text.find("second"));
    auto const third = table.get(text, text.find("third"));
    REQUIRE(first.origin_line_nr == 42);
    REQUIRE(second.origin_line_nr == 0);
    REQUIRE(third.origin_line_nr == 1);
    REQUIRE(second.origin_path == first.origin_path);
    REQUIRE(third.origin_path == first.origin_path);
}

TEST_CASE(tokenizer_applies_directives_before_removing_tokens)
{
    auto const text = std::string_view{"#line 17\nvalue\n"};
    auto [tokens, table] = hk::tokenizer("source.iko", text);

    REQUIRE(tokens[0].string_view(text) == "value");
    REQUIRE(tokens[1] == ';');
    REQUIRE(table.get(text, text.find("value")).origin_line_nr == 17);
}

TEST_CASE(incomplete_and_midline_directives_are_left_untouched)
{
    auto const text = std::string_view{"value #line 9\n#line 12 \"file\""};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{"source.iko", text, tokens};

    REQUIRE(tokens.size() == 9);
    REQUIRE(tokens[1].string_view(text) == "#");
    REQUIRE(tokens[2].is_id(text, "line"));
    REQUIRE(tokens[5].string_view(text) == "#");
    REQUIRE(tokens[6].is_id(text, "line"));
    REQUIRE(tokens[8] == hk::token::kind_type::double_quoted_string);
    REQUIRE(table.get(text, text.find("#line 12")).origin_line_nr == 2);

    auto const short_text = std::string_view{"#line"};
    auto short_tokens = hk::tokenize(short_text);
    auto short_table = hk::line_table{"source.iko", short_text, short_tokens};
    REQUIRE(short_tokens.size() == 2);
    REQUIRE(short_tokens[0].string_view(short_text) == "#");
    REQUIRE(short_table.get(short_text, 0).line_nr == 0);
}

TEST_CASE(invalid_line_number_does_not_throw)
{
    auto const text = std::string_view{"#line 99999999999999999999999999\nvalue"};
    auto [tokens, table] = hk::tokenizer("source.iko", text);

    REQUIRE(tokens[2] == hk::token::kind_type::line_directive_missing_line_number_error);
    REQUIRE(table.get(text, text.find("value")).line_nr == 1);
}

TEST_CASE(directive_path_unescapes_quotes)
{
    auto const text = std::string_view{"#line 12 \"my\\\"file.iko\"\nvalue"};
    auto [tokens, table] = hk::tokenizer("source.iko", text);

    REQUIRE(table.get(text, text.find("value")).origin_path.string() == "my\"file.iko");
}

};
