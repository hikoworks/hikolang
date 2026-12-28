#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_version_suite) {

TEST_CASE(version_at_end_of_input)
{
	auto result = hk::tokenize("12.34.56");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 8);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(version_starting_with_zero)
{
	auto result = hk::tokenize("0.1.0");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 5);
}

TEST_CASE(version_ends_at_other_character)
{
	auto result = hk::tokenize("1.2.3.4");
	REQUIRE(result.size() == 3);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 5);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
	REQUIRE(result[1].offset() == 5);
	REQUIRE(result[2].kind() == hk::token::kind_type::integer);
	REQUIRE(result[2].offset() == 6);
}

TEST_CASE(second_dot_without_digit_is_not_a_version)
{
	auto result = hk::tokenize("1.2.x");
	REQUIRE(result.size() == 3);
	REQUIRE(result[0].kind() == hk::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 3);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
	REQUIRE(result[1].offset() == 3);
	REQUIRE(result[2].kind() == hk::token::kind_type::identifier);
}

TEST_CASE(version_with_patch_wildcard)
{
	auto result = hk::tokenize("1.2.*");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 5);
}

TEST_CASE(version_with_minor_and_patch_wildcard)
{
	auto result = hk::tokenize("1.*.*");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 5);
}

TEST_CASE(version_with_minor_wildcard)
{
	auto result = hk::tokenize("1.*.3");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk::token::kind_type::version);
	REQUIRE(result[0].size() == 5);
}

TEST_CASE(multiplication_of_float_is_not_a_version)
{
	auto result = hk::tokenize("1.*x");
	REQUIRE(result.size() == 3);
	REQUIRE(result[0].kind() == hk::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 2);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
	REQUIRE(result[1].offset() == 2);
	REQUIRE(result[1].size() == 1);
	REQUIRE(result[2].kind() == hk::token::kind_type::identifier);
}

TEST_CASE(empty_minor_is_not_a_version)
{
	auto result = hk::tokenize("1..2");
	REQUIRE(result.size() == 3);
	REQUIRE(result[0].kind() == hk::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 2);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
}

TEST_CASE(second_dot_at_end_of_input_is_not_a_version)
{
	auto result = hk::tokenize("1.2.");
	REQUIRE(result.size() == 2);
	REQUIRE(result[0].kind() == hk::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 3);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
	REQUIRE(result[1].offset() == 3);
}

TEST_CASE(range_operator_is_not_a_version)
{
	auto result = hk::tokenize("0...255");
	REQUIRE(result.size() == 3);
	REQUIRE(result[0].kind() == hk::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 2);
	REQUIRE(result[1].kind() == hk::token::kind_type::op);
	REQUIRE(result[1].size() == 2);
	REQUIRE(result[2].kind() == hk::token::kind_type::integer);
}

};
