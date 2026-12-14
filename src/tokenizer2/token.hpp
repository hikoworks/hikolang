
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string_view>

namespace hk2 {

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
        identifier = 128,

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

    constexpr token(kind_type kind, uint32_t size, uint32_t offset) : _v(0)
    {
        assert(size <= 0x00FFFFFF);
        [[assume(size <= 0x00FFFFFF)]];

        _v = static_cast<uint8_t>(kind);
        _v <<= 24;
        _v |= size;
        _v <<= 32;
        _v |= offset;
    }

    [[nodiscard]] constexpr kind_type kind() const
    {
        return static_cast<kind_type>(static_cast<uint8_t>(_v >> kind_shift));
    }

    constexpr void set_kind(kind_type kind)
    {
        _v = (_v & ~kind_mask) | (static_cast<uint64_t>(kind) << kind_shift);
    }

    [[nodiscard]] constexpr uint32_t size() const
    {
        return static_cast<uint32_t>((_v >> size_shift) & 0x00FFFFFF);
    }

    constexpr void set_size(uint32_t size)
    {
        _v = (_v & ~size_mask) | (static_cast<uint64_t>(size) << size_shift);
    }

    [[nodiscard]] constexpr uint32_t offset() const
    {
        return static_cast<uint32_t>(_v & offset_mask);
    }

    constexpr void set_offset(uint32_t offset)
    {
        _v = (_v & ~offset_mask) | offset;
    }

    [[nodiscard]] constexpr bool operator==(kind_type rhs) const
    {
        return kind() == rhs;
    }

private:
    uint64_t _v = 0;

    constexpr static uint64_t kind_mask   = 0xFF000000'00000000;
    constexpr static uint64_t size_mask   = 0x00FFFFFF'00000000;
    constexpr static uint64_t offset_mask = 0x00000000'FFFFFFFF;
    constexpr static unsigned int kind_shift   = 56;
    constexpr static unsigned int size_shift   = 32;
};

static_assert(sizeof(token) == 8, "Unexpected token size");

}
