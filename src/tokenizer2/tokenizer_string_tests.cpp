#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_string_suite) {

TEST_CASE(single_quoted_strings)
{
	auto result = hk2::tokenize("'hello'");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::single_quoted_string);
	REQUIRE(result.tokens[0].size() == 7);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(double_quoted_strings)
{
	auto result = hk2::tokenize("\"hello\"");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::double_quoted_string);
	REQUIRE(result.tokens[0].size() == 7);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(backtick_quoted_strings)
{
	auto result = hk2::tokenize("`hello`");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::backtick_quoted_string);
	REQUIRE(result.tokens[0].size() == 7);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(strings_allow_newlines_and_unicode)
{
	auto result = hk2::tokenize("\"first line\n二行目\"");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::double_quoted_string);
	REQUIRE(result.tokens[0].size() == 22);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(escaped_terminating_quotes)
{
	auto single = hk2::tokenize("'it\\'s'");
	REQUIRE(single.tokens.size() == 1);
	REQUIRE(single.tokens[0].kind() == hk2::token::kind_type::single_quoted_string);
	REQUIRE(single.tokens[0].size() == 7);

	auto double_quote = hk2::tokenize("\"say \\\"hi\\\"\"");
	REQUIRE(double_quote.tokens.size() == 1);
	REQUIRE(double_quote.tokens[0].kind() == hk2::token::kind_type::double_quoted_string);
	REQUIRE(double_quote.tokens[0].size() == 12);

	auto backtick = hk2::tokenize("`use \\` here`");
	REQUIRE(backtick.tokens.size() == 1);
	REQUIRE(backtick.tokens[0].kind() == hk2::token::kind_type::backtick_quoted_string);
	REQUIRE(backtick.tokens[0].size() == 13);
}

TEST_CASE(unterminated_strings_return_error_tokens)
{
	auto single = hk2::tokenize("'unterminated");
	REQUIRE(single.tokens.size() == 1);
	REQUIRE(single.tokens[0].kind() == hk2::token::kind_type::eof_in_single_quoted_string_error);
	REQUIRE(single.tokens[0].size() == 13);
	REQUIRE(single.tokens[0].offset() == 0);

	auto double_quote = hk2::tokenize("\"unterminated");
	REQUIRE(double_quote.tokens.size() == 1);
	REQUIRE(double_quote.tokens[0].kind() == hk2::token::kind_type::eof_in_double_quoted_string_error);
	REQUIRE(double_quote.tokens[0].size() == 13);
	REQUIRE(double_quote.tokens[0].offset() == 0);

	auto backtick = hk2::tokenize("`unterminated");
	REQUIRE(backtick.tokens.size() == 1);
	REQUIRE(backtick.tokens[0].kind() == hk2::token::kind_type::eof_in_backtick_quoted_string_error);
	REQUIRE(backtick.tokens[0].size() == 13);
	REQUIRE(backtick.tokens[0].offset() == 0);
}


};
