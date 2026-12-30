
#pragma once

#include "ast/node.hpp"
#include <cassert>
#include <memory>
#include <variant>
#include <concepts>
#include <type_traits>
#include <utility>

namespace hk {

/** Tag indicating that parsing matched a construct but failed.
 * The parser reports the diagnostic separately before returning this tag.
 */
struct parse_failure_t {};

inline constexpr parse_failure_t parse_failure = parse_failure_t{};

/** Result of attempting to parse a construct.
 *
 * A default-constructed result (`return {};`) is empty: no construct matched,
 * so the caller may try another parser. A result constructed from
 * `parse_failure` means a construct matched but parsing failed; its diagnostic
 * is reported out of band and the failure should be propagated. A result
 * constructed from a value contains the successfully parsed value.
 *
 * `has_value()`, `has_failure()`, and `empty()` distinguish these states.
 * The explicit boolean conversion is true only for a value. `operator->()`
 * returns a pointer to the stored value, or nullptr if there is none.
 * Dereferencing or calling `value()` requires a value; rvalue overloads permit
 * moving it out. A stored pointer may itself be null, even when there is a value.
 */
template<typename T>
class parse_result {
public:
    parse_result()
        : _v(std::monostate{}) {}

    parse_result(T const &value)
        : _v(value) {}

    parse_result(T &&value)
        : _v(std::move(value)) {}

    template<typename U>
        requires (!std::same_as<std::remove_cvref_t<U>, T> && std::constructible_from<T, U&&>)
    parse_result(U&& value)
        : _v(std::in_place_type<T>, std::forward<U>(value)) {}

    parse_result(parse_failure_t)
        : _v(parse_failure_t{}) {}

    [[nodiscard]] constexpr bool has_value() const noexcept
    {
        return std::holds_alternative<T>(_v);
    }

    [[nodiscard]] constexpr bool has_failure() const noexcept
    {
        return std::holds_alternative<parse_failure_t>(_v);
    }

    [[nodiscard]] constexpr bool empty() const noexcept
    {
        return std::holds_alternative<std::monostate>(_v);
    }

    explicit constexpr operator bool() const noexcept
    {
        return has_value();
    }

    constexpr T const * operator->() const noexcept
    {
        return std::get_if<T>(&_v);
    }

    constexpr T* operator->() noexcept
    {
        return std::get_if<T>(&_v);
    }

    constexpr T const& operator*() const& noexcept
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(_v);
    }

    constexpr T& operator*() & noexcept
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(_v);
    }

    constexpr T const&& operator*() const&& noexcept
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(std::move(_v));
    }

    constexpr T&& operator*() && noexcept
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(std::move(_v));
    }

    [[nodiscard]] constexpr T& value() &
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(_v);
    }

    [[nodiscard]] constexpr T const& value() const&
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(_v);
    }

    [[nodiscard]] constexpr T&& value() &&
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(std::move(_v));
    }

    [[nodiscard]] constexpr T const&& value() const&&
    {
        assert(std::holds_alternative<T>(_v));
        return std::get<T>(std::move(_v));
    }

private:
    std::variant<std::monostate, T, parse_failure_t> _v;
};

/** Parse result holding an owned AST node. */
template<std::derived_from<ast::node> T>
using parse_result_ptr = parse_result<std::unique_ptr<T>>;

}
