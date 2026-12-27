#include "tokenize.hpp"
#include <hikotest/hikotest.hpp>
#include <array>
#include <string>
#include <string_view>

namespace {

constexpr std::array<std::string_view, 10> digits = {
    "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"
};
constexpr std::array<std::string_view, 2> anchors = {"¹", "⁴"};

}

TEST_SUITE(tokenizer_superscript_integer_suite) {

TEST_CASE(each_digit_as_single_integer)
{
    for (auto digit : digits) {
        auto result = hk2::tokenize(digit);
        REQUIRE(result.size() == 1);
        REQUIRE(result[0].kind() == hk2::token::kind_type::superscript_integer);
        REQUIRE(result[0].offset() == 0);
        REQUIRE(result[0].size() == digit.size());
        REQUIRE(result[0].string_view(digit) == digit);
    }
}

TEST_CASE(each_digit_at_start_middle_and_end)
{
    for (auto digit : digits) {
        for (auto left : anchors) {
            for (auto right : anchors) {
                std::array<std::string, 3> texts = {
                    std::string{digit} + std::string{left},
                    std::string{left} + std::string{digit} + std::string{right},
                    std::string{right} + std::string{digit}
                };
                for (auto const &text : texts) {
                    auto result = hk2::tokenize(text);
                    REQUIRE(result.size() == 1);
                    REQUIRE(result[0].kind() == hk2::token::kind_type::superscript_integer);
                    REQUIRE(result[0].offset() == 0);
                    REQUIRE(result[0].size() == text.size());
                    REQUIRE(result[0].string_view(text) == text);
                }
            }
        }
    }
}

TEST_CASE(superscript_signs)
{
    for (auto sign : {std::string_view{"⁺"}, std::string_view{"⁻"}}) {
        auto result = hk2::tokenize(sign);
        REQUIRE(result.size() == 1);
        REQUIRE(result[0].kind() == hk2::token::kind_type::superscript_integer);
        REQUIRE(result[0].offset() == 0);
        REQUIRE(result[0].size() == sign.size());
        REQUIRE(result[0].string_view(sign) == sign);

        for (auto digit : digits) {
            std::array<std::string, 3> texts = {
                std::string{sign} + std::string{digit},
                std::string{digit} + std::string{sign} + std::string{digit},
                std::string{digit} + std::string{sign}
            };
            for (auto const &text : texts) {
                auto result = hk2::tokenize(text);
                REQUIRE(result.size() == 1);
                REQUIRE(result[0].kind() == hk2::token::kind_type::superscript_integer);
                REQUIRE(result[0].offset() == 0);
                REQUIRE(result[0].size() == text.size());
                REQUIRE(result[0].string_view(text) == text);
            }
        }
    }
}

TEST_CASE(integer_with_adjacent_tokens)
{
    auto const text = std::string_view{"(¹⁴²) word"};
    auto result = hk2::tokenize(text);
    REQUIRE(result.size() == 4);
    REQUIRE(result[0] == '(');
    REQUIRE(result[1].kind() == hk2::token::kind_type::superscript_integer);
    REQUIRE(result[1].offset() == 1);
    REQUIRE(result[1].size() == 7);
    REQUIRE(result[1].string_view(text) == "¹⁴²");
    REQUIRE(result[2] == ')');
    REQUIRE(result[2].offset() == 8);
    REQUIRE(result[3].kind() == hk2::token::kind_type::identifier);
    REQUIRE(result[3].string_view(text) == "word");
    REQUIRE(result[3].offset() == 10);
}

TEST_CASE(integer_followed_by_other_unicode)
{
    for (auto text : {std::string_view{"²©"}, std::string_view{"²ⁿ"}}) {
        auto result = hk2::tokenize(text);
        REQUIRE(result.size() == 2);
        REQUIRE(result[0].kind() == hk2::token::kind_type::superscript_integer);
        REQUIRE(result[0].string_view(text) == "²");
        REQUIRE(result[0].offset() == 0);
        REQUIRE(result[1].kind() == hk2::token::kind_type::identifier);
        REQUIRE(result[1].offset() == 2);
        REQUIRE(result[1].string_view(text) == text.substr(2));
    }
}

};
