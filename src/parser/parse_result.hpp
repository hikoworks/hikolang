
#pragma once

#include "ast/node.hpp"
#include <memory>
#include <expected>
#include <concepts>

namespace hk {

enum class parse_failure { no_match, reported };

[[nodiscard]] constexpr bool to_bool(parse_failure failure) noexcept
{
    return failure == parse_failure::reported;
}

template<typename T>
using parse_result = std::expected<T, parse_failure>;

template<std::derived_from<ast::node> T>
using parse_result_ptr = parse_result<std::unique_ptr<T>>;

constexpr std::unexpected<parse_failure> tokens_did_not_match = std::unexpected{parse_failure::no_match};

}
