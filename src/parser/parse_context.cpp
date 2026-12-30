#include "parse_context.hpp"
#include "tokenizer/unescape_string_literal.hpp"
#include <charconv>
#include <limits>
#include <stdexcept>

namespace hk {

bool parse_context::check_statement_tokens(token_iterator it)
{
    for (; *it != '\0' and *it != ';'; ++it) {
        using enum hk::token::kind_type;
        auto const message = [&] -> std::string_view {
            switch (it->kind()) {
            case unexpected_character_error: return "unexpected character";
            case eof_in_utf8_sequence_error: return "incomplete UTF-8 sequence";
            case utf8_sequence_error: return "invalid UTF-8 sequence";
            case mismatched_closing_paren_error: return "mismatched parenthesis";
            case mismatched_closing_bracket_error: return "mismatched bracket";
            case mismatched_closing_brace_error: return "mismatched brace";
            case line_directive_missing_line_number_error: return "invalid line number";
            case line_directive_missing_line_feed_error: return "missing line feed in directive";
            case line_directive_missing_file_name_error: return "missing file name in directive";
            case line_directive_invalid_file_name_error: return "invalid escape sequence in file name";
            case double_quoted_string_eof_error:
            case single_quoted_string_eof_error:
            case backtick_quoted_string_eof_error: return "unterminated string";
            case block_comment_eof_error:
            case doc_comment_eof_error: return "unterminated comment";
            default: return {};
            }
        }();
        if (not message.empty()) {
            error(begin(*it), end(*it), std::string{message},
                "Check the highlighted text for invalid characters, delimiters, or incomplete syntax.");
            return false;
        }
    }
    return true;
}

parse_failure_t parse_context::error(char const* first, char const* last, std::string message,
    std::string explanation, std::string debug_information)
{
    _has_errors = true;
    _errors.add(_lines, _text, _path, error_item{first, last, {},
        std::move(message), std::move(explanation), std::move(debug_information)}, print_diagnostics);
    return parse_failure;
}

bool parse_context::warning(char const* first, char const* last, std::string warning_keyword, std::string message,
    std::string explanation, std::string debug_information)
{
    if (warning_keyword.empty()) {
        throw std::invalid_argument{"Warning keyword must not be empty."};
    }
    auto const it = _warnings.find(warning_keyword);
    auto const action = it == _warnings.end() ? warning_action::warn : it->second;
    if (action == warning_action::ignore) {
        return false;
    }
    if (action == warning_action::error) {
        error(first, last, std::move(message), std::move(explanation), std::move(debug_information));
        return true;
    }
    _errors.add(_lines, _text, _path, error_item{first, last, std::move(warning_keyword),
        std::move(message), std::move(explanation), std::move(debug_information)}, print_diagnostics);
    return false;
}

std::expected<std::string, utf8_security_error> parse_context::identifier_value(hk::token const& t) const
{
    auto normalized = normalize_utf8_string(std::string{spelling(t)});
    if (not normalized) {
        return std::unexpected{utf8_security_error::unknown_error};
    }
    if (auto result = security_check_utf8_string(*normalized); not result) {
        return std::unexpected{result.error()};
    }
    return std::move(*normalized);
}

parse_result<std::string> parse_context::string_value(hk::token const& t)
{
    auto const literal = t.unquoted_string_view(_text);
    auto result = unescape_string_literal(literal);
    if (not result) {
        auto const first = literal.data() + result.error().offset;
        return error(first, first + result.error().size, "Invalid string literal.",
            std::format("{}; check the escape sequence in the string literal.", result.error().message));
    }
    return std::move(*result);
}

parse_result<long long> parse_context::integer_value(hk::token const& t)
{
    auto s = spelling(t);
    auto negative = false;
    if (not s.empty() and (s.front() == '+' or s.front() == '-')) {
        negative = s.front() == '-';
        s.remove_prefix(1);
    }
    auto base = 10; // NOLINT(readability-magic-numbers)
    if (s.size() >= 2 and s[0] == '0') {
        switch (s[1]) {
        case 'b': case 'B': base = 2; break; // NOLINT(readability-magic-numbers)
        case 'o': case 'O': base = 8; break; // NOLINT(readability-magic-numbers)
        case 'd': case 'D': base = 10; break; // NOLINT(readability-magic-numbers)
        case 'x': case 'X': base = 16; break; // NOLINT(readability-magic-numbers)
        default: break;
        }
        if (s[1] == 'b' or s[1] == 'B' or s[1] == 'o' or s[1] == 'O' or
            s[1] == 'd' or s[1] == 'D' or s[1] == 'x' or s[1] == 'X') {
            s.remove_prefix(2);
        }
    }
    auto digits = std::string{};
    for (auto c : s) {
        if (c != '\'') {
            digits += c;
        }
    }
    auto magnitude = 0ull;
    auto const result = std::from_chars(digits.data(), digits.data() + digits.size(), magnitude, base);
    auto const max = static_cast<unsigned long long>(std::numeric_limits<long long>::max());
    if (digits.empty() or result.ec != std::errc{} or result.ptr != digits.data() + digits.size() or
        magnitude > max + static_cast<unsigned long long>(negative)) {
        return error(begin(t), end(t), "Invalid integer literal.",
            "Use valid digits for the base and a value within the signed integer range.");
    }
    if (negative and magnitude == max + 1) {
        return std::numeric_limits<long long>::min();
    }
    return negative ? -static_cast<long long>(magnitude) : static_cast<long long>(magnitude);
}

parse_result<semantic_version> parse_context::parse_version(token_iterator& it)
{
    if (*it != hk::token::kind_type::integer and *it != hk::token::kind_type::floating_point and
        *it != hk::token::kind_type::version) {
        return {};
    }
    auto const start = it->offset();
    auto pos = start;
    auto version = semantic_version{};
    auto overflow = false;
    auto component = [&](size_t& value, bool wildcard) {
        if (wildcard and pos < _text.size() and _text[pos] == '*') {
            value = std::numeric_limits<size_t>::max();
            ++pos;
            return true;
        }
        auto const first = pos;
        while (pos < _text.size() and _text[pos] >= '0' and _text[pos] <= '9') {
            ++pos;
        }
        if (pos == first) {
            return false;
        }
        auto const result = std::from_chars(_text.data() + first, _text.data() + pos, value);
        overflow |= result.ec == std::errc::result_out_of_range or value == std::numeric_limits<size_t>::max();
        return true;
    };
    if (not component(version.major, false) or pos == _text.size() or _text[pos++] != '.' or
        not component(version.minor, true) or pos == _text.size() or _text[pos++] != '.' or
        not component(version.patch, true)) {
        return {};
    }
    auto next = it;
    while (next->offset() < pos and *next != '\0') {
        if (next->end_offset() > pos) {
            return {};
        }
        ++next;
    }
    if (overflow) {
        return error(_text.data() + start, _text.data() + pos, "Version component is out of range.",
            "Use smaller numeric components in the version.");
    }
    it = next;
    return version;
}

}
