#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_identifier_suite) {

TEST_CASE(ascii_letter_identifiers)
{
	auto lowercase = hk2::tokenize("hello");
	REQUIRE(lowercase.size() == 1);
	REQUIRE(lowercase[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(lowercase[0].size() == 5);
	REQUIRE(lowercase[0].offset() == 0);

	auto uppercase = hk2::tokenize("World");
	REQUIRE(uppercase.size() == 1);
	REQUIRE(uppercase[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(uppercase[0].size() == 5);
	REQUIRE(uppercase[0].offset() == 0);
}

TEST_CASE(dollar_and_underscore_identifier_starts)
{
	auto dollar = hk2::tokenize("$value");
	REQUIRE(dollar.size() == 1);
	REQUIRE(dollar[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(dollar[0].size() == 6);
	REQUIRE(dollar[0].offset() == 0);

	auto underscore = hk2::tokenize("_value");
	REQUIRE(underscore.size() == 1);
	REQUIRE(underscore[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(underscore[0].size() == 6);
	REQUIRE(underscore[0].offset() == 0);
}

TEST_CASE(unicode_identifier_above_u00ff)
{
	auto start = hk2::tokenize("すmetal");
	REQUIRE(start.size() == 1);
	REQUIRE(start[0].kind() == hk2::token::kind_type::identifier);
    REQUIRE(start[0].size() == 8);
	REQUIRE(start[0].offset() == 0);

    auto further = hk2::tokenize("コーヒー");
	REQUIRE(further.size() == 1);
	REQUIRE(further[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(further[0].size() == 12);
	REQUIRE(further[0].offset() == 0);

}

TEST_CASE(digits_in_identifier_continuation)
{
	auto result = hk2::tokenize("name123");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].size() == 7);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(identifier_with_other_tokens_and_whitespace)
{
	auto result = hk2::tokenize("before name123 after");
	REQUIRE(result.size() == 3);
	REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[1].size() == 7);
	REQUIRE(result[1].offset() == 7);
}

TEST_CASE(identifier_with_adjacent_other_tokens)
{
	auto result = hk2::tokenize("(name123)");
	REQUIRE(result.size() == 3);
	REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[1].size() == 7);
	REQUIRE(result[1].offset() == 1);
}

TEST_CASE(identifier_op_unicode)
{
	auto result = hk2::tokenize("hello∈");
	REQUIRE(result.size() == 2);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].size() == 5);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result[1].size() == 3);
	REQUIRE(result[1].offset() == 5);
}

TEST_CASE(identifier_e3id_op_unicode)
{
	auto result = hk2::tokenize("コーヒー∈");
	REQUIRE(result.size() == 2);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].size() == 12);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result[1].size() == 3);
	REQUIRE(result[1].offset() == 12);
}

TEST_CASE(identifier_e2id_op_unicode)
{
	auto result = hk2::tokenize("⅐⅑⅒⅓∈");
	REQUIRE(result.size() == 2);
	REQUIRE(result[0].kind() == hk2::token::kind_type::identifier);
	REQUIRE(result[0].size() == 12);
	REQUIRE(result[0].offset() == 0);
	REQUIRE(result[1].kind() == hk2::token::kind_type::op);
	REQUIRE(result[1].size() == 3);
	REQUIRE(result[1].offset() == 12);
}

};
