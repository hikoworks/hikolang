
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

        /** A documentation comment.
         *
         * A documentation comment is a sequence of characters that starts with
         * slash-star-star and continues until star-slash. And it can only
         * appear before a definition.
         */
        doc_comment,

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

        /** An end-of-file error token.
         *
         * The end-of-file error token is used to indicate an unexpected end of input.
         */
        unexpected_eof_error = 200,

        /** An error token.
         */
        error,
    };

private:
    uint32_t _kind : 8;
    uint32_t _size : 24;
    uint32_t _offset : 32;

public:
    constexpr token() : _kind(static_cast<uint32_t>(kind_type::nil)), _size(0), _offset(0) {}

    constexpr token(kind_type kind, uint32_t size, uint32_t offset) :
        _kind(static_cast<uint32_t>(kind)),
        _size(size),
        _offset(offset) {}

    [[nodiscard]] constexpr kind_type kind() const
    {
        return static_cast<kind_type>(_kind);
    }

    constexpr void set_kind(kind_type kind)
    {
        _kind = static_cast<uint32_t>(kind);
    }

    [[nodiscard]] constexpr bool operator==(kind_type kind) const
    {
        return _kind == static_cast<uint32_t>(kind);
    }
    
    [[nodiscard]] constexpr uint32_t size() const
    {
        return _size;
    }

    constexpr void set_size(uint32_t size)
    {
        _size = size;
    }

    [[nodiscard]] constexpr uint32_t offset() const
    {
        return _offset;
    }

    constexpr void set_offset(uint32_t offset)
    {
        _offset = offset;
    }
};

static_assert(sizeof(token) == 8, "Unexpected token size");

}
