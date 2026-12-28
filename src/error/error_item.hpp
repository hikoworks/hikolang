#pragma once

#include "hkc_error.hpp"
#include "tokenizer/line_table.hpp"
#include <string>
#include <format>
#include <vector>
#include <cassert>
#include <filesystem>
#include <expected>
#include <compare>

namespace hk {

class error_item {
public:
    constexpr error_item() noexcept = default;
    error_item(error_item const&) = default;
    error_item(error_item&&) = default;
    error_item& operator=(error_item const&) = default;
    error_item& operator=(error_item&&) = default;

    error_item(hkc_error code, char const* first = nullptr, char const* last = nullptr, std::string message = std::string{}) :
        _first(first), _last(last), _code(code), _message(std::move(message))
    {
    }

    [[nodiscard]] constexpr friend bool operator==(error_item const& lhs, error_item const& rhs) noexcept
    {
        return lhs._first == rhs._first and lhs._last == rhs._last and lhs._code == rhs._code;
    }
    
    [[nodiscard]] constexpr friend auto operator<=>(error_item const& lhs, error_item const& rhs) noexcept
    {
        if (auto r = lhs._first <=> rhs._first; r != std::strong_ordering::equal) {
            return r;
        } else if (auto r = lhs._last <=> rhs._last; r != std::strong_ordering::equal) {
            return r;
        } else {
            return lhs._code <=> rhs._code;
        }
    }

    [[nodiscard]] constexpr char const* first() const noexcept
    {
        return _first;
    }

    [[nodiscard]] constexpr char const* last() const noexcept
    {
        return _last;
    }

    [[nodiscard]] constexpr hkc_error code() const noexcept
    {
        return _code;
    }

    [[nodiscard]] constexpr std::string_view message() const noexcept
    {
        return _message;
    }

    void print(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const;

    /** Create a string to print to the console for the error.
     * 
     * @param lines The source's line table.
     * @param text The source text.
     * @param path The source path, used when no origin path is specified.
     * @return A string to be send to the console.
     */
    [[nodiscard]] std::string to_string(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const;

private:
    char const* _first = {};
    char const* _last = {};
    hkc_error _code = {};
    std::string _message = {};
};

} // namespace hk
