#include "line_table.hpp"
#include "tokenize.hpp"
#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_line_table_suite) {

TEST_CASE(physical_lines_cover_line_endings_and_end_of_input)
{
    auto const text = std::string_view{"a\r\nb\rc\nd\ve\ff"};
    auto table = hk::line_table{};
    table.add_lines(text);

    REQUIRE(table.find(0).offset == 0);
    REQUIRE(table.find(2).source_line_nr == 0);
    REQUIRE(table.find(3).source_line_nr == 1);
    REQUIRE(table.find(5).source_line_nr == 2);
    REQUIRE(table.find(7).source_line_nr == 3);
    REQUIRE(table.find(9).source_line_nr == 4);
    REQUIRE(table.find(11).source_line_nr == 5);
    REQUIRE(table.find(text.size()).offset == 11);

    auto empty = hk::line_table{};
    empty.add_lines("");
    REQUIRE(empty.find(0).source_line_nr == 0);

    auto trailing = hk::line_table{};
    trailing.add_lines("a\n");
    REQUIRE(trailing.find(2).offset == 2);
    REQUIRE(trailing.find(2).source_line_nr == 1);
}

TEST_CASE(directive_with_path_updates_origin_and_marks_tokens)
{
    auto const text = std::string_view{"#line 42 \"../origin.iko\"\r\nalpha\nbeta\n"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{};
    table.add_lines(text);
    table.add_lines(text, tokens, std::filesystem::path{"generated"} / "source.iko");
    table.finalize();

    REQUIRE(tokens.size() == 9);
    REQUIRE(tokens[0].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[1].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[2].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[3].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[4] == '\n');
    REQUIRE(tokens[5].string_view(text) == "alpha");
    auto const alpha = table.find(text.find("alpha"));
    REQUIRE(alpha.source_line_nr == 1);
    REQUIRE(alpha.origin_line_nr == 42);
    REQUIRE(alpha.origin_path.string() == std::filesystem::path{"origin.iko"}.string());
    auto const beta = table.find(text.find("beta"));
    REQUIRE(beta.source_line_nr == 2);
    REQUIRE(beta.origin_line_nr == 43);
    REQUIRE(beta.origin_path == alpha.origin_path);
}

TEST_CASE(directive_without_path_records_line_number)
{
    auto const text = std::string_view{"#line 17\nvalue"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{};
    table.add_lines(text);
    table.add_lines(text, tokens, "source.iko");
    table.finalize();

    REQUIRE(tokens.size() == 5);
    REQUIRE(tokens[0].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[1].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[2].kind() == hk::token::kind_type::deleted);
    REQUIRE(tokens[3] == '\n');
    auto const value = table.find(text.find("value"));
    REQUIRE(value.source_line_nr == 1);
    REQUIRE(value.origin_line_nr == 17);
    REQUIRE(value.origin_path.empty());
}

TEST_CASE(directive_without_path_retains_previous_origin_path)
{
    auto const text = std::string_view{"#line 42 \"origin.iko\"\nfirst\n#line 0\nsecond\nthird"};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{};
    table.add_lines(text);
    table.add_lines(text, tokens, std::filesystem::path{"generated"} / "source.iko");
    table.finalize();

    auto const first = table.find(text.find("first"));
    auto const second = table.find(text.find("second"));
    auto const third = table.find(text.find("third"));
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
    REQUIRE(table.find(text.find("value")).origin_line_nr == 17);
}

TEST_CASE(incomplete_and_midline_directives_are_left_untouched)
{
    auto const text = std::string_view{"value #line 9\n#line 12 \"file\""};
    auto tokens = hk::tokenize(text);
    auto table = hk::line_table{};
    table.add_lines(text);
    table.add_lines(text, tokens, "source.iko");

    REQUIRE(tokens.size() == 9);
    REQUIRE(tokens[1].string_view(text) == "#");
    REQUIRE(tokens[2].is_id(text, "line"));
    REQUIRE(tokens[5].string_view(text) == "#");
    REQUIRE(tokens[6].is_id(text, "line"));
    REQUIRE(tokens[8] == hk::token::kind_type::double_quoted_string);
    REQUIRE(table.find(text.find("#line 12")).origin_line_nr == 0);

    auto const short_text = std::string_view{"#line"};
    auto short_tokens = hk::tokenize(short_text);
    auto short_table = hk::line_table{};
    short_table.add_lines(short_text);
    short_table.add_lines(short_text, short_tokens, "source.iko");
    REQUIRE(short_tokens.size() == 2);
    REQUIRE(short_tokens[0].string_view(short_text) == "#");
}

TEST_CASE(invalid_line_number_does_not_throw)
{
    auto const text = std::string_view{"#line 99999999999999999999999999\nvalue"};
    auto [tokens, table] = hk::tokenizer("source.iko", text);

    REQUIRE(tokens[2] == hk::token::kind_type::line_directive_missing_line_number_error);
    REQUIRE(table.find(text.find("value")).source_line_nr == 1);
}

TEST_CASE(directive_path_unescapes_quotes)
{
    auto const text = std::string_view{"#line 12 \"my\\\"file.iko\"\nvalue"};
    auto [tokens, table] = hk::tokenizer("source.iko", text);

    REQUIRE(table.find(text.find("value")).origin_path.string() == "my\"file.iko");
}

};
