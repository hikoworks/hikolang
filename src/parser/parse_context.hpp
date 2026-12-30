
#pragma once

#include "error/error_list.hpp"
#include "parse_result.hpp"
#include "operator_table.hpp"
#include "token_iterator.hpp"
#include "utility/semantic_version.hpp"
#include "utility/unicode.hpp"
#include "ast/documentation_node.hpp"
#include "ast/attribute_node.hpp"
#include <filesystem>
#include <cassert>
#include <utility>

namespace hk {

class parse_context {
public:
    operator_table operators;
    /** Print errors and warnings to stderr as they are recorded; disabled by default. */
    bool print_diagnostics = false;

    parse_context(std::string_view text, std::filesystem::path path, hk::line_table const& lines, error_list& errors,
        warning_options warnings = {}) :
        _text(text), _path(std::move(path)), _lines(lines), _errors(errors), _warnings(std::move(warnings)) {}

    error_list& errors()
    {
        return _errors;
    }

    [[nodiscard]] hk::line_table const& lines() const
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
    [[nodiscard]] parse_result<std::string> string_value(hk::token const& t);
    [[nodiscard]] parse_result<long long> integer_value(hk::token const& t);
    [[nodiscard]] parse_result<semantic_version> parse_version(token_iterator& it);
    [[nodiscard]] bool check_statement_tokens(token_iterator it);

    parse_failure_t error(char const* first, char const* last, std::string message,
        std::string explanation, std::string debug_information = {});

    // The warning keyword must be nonempty. Returns true if promoted to an error.
    bool warning(char const* first, char const* last, std::string warning_keyword, std::string message,
        std::string explanation, std::string debug_information = {});

    [[nodiscard]] bool has_errors() const noexcept { return _has_errors; }

private:
    std::unique_ptr<ast::documentation_node> _documentation;
    std::vector<std::unique_ptr<ast::attribute_node>> _attributes;
    std::string_view _text;
    std::filesystem::path _path;
    hk::line_table const& _lines;
    error_list& _errors;
    warning_options _warnings;
    bool _has_errors = false;
};


}

