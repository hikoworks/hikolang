
#pragma once

#include <cstdint>
#include <vector>
#include <string_view>
#include <string>
#include <charconv>
#include <expected>
#include <exception>
#include <cstddef>
#include <climits>
#include <cassert>

namespace hk {

class token {
public:
    enum class kind_type : uint8_t {
        /** Nil token
         *
         * This is used for default initialization.
         *
         * Internal to the tokenizer, nil is used as the representation of a
         * simple token which value will be replaced based on the character
         * encountered.
         */
        nil = 0,

        /** A deleted token.
         *
         * This token is used internally to mark tokens that should be ignored or removed.
         */
        deleted = 127,

        /** An error token.
         */
        unexpected_character_error,

        /** An end-of-file in UTF-8 sequence error token.
         *
         * The end-of-file in UTF-8 sequence error token is used to indicate an unexpected end of input while parsing a UTF-8 sequence.
         */
        eof_in_utf8_sequence_error,

        /** An unexpected UTF-8 sequence error token.
         *
         * The unexpected UTF-8 sequence error token is used to indicate an invalid UTF-8 sequence.
         */
        utf8_sequence_error,

        /** A mismatched closing parenthesis error.
         *
         * This token is produced when a closing parenthesis ')' is encountered
         * without a corresponding opening parenthesis '('.
         */
        mismatched_closing_paren_error,

        /** A mismatched closing bracket error.
         *
         * This token is produced when a closing bracket ']' is encountered
         * without a corresponding opening bracket '['.
         */
        mismatched_closing_bracket_error,

        /** A mismatched closing brace error.
         *
         * This token is produced when a closing brace '}' is encountered
         * without a corresponding opening brace '{'.
         */
        mismatched_closing_brace_error,

        /** A line directive missing line number error.
         *
         * This token is produced when a line directive is encountered without a line number.
         */
        line_directive_missing_line_number_error,

        /** A line directive missing line feed error.
         *
         * This token is produced when a line directive is encountered without a line feed at the end.
         */
        line_directive_missing_line_feed_error,

        /** A line directive missing file name error.
         *
         * This token is produced when a line directive is encountered without a file name.
         */
        line_directive_missing_file_name_error,

        /** A line directive invalid file name error.
         *
         * This token is produced when the file name of a line directive contains
         * an invalid escape sequence. It spans the escape sequence.
         */
        line_directive_invalid_file_name_error,

        /** An identifier.
         *
         * An identifier is a sequence of characters that can be used to name
         * variables, functions, types, etc. It starts with a letter,
         * underscore, or dollar sign. It contains letters, digits, underscores,
         * or dollar signs.
         *
         * For Unicode processing, identifiers start when the highest bit of the
         * first byte is set. Any byte with the highest bit set is considered
         * part of the identifier.
         *
         * The parser is expected to make sure the UTF-8 sequence is valid and
         * will need to normalize the identifier to a canonical form before
         * using it for any purpose.
         *
         * Keywords are also considered identifiers, but they are not
         * distinguished at the tokenization stage.
         */
        identifier,

        /** A string literal.
         *
         * A string literal is a sequence of bytes enclosed in double quotes.
         *
         * The string literal may contain escape sequences. Escape sequence
         * suppresses only the first character of the sequence, and the rest of
         * the sequence is treated as normal characters.
         *
         * The parser is expected to make sure the UTF-8 sequence is valid
         * before using it for any purpose. Also the parser is expected to
         * process the escape sequences and convert them to the corresponding
         * characters.
         *
         * The offset + length of the token includes the opening and closing
         * double quotes.
         */
        double_quoted_string,

        /** An unterminated double-quoted string error.
         *
         * This token is produced when the tokenizer encounters the end of the input
         * while inside a double-quoted string.
         */
        double_quoted_string_eof_error,

        /** A character literal.
         *
         * A character literal is a sequence of bytes enclosed in single quotes.
         *
         * The character literal may contain escape sequences. Escape sequence
         * suppresses only the first character of the sequence, and the rest of
         * the sequence is treated as normal characters.
         *
         * The parser is expected to make sure the UTF-8 sequence is valid
         * before using it for any purpose. Also the parser is expected to
         * process the escape sequences and convert them to the corresponding
         * characters.
         *
         * The offset + length of the token includes the opening and closing
         * single quotes.
         */
        single_quoted_string,

        /** An unterminated single-quoted string error.
         *
         * This token is produced when the tokenizer encounters the end of the input
         * while inside a single-quoted string.
         */
        single_quoted_string_eof_error,

        /** A eval literal.
         *
         * A eval literal is a sequence of bytes enclosed in backticks.
         *
         * The eval literal may contain escape sequences. Escape sequence
         * suppresses only the first character of the sequence, and the rest of
         * the sequence is treated as normal characters.
         *
         * The parser is expected to make sure the UTF-8 sequence is valid
         * before using it for any purpose. Also the parser is expected to
         * process the escape sequences and convert them to the corresponding
         * characters.
         *
         * The offset + length of the token includes the opening and closing
         * backticks.
         */
        backtick_quoted_string,

        /** An unterminated backtick-quoted string error.
         *
         * This token is produced when the tokenizer encounters the end of the input
         * while inside a backtick-quoted string.
         */
        backtick_quoted_string_eof_error,

        /** An integer literal.
         *
         * An integer literal is a sequence of digits that represents an integer
         * value. Of the following formats:
         *  - `[+-]?[0-9][0-9']*` (decimal)
         *  - `[+-]?0[xX][0-9a-fA-F][0-9a-fA-F']*` (hexadecimal)
         *  - `[+-]?0[oO][0-7][0-7']*` (octal)
         *  - `[+-]?0[bB][01][01']*` (binary)
         */
        integer,

        /** A superscript integer literal.
         *
         * A superscript integer literal is a sequence of UTF-8 characters that represent an integer value in superscript form.
         *
         * The parser is expected to convert the superscript characters to their corresponding integer values.
         */
        superscript_integer,

        /** A floating-point literal.
         *
         * A floating-point literal is a sequence of digits that represents a
         * floating-point value. Of the following formats:
         *  - `[+-]?([0-9][0-9']*)?\.[0-9][0-9']*([eE][+-]?[0-9][0-9']*)?` (decimal)
         *  - `[+-]?[0-9][0-9']*[eE][+-]?[0-9][0-9']*` (decimal)
         *  - `[+-]?0[xX][0-9a-fA-F][0-9a-fA-F']*\.[0-9a-fA-F][0-9a-fA-F']*([pP][+-]?[0-9][0-9']*)?` (hexadecimal)
         *
         */
        floating_point,

        /** A version number literal.
         *
         * A version number literal has the format
         * `[+-]?[0-9][0-9']*\.([0-9]+|\*)\.([0-9]+|\*)` (decimal), for
         * example `1.2.3`, `1.2.*` or `1.*.*`.
         */
        version,

        /** An unterminated block comment error.
         *
         * This token is produced when the tokenizer encounters the end of the input
         * while inside a block comment.
         */
        block_comment_eof_error,

        /** A documentation comment.
         *
         * A documentation comment is a sequence of characters that starts with
         * slash-star-star and continues until star-slash. And it can only
         * appear before a definition.
         */
        doc_comment,

        /** An unterminated doc-comment error.
         *
         * This token is produced when the tokenizer encounters the end of the input
         * while inside a documentation comment.
         */
        doc_comment_eof_error,

        /** An operator.
         *
         * Operators is the largest sequence of characters from the following
         * set:
         *
         * ```text
         * + - * / % ^ & | ~ ! = < > ? : . @ #
         * ```
         *
         * Limiting the operators to ASCII characters makes it possible to
         * tokenize based on the byte values.
         */
        op,

        /** A directive.
         *
         * A directive is a sequence of characters that starts with `#` and
         * continues until the end of the line.
         */
        directive,
    };

public:
    constexpr token() = default;

    constexpr token(kind_type kind, size_t size, size_t offset) :
        _kind_size(static_cast<size_t>(kind) << kind_shift | size),
        _offset(offset)
    {
        if (size > 0x00ffffff'ffffffff) {
            std::terminate();
        }
    }

    constexpr token(char c, size_t size, size_t offset) : token(static_cast<kind_type>(c), size, offset) {}

    [[nodiscard]] constexpr char kind_char() const
    {
        return static_cast<char>(static_cast<uint8_t>(_kind_size >> kind_shift));
    }

    [[nodiscard]] constexpr kind_type kind() const
    {
        return static_cast<kind_type>(static_cast<uint8_t>(kind_char()));
    }

    constexpr void set_kind(char c)
    {
        auto const c8 = static_cast<unsigned char>(c);
        auto const cz = static_cast<size_t>(c8);

        _kind_size = (_kind_size & size_mask) | (cz << kind_shift);
    }

    constexpr void set_kind(kind_type kind)
    {
        auto const kind8 = std::to_underlying(kind);
        auto const kindc = static_cast<char>(kind8);
        set_kind(kindc);
    }

    [[nodiscard]] constexpr size_t size() const
    {
        return _kind_size & size_mask;
    }

    constexpr void set_size(size_t size)
    {
        if (size > 0x00ffffff'ffffffff) {
            std::terminate();
        }

        _kind_size = (_kind_size & kind_mask) | size;
    }

    [[nodiscard]] constexpr size_t offset() const
    {
        return _offset;
    }

    [[nodiscard]] constexpr size_t end_offset() const
    {
        return _offset + size();
    }

    constexpr void set_offset(size_t offset)
    {
        _offset = offset;
    }

    [[nodiscard]] constexpr std::string_view string_view(std::string_view s) const
    {
        return s.substr(offset(), size());
    }

    [[nodiscard]] constexpr std::string_view unquoted_string_view(std::string_view s) const
    {
        auto sv = string_view(s);

        assert(sv.size() >= 2);
        assert(sv.front() == '"' or sv.front() == '\'' or sv.front() == '`');
        assert(sv.back() == '"' or sv.back() == '\'' or sv.back() == '`');

        sv.remove_prefix(1);
        sv.remove_suffix(1);
        return sv;
    }

    [[nodiscard]] constexpr std::expected<unsigned long long, std::errc> to_ull(std::string_view s) const
    {
        s = string_view(s);
        unsigned long long r = 0;
        auto const fc_result = std::from_chars(s.data(), s.data() + s.size(), r);

        if (fc_result.ec != std::errc{} or fc_result.ptr != s.data() + s.size()) {
            return std::unexpected(fc_result.ec == std::errc{} ? std::errc::invalid_argument : fc_result.ec);
        }
        return r;
    }

    [[nodiscard]] constexpr bool operator==(kind_type rhs) const
    {
        return kind() == rhs;
    }

    /** Compare the token kind with a character.
     *
     * @param c The character to compare with.
     * @return True if the token kind matches the character, false otherwise.
     */
    [[nodiscard]] constexpr bool operator==(char c) const
    {
        return kind_char() == c;
    }

    /** Check if the token matches a given identifier.
     *
     * @param s The string containing the token.
     * @param id The identifier to compare with.
     * @return True if the token matches the identifier, false otherwise.
     */
    [[nodiscard]] constexpr bool is_id(std::string_view s, std::string_view id) const
    {
        return kind() == kind_type::identifier and string_view(s) == id;
    }

private:
    size_t _kind_size = 0;
    size_t _offset = 0;

    constexpr static size_t kind_shift = sizeof(_offset) * (CHAR_BIT - 1);
    constexpr static size_t size_mask = (1uz << kind_shift) - 1;
    constexpr static size_t kind_mask = ~size_mask;
};

static_assert(sizeof(token) == 16, "Unexpected token size");

}
