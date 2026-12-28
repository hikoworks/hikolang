#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_string_suite) {

TEST_CASE(single_quoted_strings)
{
	auto result = hk::tokenize("'hello'");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::single_quoted_string);
	REQUIRE(result[0].size() == 7);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(double_quoted_strings)
{
	auto result = hk::tokenize("\"hello\"");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::double_quoted_string);
	REQUIRE(result[0].size() == 7);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(backtick_quoted_strings)
{
	auto result = hk::tokenize("`hello`");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::backtick_quoted_string);
	REQUIRE(result[0].size() == 7);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(strings_allow_newlines_and_unicode)
{
	auto result = hk::tokenize("\"first line\n二行目\"");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::double_quoted_string);
	REQUIRE(result[0].size() == 22);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(escaped_terminating_quotes)
{
	auto single = hk::tokenize("'it\\'s'");
	REQUIRE(single.size() == 1);
	REQUIRE(single[0].kind() == hk::token::kind_type::single_quoted_string);
	REQUIRE(single[0].size() == 7);

	auto double_quote = hk::tokenize("\"say \\\"hi\\\"\"");
	REQUIRE(double_quote.size() == 1);
	REQUIRE(double_quote[0].kind() == hk::token::kind_type::double_quoted_string);
	REQUIRE(double_quote[0].size() == 12);

	auto backtick = hk::tokenize("`use \\` here`");
	REQUIRE(backtick.size() == 1);
	REQUIRE(backtick[0].kind() == hk::token::kind_type::backtick_quoted_string);
	REQUIRE(backtick[0].size() == 13);
}

TEST_CASE(unterminated_strings_return_error_tokens)
{
	auto single = hk::tokenize("'unterminated");
	REQUIRE(single.size() == 1);
	REQUIRE(single[0].kind() == hk::token::kind_type::single_quoted_string_eof_error);
	REQUIRE(single[0].size() == 13);
	REQUIRE(single[0].offset() == 0);

	auto double_quote = hk::tokenize("\"unterminated");
	REQUIRE(double_quote.size() == 1);
	REQUIRE(double_quote[0].kind() == hk::token::kind_type::double_quoted_string_eof_error);
	REQUIRE(double_quote[0].size() == 13);
	REQUIRE(double_quote[0].offset() == 0);

	auto backtick = hk::tokenize("`unterminated");
	REQUIRE(backtick.size() == 1);
	REQUIRE(backtick[0].kind() == hk::token::kind_type::backtick_quoted_string_eof_error);
	REQUIRE(backtick[0].size() == 13);
	REQUIRE(backtick[0].offset() == 0);
}

TEST_CASE(trailing_escape_returns_unterminated_string_error)
{
    auto single = hk::tokenize("'text\\");
    auto double_quote = hk::tokenize("\"text\\");
    auto backtick = hk::tokenize("`text\\");

    REQUIRE(single.size() == 1);
    REQUIRE(single[0] == hk::token::kind_type::single_quoted_string_eof_error);
    REQUIRE(double_quote.size() == 1);
    REQUIRE(double_quote[0] == hk::token::kind_type::double_quoted_string_eof_error);
    REQUIRE(backtick.size() == 1);
    REQUIRE(backtick[0] == hk::token::kind_type::backtick_quoted_string_eof_error);
}


};
