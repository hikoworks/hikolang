#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_float_suite) {

TEST_CASE(decimal_floats_without_exponent)
{
	auto result = hk2::tokenize("12.34");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 5);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(signed_decimal_floats_without_exponent)
{
	auto positive = hk2::tokenize("+12.34");
	REQUIRE(positive.size() == 1);
	REQUIRE(positive[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(positive[0].size() == 6);
	REQUIRE(positive[0].offset() == 0);

	auto negative = hk2::tokenize("-12.34");
	REQUIRE(negative.size() == 1);
	REQUIRE(negative[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(negative[0].size() == 6);
	REQUIRE(negative[0].offset() == 0);
}

TEST_CASE(decimal_floats_with_exponent)
{
	auto result = hk2::tokenize("12.34e+5");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 8);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(signed_decimal_floats_with_exponent)
{
	auto positive = hk2::tokenize("+12.34e5");
	REQUIRE(positive.size() == 1);
	REQUIRE(positive[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(positive[0].size() == 8);
	REQUIRE(positive[0].offset() == 0);

	auto negative = hk2::tokenize("-12.34e-5");
	REQUIRE(negative.size() == 1);
	REQUIRE(negative[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(negative[0].size() == 9);
	REQUIRE(negative[0].offset() == 0);
}

TEST_CASE(hexadecimal_floats_without_exponent)
{
	auto result = hk2::tokenize("0x1.a");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 5);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(signed_hexadecimal_floats_without_exponent)
{
	auto positive = hk2::tokenize("+0x1.a");
	REQUIRE(positive.size() == 1);
	REQUIRE(positive[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(positive[0].size() == 6);
	REQUIRE(positive[0].offset() == 0);

	auto negative = hk2::tokenize("-0x1.a");
	REQUIRE(negative.size() == 1);
	REQUIRE(negative[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(negative[0].size() == 6);
	REQUIRE(negative[0].offset() == 0);
}

TEST_CASE(hexadecimal_floats_with_exponent)
{
	auto result = hk2::tokenize("0x1.ap+5");
	REQUIRE(result.size() == 1);
	REQUIRE(result[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(result[0].size() == 8);
	REQUIRE(result[0].offset() == 0);
}

TEST_CASE(signed_hexadecimal_floats_with_exponent)
{
	auto positive = hk2::tokenize("+0x1.ap5");
	REQUIRE(positive.size() == 1);
	REQUIRE(positive[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(positive[0].size() == 8);
	REQUIRE(positive[0].offset() == 0);

	auto negative = hk2::tokenize("-0x1.ap-5");
	REQUIRE(negative.size() == 1);
	REQUIRE(negative[0].kind() == hk2::token::kind_type::floating_point);
	REQUIRE(negative[0].size() == 9);
	REQUIRE(negative[0].offset() == 0);
}

};
