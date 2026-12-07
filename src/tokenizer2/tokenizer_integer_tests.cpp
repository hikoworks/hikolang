
#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_integer_suite) {

TEST_CASE(zero)
{
    auto result = hk2::tokenize("0");
    REQUIRE(result.tokens.size() == 1);
    REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result.tokens[0].size() == 1);
    REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(decimal_integers)
{
    auto result = hk2::tokenize("123456789");
    REQUIRE(result.tokens.size() == 1);
    REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result.tokens[0].size() == 9);
    REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(integer_base_prefixes)
{
    auto hexadecimal = hk2::tokenize("0x12");
    REQUIRE(hexadecimal.tokens.size() == 1);
    REQUIRE(hexadecimal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(hexadecimal.tokens[0].size() == 4);
    REQUIRE(hexadecimal.tokens[0].offset() == 0);

    auto binary = hk2::tokenize("0b10");
    REQUIRE(binary.tokens.size() == 1);
    REQUIRE(binary.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(binary.tokens[0].size() == 4);
    REQUIRE(binary.tokens[0].offset() == 0);

    auto decimal = hk2::tokenize("0d12");
    REQUIRE(decimal.tokens.size() == 1);
    REQUIRE(decimal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(decimal.tokens[0].size() == 4);
    REQUIRE(decimal.tokens[0].offset() == 0);

    auto octal = hk2::tokenize("0o17");
    REQUIRE(octal.tokens.size() == 1);
    REQUIRE(octal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(octal.tokens[0].size() == 4);
    REQUIRE(octal.tokens[0].offset() == 0);
}

TEST_CASE(signed_integers)
{
    auto positive = hk2::tokenize("+12");
    REQUIRE(positive.tokens.size() == 1);
    REQUIRE(positive.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(positive.tokens[0].size() == 3);
    REQUIRE(positive.tokens[0].offset() == 0);

    auto negative = hk2::tokenize("-12");
    REQUIRE(negative.tokens.size() == 1);
    REQUIRE(negative.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(negative.tokens[0].size() == 3);
    REQUIRE(negative.tokens[0].offset() == 0);
}

TEST_CASE(signed_integers_with_base_prefixes)
{
    auto positive_hexadecimal = hk2::tokenize("+0x12");
    REQUIRE(positive_hexadecimal.tokens.size() == 1);
    REQUIRE(positive_hexadecimal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(positive_hexadecimal.tokens[0].size() == 5);
    REQUIRE(positive_hexadecimal.tokens[0].offset() == 0);

    auto negative_binary = hk2::tokenize("-0b10");
    REQUIRE(negative_binary.tokens.size() == 1);
    REQUIRE(negative_binary.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(negative_binary.tokens[0].size() == 5);
    REQUIRE(negative_binary.tokens[0].offset() == 0);
}

TEST_CASE(integer_digit_separators)
{
    auto result = hk2::tokenize("1'234'567");
    REQUIRE(result.tokens.size() == 1);
    REQUIRE(result.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result.tokens[0].size() == 9);
    REQUIRE(result.tokens[0].offset() == 0);
}

TEST_CASE(integer_base_prefixes_with_digit_separators)
{
    auto hexadecimal = hk2::tokenize("0x12'34");
    REQUIRE(hexadecimal.tokens.size() == 1);
    REQUIRE(hexadecimal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(hexadecimal.tokens[0].size() == 7);
    REQUIRE(hexadecimal.tokens[0].offset() == 0);

    auto binary = hk2::tokenize("0b1'0");
    REQUIRE(binary.tokens.size() == 1);
    REQUIRE(binary.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(binary.tokens[0].size() == 5);
    REQUIRE(binary.tokens[0].offset() == 0);

    auto decimal = hk2::tokenize("0d12'34");
    REQUIRE(decimal.tokens.size() == 1);
    REQUIRE(decimal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(decimal.tokens[0].size() == 7);
    REQUIRE(decimal.tokens[0].offset() == 0);

    auto octal = hk2::tokenize("0o12'34");
    REQUIRE(octal.tokens.size() == 1);
    REQUIRE(octal.tokens[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(octal.tokens[0].size() == 7);
    REQUIRE(octal.tokens[0].offset() == 0);
}

TEST_CASE(integer_with_other_tokens_and_whitespace)
{
    auto result = hk2::tokenize("before 12 after");
    REQUIRE(result.tokens.size() == 3);
    REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::integer);
    REQUIRE(result.tokens[1].size() == 2);
    REQUIRE(result.tokens[1].offset() == 7);
}

TEST_CASE(integer_with_adjacent_other_tokens)
{
    auto result = hk2::tokenize("(12)");
    REQUIRE(result.tokens.size() == 3);
    REQUIRE(result.tokens[1].kind() == hk2::token::kind_type::integer);
    REQUIRE(result.tokens[1].size() == 2);
    REQUIRE(result.tokens[1].offset() == 1);
}



};
