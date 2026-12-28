
#pragma once

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

namespace hk {

struct unescape_error {
    /** Offset of the backslash of the invalid escape sequence. */
    size_t offset;

    /** Number of bytes of the invalid escape sequence. */
    size_t size;

    /** A description of what is wrong with the escape sequence. */
    std::string_view message;
};

/** Replace the escape sequences in the contents of a string literal.
 *
 * Supported escape sequences:
 *  - `\0`, `\a`, `\b`, `\f`, `\n`, `\r`, `\t`, `\v` - Control characters.
 *  - `\\` - Backslash.
 *  - `\'`, `\"` and `` \` `` - Quotes.
 *  - `\xH` or `\xHH` - A single UTF-8 code-unit in hexadecimal.
 *  - `\u{n...}` - A Unicode code-point in hexadecimal.
 *  - `\N{name}` - A Unicode code-point by its Unicode name or name alias.
 *
 * @note The result is not checked for being valid UTF-8.
 * @param s The string literal without the surrounding quotes.
 * @return The unescaped string.
 * @retval unescape_error The first escape sequence which is unknown, malformed
 *         or does not denote a valid code-unit or code-point.
 */
[[nodiscard]] std::expected<std::string, unescape_error> unescape_string_literal(std::string_view s);

}
