#pragma once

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

    error_item(char const* first, char const* last, std::string warning_keyword,
        std::string message, std::string explanation, std::string debug_information) :
        _first(first), _last(last), _message(std::move(message)),
        _warning_keyword(std::move(warning_keyword)), _explanation(std::move(explanation)),
        _debug_information(std::move(debug_information)) {}

    [[nodiscard]] friend auto operator<=>(error_item const& lhs, error_item const& rhs) noexcept
    {
        if (auto r = lhs._first <=> rhs._first; r != std::strong_ordering::equal) {
            return r;
        } else if (auto r = lhs._last <=> rhs._last; r != std::strong_ordering::equal) {
            return r;
        } else if (auto r = lhs._warning_keyword <=> rhs._warning_keyword; r != 0) {
            return r;
        } else if (auto r = lhs._message <=> rhs._message; r != 0) {
            return r;
        } else if (auto r = lhs._explanation <=> rhs._explanation; r != 0) {
            return r;
        } else {
            return lhs._debug_information <=> rhs._debug_information;
        }
    }

    [[nodiscard]] friend bool operator==(error_item const& lhs, error_item const& rhs) noexcept
    {
        return (lhs <=> rhs) == 0;
    }

    [[nodiscard]] constexpr char const* first() const noexcept
    {
        return _first;
    }

    [[nodiscard]] constexpr char const* last() const noexcept
    {
        return _last;
    }

    [[nodiscard]] constexpr std::string_view message() const noexcept
    {
        return _message;
    }

    [[nodiscard]] std::string_view warning_keyword() const noexcept { return _warning_keyword; }
    [[nodiscard]] std::string_view explanation() const noexcept { return _explanation; }
    [[nodiscard]] std::string_view debug_information() const noexcept { return _debug_information; }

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
    std::string _message = {};
    std::string _warning_keyword = {};
    std::string _explanation = {};
    std::string _debug_information = {};
};

} // namespace hk
