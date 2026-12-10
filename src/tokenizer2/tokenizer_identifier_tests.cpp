#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_identifier_suite) {

TEST_CASE(ascii_letter_identifiers)
{
	auto lowercase = hk2::tokenize("hello");
	REQUIRE(lowercase.tokens.size() == 1);
	REQUIRE(lowercase.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(lowercase.tokens[0].size() == 5);
	REQUIRE(lowercase.tokens[0].offset() == 0);

	auto uppercase = hk2::tokenize("World");
	REQUIRE(uppercase.tokens.size() == 1);
	REQUIRE(uppercase.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(uppercase.tokens[0].size() == 5);
	REQUIRE(uppercase.tokens[0].offset() == 0);
}

TEST_CASE(dollar_and_underscore_identifier_starts)
{
	auto dollar = hk2::tokenize("$value");
	REQUIRE(dollar.tokens.size() == 1);
	REQUIRE(dollar.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(dollar.tokens[0].size() == 6);
	REQUIRE(dollar.tokens[0].offset() == 0);

	auto underscore = hk2::tokenize("_value");
	REQUIRE(underscore.tokens.size() == 1);
	REQUIRE(underscore.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(underscore.tokens[0].size() == 6);
	REQUIRE(underscore.tokens[0].offset() == 0);
}

TEST_CASE(unicode_identifier_above_u00ff)
{
	auto start = hk2::tokenize("すmetal");
	REQUIRE(start.tokens.size() == 1);
	REQUIRE(start.tokens[0].kind() == hk2::token::kind_type::identifier);
    REQUIRE(start.tokens[0].size() == 8);
	REQUIRE(start.tokens[0].offset() == 0);

    auto further = hk2::tokenize("コーヒー");
	REQUIRE(further.tokens.size() == 1);
	REQUIRE(further.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(further.tokens[0].size() == 12);
	REQUIRE(further.tokens[0].offset() == 0);

}

TEST_CASE(digits_in_identifier_continuation)
{
	auto result = hk2::tokenize("name123");
	REQUIRE(result.tokens.size() == 1);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[0].size() == 7);
	REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(identifier_with_other_tokens_and_whitespace)
{
	auto result = hk2::tokenize("before name123 after");
	REQUIRE(result.tokens.size() == 3);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[1].size() == 7);
	REQUIRE(result.tokens[1].offset() == 7);
}

TEST_CASE(identifier_with_adjacent_other_tokens)
{
	auto result = hk2::tokenize("(name123)");
	REQUIRE(result.tokens.size() == 3);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[1].size() == 7);
	REQUIRE(result.tokens[1].offset() == 1);
}

TEST_CASE(identifier_op_unicode)
{
	auto result = hk2::tokenize("hello∈");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[0].size() == 5);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 3);
	REQUIRE(result.tokens[1].offset() == 5);
}

TEST_CASE(identifier_e3id_op_unicode)
{
	auto result = hk2::tokenize("コーヒー∈");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[0].size() == 12);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 3);
	REQUIRE(result.tokens[1].offset() == 12);
}

TEST_CASE(identifier_e2id_op_unicode)
{
	auto result = hk2::tokenize("⠁⠇⠗⠟∈");
	REQUIRE(result.tokens.size() == 2);
	REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result.tokens[0].size() == 12);
	REQUIRE(result.tokens[0].offset() == 0);
	REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result.tokens[1].size() == 3);
	REQUIRE(result.tokens[1].offset() == 12);
}

};
