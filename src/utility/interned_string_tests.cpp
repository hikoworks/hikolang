
#include "interned_string.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(interned_string_suite) 
{
    TEST_CASE(construct_test) {
        auto a = hk::interned_string("hello");
        auto b = hk::interned_string(std::string{"world"});
        auto c = hk::interned_string(std::string{"hello"});

        REQUIRE(a.size() == 5);
        REQUIRE(b.size() == 5);
        REQUIRE(c.size() == 5);
        REQUIRE(a.data() != b.data());
        REQUIRE(a.data() == c.data());

    }

    TEST_CASE(construct_empty_test) {
        auto a = hk::interned_string();
        auto b = hk::interned_string("");
        auto c = hk::interned_string(std::string{"world"});
        
        REQUIRE(a.data() != c.data());
        c.clear();

        REQUIRE(a.data() == b.data());
        REQUIRE(a.data() == c.data());
    }

    TEST_CASE(format_test) {
        auto const value = hk::interned_string{"hello"};

        REQUIRE(std::format("{}", value) == "hello");
        REQUIRE(std::format("{:>8.3}", value) == "     hel");
        REQUIRE(std::format("{}", hk::interned_string{}) == "");
    }

    TEST_CASE(format_preserves_embedded_null) {
        auto const value = hk::interned_string{std::string_view{"a\0b", 3}};

        REQUIRE(std::format("{}", value) == std::string("a\0b", 3));
    }
};
