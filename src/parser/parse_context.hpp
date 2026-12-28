
#pragma once

#include "error/error_list.hpp"
#include "token_iterator.hpp"
#include "utility/semantic_version.hpp"
#include "utility/unicode.hpp"
#include "ast/documentation_node.hpp"
#include "ast/attribute_node.hpp"
#include <filesystem>
#include <cassert>

namespace hk {

class parse_context {
public:
    parse_context(std::string_view text, std::filesystem::path path, hk::line_table const& lines, error_list& errors) :
        _text(text), _path(std::move(path)), _lines(lines), _errors(errors) {}

    error_list& errors()
    {
        return _errors;
    }

    hk::line_table const& lines() const
    {
        return _lines;
    }

    [[nodiscard]] std::string_view text() const { return _text; }
    [[nodiscard]] char const* begin(hk::token const& t) const { return _text.data() + t.offset(); }
    [[nodiscard]] char const* end(hk::token const& t) const { return _text.data() + t.end_offset(); }
    [[nodiscard]] std::string_view spelling(hk::token const& t) const { return t.string_view(_text); }
    [[nodiscard]] bool matches(hk::token const& t, std::string_view s) const
    {
        return (t == hk::token::kind_type::identifier or t == hk::token::kind_type::op) and spelling(t) == s;
    }

    [[nodiscard]] std::expected<std::string, utf8_security_error> identifier_value(hk::token const& t) const;
    [[nodiscard]] std::expected<std::string, hkc_error> string_value(hk::token const& t);
    [[nodiscard]] std::expected<long long, hkc_error> integer_value(hk::token const& t);
    [[nodiscard]] std::expected<semantic_version, hkc_error> parse_version(token_iterator& it);

    std::unexpected<hkc_error> add(char const* first, char const* last, hkc_error error, std::string message = std::string{})
    {
        auto const [it, _] = errors().add(lines(), _text, _path, first, last, error, std::move(message));
        return std::unexpected{it->code()};
    }

    std::unexpected<hkc_error> add(char const* first, hkc_error error, std::string message = std::string{})
    {
        auto const [it, _] = errors().add(lines(), _text, _path, first, nullptr, error, std::move(message));
        return std::unexpected{it->code()};
    }

    /** Add an error to the list.
     *
     *  @tparam ErrorCode The error being raised, including the format string.
     *  @param first The first file location where the error occurred.
     *  @param last The last file location where the error occurred.
     *  @param args The arguments to format the error message.
     *  @return A unexpected error containing the error code.
     */
    template<typename... Args>
    std::unexpected<hkc_error> add(char const* first, char const* last, hkc_error error, std::format_string<Args...> fmt, Args&&... args)
    {
        return add(first, last, error, std::format(std::move(fmt), std::forward<Args>(args)...));
    }

    /** Add an error to the list.
     *
     *  @tparam ErrorCode The error being raised, including the format string.
     *  @param first The first file location where the error occurred.
     *  @param args The arguments to format the error message.
     *  @return A unexpected error containing the error code.
     */
    template<typename... Args>
    std::unexpected<hkc_error> add(char const* first, hkc_error error, std::format_string<Args...> fmt, Args&&... args)
    {
        return add(first, nullptr, error, std::format(std::move(fmt), std::forward<Args>(args)...));
    }

    /** Add an error to the list.
     *
     *  @tparam ErrorCode The error being raised, including the format string.
     *  @param args The arguments to format the error message.
     *  @return A unexpected error containing the error code.
     */
    template<typename... Args>
    std::unexpected<hkc_error> add(hkc_error error, std::format_string<Args...> fmt, Args&&... args)
    {
        return add(nullptr, nullptr, error, std::format(std::move(fmt), std::forward<Args>(args)...));
    }

private:
    std::unique_ptr<ast::documentation_node> _documentation;
    std::vector<std::unique_ptr<ast::attribute_node>> _attributes;
    std::string_view _text;
    std::filesystem::path _path;
    hk::line_table const& _lines;
    error_list& _errors;
};


}

