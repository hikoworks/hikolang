#include "parse_result.hpp"
#include "ast/build_guard_literal_node.hpp"
#include <hikotest/hikotest.hpp>
#include <string>

TEST_SUITE(parse_result_suite)
{
    TEST_CASE(distinguishes_empty_failure_and_value) {
        auto empty = hk::parse_result<int>{};
        auto failure = hk::parse_result<int>{hk::parse_failure};
        auto value = hk::parse_result<int>{42};

        REQUIRE(empty.empty());
        REQUIRE(not empty.has_value());
        REQUIRE(not empty.has_failure());
        REQUIRE(not static_cast<bool>(empty));
        REQUIRE(empty.operator->() == nullptr);
        REQUIRE(not failure.empty());
        REQUIRE(not failure.has_value());
        REQUIRE(failure.has_failure());
        REQUIRE(not static_cast<bool>(failure));
        REQUIRE(failure.operator->() == nullptr);
        REQUIRE(not value.empty());
        REQUIRE(value.has_value());
        REQUIRE(not value.has_failure());
        REQUIRE(static_cast<bool>(value));
        REQUIRE(*value == 42);
    }

    TEST_CASE(copies_and_accesses_stored_values) {
        auto original = std::string{"original"};
        auto result = hk::parse_result<std::string>{original};
        auto const& const_result = result;

        result->append(" value");

        REQUIRE(original == "original");
        REQUIRE(*const_result == "original value");
        REQUIRE(const_result->size() == 14);
        REQUIRE(const_result.value() == "original value");
        result.value() = "changed";
        REQUIRE(*result == "changed");
    }

    TEST_CASE(moves_owned_value_out_of_result) {
        auto pointer = std::make_unique<int>(42);
        auto result = hk::parse_result<std::unique_ptr<int>>{std::move(pointer)};

        auto value = std::move(result).value();

        REQUIRE(pointer == nullptr);
        REQUIRE(value != nullptr);
        REQUIRE(*value == 42);
        REQUIRE(result.has_value());
        REQUIRE(*result == nullptr);
    }

    TEST_CASE(converts_derived_ast_pointer_to_base_result) {
        auto const text = std::string{"true"};
        auto result = hk::parse_result_ptr<hk::ast::build_guard_expression_node>{
            std::make_unique<hk::ast::build_guard_literal_node>(text.data(), text.data() + text.size(), true)};

        REQUIRE(result.has_value());
        REQUIRE(*result != nullptr);
        REQUIRE(dynamic_cast<hk::ast::build_guard_literal_node*>((*result).get()) != nullptr);
    }

    TEST_CASE(assigns_between_result_states) {
        auto result = hk::parse_result<std::string>{};

        result = hk::parse_failure;
        REQUIRE(result.has_failure());
        result = std::string{"parsed"};
        REQUIRE(result.has_value());
        REQUIRE(*result == "parsed");
        result = hk::parse_result<std::string>{};
        REQUIRE(result.empty());
    }
};
