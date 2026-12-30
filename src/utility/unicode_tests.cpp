
#include "unicode.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(unicode_suite) 
{

TEST_CASE(unicode_decode_valid) 
{
    auto const utf8_str = std::string{"Hello, 世界!"};
    auto utf32_str = std::u32string{};
    auto ptr = utf8_str.data();
    auto const end = ptr + utf8_str.size();

    while (ptr != end) {
        auto const code_point = hk::decode_utf8_code_point(ptr, end);
        utf32_str.push_back(code_point);

        REQUIRE(code_point <= 0x10ffff);
    }

    REQUIRE(utf32_str == U"Hello, 世界!");
}

TEST_CASE(unicode_decode_boundary_and_invalid_long_sequences)
{
    auto const input = std::string{"\xf4\x8f\xbf\xbf\xf4\x90\x80\x80\xf8\x80\x80\x80\x80"};
    auto ptr = input.data();
    auto const end = ptr + input.size();

    REQUIRE(hk::decode_utf8_code_point(ptr, end) == 0x10ffff);
    REQUIRE(hk::decode_utf8_code_point(ptr, end) == std::to_underlying(hk::unicode_error::out_of_range));
    REQUIRE(hk::decode_utf8_code_point(ptr, end) == std::to_underlying(hk::unicode_error::overlong_encoding));
    REQUIRE(ptr == end);
}

};
