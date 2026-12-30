
#include "unescape_string_literal.hpp"
#include "utility/unicode.hpp"
#include <charconv>
#include <cstdint>

namespace hk {

[[nodiscard]] std::expected<std::string, unescape_error> unescape_string_literal(std::string_view s)
{
    auto result = std::string{};
    result.reserve(s.size());

    for (auto i = 0uz; i < s.size(); ++i) {
        if (s[i] != '\\') {
            result += s[i];
            continue;
        }

        if (i + 1 == s.size()) {
            return std::unexpected{unescape_error{i, 1, "incomplete escape sequence"}};
        }

        switch (auto const c = s[++i]) {
        case '\'': result += c; break;
        case '"': result += c; break;
        case '`': result += c; break;
        case '\\': result += c; break;
        case '0': result += '\0'; break;
        case 'a': result += '\a'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        case 'v': result += '\v'; break;
        case 'x': {
            auto const digits = s.substr(i + 1, 2);
            auto code_unit = 0u;
            auto const [ptr, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), code_unit, 16);
            if (ec != std::errc{}) {
                return std::unexpected{unescape_error{i - 1, 2, "expected a hexadecimal digit after '\\x'"}};
            }
            result += static_cast<char>(code_unit);
            i += ptr - digits.data();
        } break;
        case 'u':
        case 'N': {
            auto const first = i - 1;
            if (i + 1 == s.size() or s[i + 1] != '{') {
                return std::unexpected{unescape_error{first, 2, "expected '{' after '\\u' or '\\N'"}};
            }
            auto const close = s.find('}', i + 2);
            if (close == std::string_view::npos) {
                return std::unexpected{unescape_error{first, s.size() - first, "missing '}' in escape sequence"}};
            }

            auto const argument = s.substr(i + 2, close - i - 2);
            auto const size = close + 1 - first;
            auto code_point = char32_t{};
            if (c == 'u') {
                auto value = uint32_t{};
                auto const a_first = argument.data();
                auto const a_last = a_first + argument.size();
                auto const [ptr, ec] = std::from_chars(a_first, a_last, value, 16);
                if (ec != std::errc{} or ptr != a_last) {
                    return std::unexpected{unescape_error{first, size, "invalid hexadecimal code-point"}};
                }
                code_point = value;
            } else {
                auto const named = unicode_name_to_code_point(std::string{argument});
                if (not named) {
                    return std::unexpected{unescape_error{first, size, "unknown unicode name"}};
                }
                code_point = *named;
            }

            auto const sequence = encode_utf8_code_point(code_point);
            if (not sequence) {
                return std::unexpected{unescape_error{first, size, "code-point is a surrogate or out of range"}};
            }
            sequence.append_to(result);
            i = close;
        } break;
        default: {
            // Include the whole UTF-8 code-point in the location of the error.
            auto size = 2uz;
            while (i - 1 + size < s.size() and (static_cast<unsigned char>(s[i - 1 + size]) & 0xc0u) == 0x80) {
                ++size;
            }
            return std::unexpected{unescape_error{i - 1, size, "unknown escape sequence"}};
        }
        }
    }

    return result;
}

}
