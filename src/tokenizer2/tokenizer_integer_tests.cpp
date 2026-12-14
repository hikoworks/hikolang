
#include "tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(tokenizer_integer_suite) {

TEST_CASE(zero)
{
    auto result = hk2::tokenize("0");
    REQUIRE(result.size() == 1);
    REQUIRE(result[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result[0].size() == 1);
    REQUIRE(result[0].offset() == 0);
}

TEST_CASE(decimal_integers)
{
    auto result = hk2::tokenize("123456789");
    REQUIRE(result.size() == 1);
    REQUIRE(result[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result[0].size() == 9);
    REQUIRE(result[0].offset() == 0);
}

TEST_CASE(integer_base_prefixes)
{
    auto hexadecimal = hk2::tokenize("0x12");
    REQUIRE(hexadecimal.size() == 1);
    REQUIRE(hexadecimal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(hexadecimal[0].size() == 4);
    REQUIRE(hexadecimal[0].offset() == 0);

    auto binary = hk2::tokenize("0b10");
    REQUIRE(binary.size() == 1);
    REQUIRE(binary[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(binary[0].size() == 4);
    REQUIRE(binary[0].offset() == 0);

    auto decimal = hk2::tokenize("0d12");
    REQUIRE(decimal.size() == 1);
    REQUIRE(decimal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(decimal[0].size() == 4);
    REQUIRE(decimal[0].offset() == 0);

    auto octal = hk2::tokenize("0o17");
    REQUIRE(octal.size() == 1);
    REQUIRE(octal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(octal[0].size() == 4);
    REQUIRE(octal[0].offset() == 0);
}

TEST_CASE(signed_integers)
{
    auto positive = hk2::tokenize("+12");
    REQUIRE(positive.size() == 1);
    REQUIRE(positive[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(positive[0].size() == 3);
    REQUIRE(positive[0].offset() == 0);

    auto negative = hk2::tokenize("-12");
    REQUIRE(negative.size() == 1);
    REQUIRE(negative[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(negative[0].size() == 3);
    REQUIRE(negative[0].offset() == 0);
}

TEST_CASE(signed_integers_with_base_prefixes)
{
    auto positive_hexadecimal = hk2::tokenize("+0x12");
    REQUIRE(positive_hexadecimal.size() == 1);
    REQUIRE(positive_hexadecimal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(positive_hexadecimal[0].size() == 5);
    REQUIRE(positive_hexadecimal[0].offset() == 0);

    auto negative_binary = hk2::tokenize("-0b10");
    REQUIRE(negative_binary.size() == 1);
    REQUIRE(negative_binary[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(negative_binary[0].size() == 5);
    REQUIRE(negative_binary[0].offset() == 0);
}

TEST_CASE(integer_digit_separators)
{
    auto result = hk2::tokenize("1'234'567");
    REQUIRE(result.size() == 1);
    REQUIRE(result[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(result[0].size() == 9);
    REQUIRE(result[0].offset() == 0);
}

TEST_CASE(integer_base_prefixes_with_digit_separators)
{
    auto hexadecimal = hk2::tokenize("0x12'34");
    REQUIRE(hexadecimal.size() == 1);
    REQUIRE(hexadecimal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(hexadecimal[0].size() == 7);
    REQUIRE(hexadecimal[0].offset() == 0);

    auto binary = hk2::tokenize("0b1'0");
    REQUIRE(binary.size() == 1);
    REQUIRE(binary[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(binary[0].size() == 5);
    REQUIRE(binary[0].offset() == 0);

    auto decimal = hk2::tokenize("0d12'34");
    REQUIRE(decimal.size() == 1);
    REQUIRE(decimal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(decimal[0].size() == 7);
    REQUIRE(decimal[0].offset() == 0);

    auto octal = hk2::tokenize("0o12'34");
    REQUIRE(octal.size() == 1);
    REQUIRE(octal[0].kind() == hk2::token::kind_type::integer);
    REQUIRE(octal[0].size() == 7);
    REQUIRE(octal[0].offset() == 0);
}

TEST_CASE(integer_with_other_tokens_and_whitespace)
{
    auto result = hk2::tokenize("before 12 after");
    REQUIRE(result.size() == 3);
    REQUIRE(result[1].kind() == hk2::token::kind_type::integer);
    REQUIRE(result[1].size() == 2);
    REQUIRE(result[1].offset() == 7);
}

TEST_CASE(integer_with_adjacent_other_tokens)
{
    auto result = hk2::tokenize("(12)");
    REQUIRE(result.size() == 3);
    REQUIRE(result[1].kind() == hk2::token::kind_type::integer);
    REQUIRE(result[1].size() == 2);
    REQUIRE(result[1].offset() == 1);
}



};
