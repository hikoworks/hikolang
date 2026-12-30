
#include <span>
#include "tokenize_fsm.hpp"

namespace hk {

// Everything in this file are magic numbers.
// NOLINTBEGIN(readability-magic-numbers)

/** Initialize a state for each possible input byte.
 * 
 * @param table A span representing the 256-entry table for a single tokenize state.
 * @param next_state The next state to transition to for each input byte.
 * @param flags A string representing the flags for each input byte.
 * @param token_kind The kind of token to emit for each input byte.
 */
constexpr void fsm_any(
    std::span<tokenize_instruction, 256> table, tokenize_state next_state, char const *flags, token::kind_type token_kind = token::kind_type::nil)
{
    for (auto c = 0uz; c != 256; ++c) {
        table[c] = {next_state, flags, token_kind};
    }
}

/** Initialize a state for each possible input byte, with a simple token kind (single character).
 *
 * @param table A span representing the 256-entry table for a single tokenize state.
 * @param next_state The next state to transition to for each input byte.
 * @param flags A string representing the flags for each input byte.
 * @param simple The simple token kind to emit for each input byte.
 */
constexpr void fsm_any(
    std::span<tokenize_instruction, 256> table, tokenize_state next_state, char const *flags, char simple)
{
    return fsm_any(table, next_state, flags, static_cast<token::kind_type>(simple));
}

/** Initialize a state only allowing UTF-8 continuation bytes.
 * 
 * This state is used to handle the continuation bytes of a UTF-8 sequence.
 * It marks invalid sequences and the end of input appropriately.
 *
 * @param table A span representing the 256-entry table for a single tokenize state.
 */
constexpr void fsm_utf8_continue(std::span<tokenize_instruction, 256> table)
{
    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::eof_in_utf8_sequence_error};
    for (auto i = 0x01; i != 0x80; ++i) {
        table[i] = {tokenize_state::idle, "T", token::kind_type::utf8_sequence_error};
    }
    for (auto i = 0xc0; i != 0x100; ++i) {
        table[i] = {tokenize_state::idle, "T", token::kind_type::utf8_sequence_error};
    }
}

/** Initialize the idle state for each possible input byte.
 *
 * This state represents the idle state of the tokenize, where it waits for the next token to begin.
 * It handles whitespace and recognized token starters.
 * 
 * The idle state is not the first state, the first state is `line_start`.
 * 
 * @param table A span representing the 256-entry table for a single tokenize state.
 */
constexpr void fsm_idle(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T!", token::kind_type::unexpected_character_error);

    // In idle state, a null character indicates end of input.
    table['\0'] = {tokenize_state::idle, "!"};

    // Handle horizontal whitespace characters.
    table[' '] = {tokenize_state::idle, "+"};
    table['\t'] = {tokenize_state::idle, "+"};

    // Vertical whitespace characters indicate a new line.
    table['\f'] = {tokenize_state::line_feed, "S+"};
    table['\v'] = {tokenize_state::line_feed, "S+"};
    table['\r'] = {tokenize_state::carriage_return, "S+"};
    table['\n'] = {tokenize_state::line_feed, "S+"};

    // Handle numeric literals starting with a digit.
    table['0'] = {tokenize_state::integer_0, "S+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenize_state::integer_dec, "S+"};
    }

    // Handle operators that may be part of numbers, comments or documentation.
    table['+'] = {tokenize_state::plus_minus, "S+"};
    table['-'] = {tokenize_state::plus_minus, "S+"};
    table['/'] = {tokenize_state::slash, "S+"};

    // Handle normal operators.
    table['*'] = {tokenize_state::op, "S+"};
    table['%'] = {tokenize_state::op, "S+"};
    table['^'] = {tokenize_state::op, "S+"};
    table['&'] = {tokenize_state::op, "S+"};
    table['|'] = {tokenize_state::op, "S+"};
    table['~'] = {tokenize_state::op, "S+"};
    table['!'] = {tokenize_state::op, "S+"};
    table['='] = {tokenize_state::op, "S+"};
    table['<'] = {tokenize_state::op, "S+"};
    table['>'] = {tokenize_state::op, "S+"};
    table['?'] = {tokenize_state::op, "S+"};
    table[':'] = {tokenize_state::op, "S+"};
    table['.'] = {tokenize_state::op, "S+"};
    table['@'] = {tokenize_state::op, "S+"};
    table['#'] = {tokenize_state::op, "S+"};
    table['\\'] = {tokenize_state::op, "S+"};

    // Handle punctuation characters.
    table['('] = {tokenize_state::punctuation, "S+"};
    table[')'] = {tokenize_state::punctuation, "S+"};
    table['['] = {tokenize_state::punctuation, "S+"};
    table[']'] = {tokenize_state::punctuation, "S+"};
    table['{'] = {tokenize_state::punctuation, "S+"};
    table['}'] = {tokenize_state::punctuation, "S+"};
    table[','] = {tokenize_state::punctuation, "S+"};
    table[';'] = {tokenize_state::punctuation, "S+"};

    // Handle string literals.
    table['"'] = {tokenize_state::double_quoted_string, "S+"};
    table['`'] = {tokenize_state::backtick_quoted_string, "S+"};
    table['\''] = {tokenize_state::single_quoted_string, "S+"};

    // Handle identifier characters (letters, underscore, dollar sign, and extended ASCII).
    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenize_state::identifier, "S+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenize_state::identifier, "S+"};
    }
    table['_'] = {tokenize_state::identifier, "S+"};
    table['$'] = {tokenize_state::identifier, "S+"};

    // Handle high-bit UTF-8 characters as the start of identifiers.
    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenize_state::identifier, "S+"};
    }

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenize_state::c2, "S+"};
    table[0xe2] = {tokenize_state::e2, "S+"};
}

constexpr void fsm_line_feed(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", '\n');
}

constexpr void fsm_carriage_return(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", '\n');

    table['\n'] = {tokenize_state::line_feed, "+"};
}

constexpr void fsm_punctuation(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "KT");
}

constexpr void fsm_plus_minus(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::op);

    table['0'] = {tokenize_state::integer_0, "+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenize_state::integer_dec, "+"};
    }

    table['+'] = {tokenize_state::op, "+"};
    table['-'] = {tokenize_state::op, "+"};
    table['*'] = {tokenize_state::op, "+"};
    table['/'] = {tokenize_state::op, "+"};
    table['%'] = {tokenize_state::op, "+"};
    table['^'] = {tokenize_state::op, "+"};
    table['&'] = {tokenize_state::op, "+"};
    table['|'] = {tokenize_state::op, "+"};
    table['~'] = {tokenize_state::op, "+"};
    table['!'] = {tokenize_state::op, "+"};
    table['='] = {tokenize_state::op, "+"};
    table['<'] = {tokenize_state::op, "+"};
    table['>'] = {tokenize_state::op, "+"};
    table['?'] = {tokenize_state::op, "+"};
    table[':'] = {tokenize_state::op, "+"};
    table['.'] = {tokenize_state::op, "+"};
    table['@'] = {tokenize_state::op, "+"};
    table['#'] = {tokenize_state::op, "+"};
    table['\\'] = {tokenize_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenize_state::op, ""};
    table[0xe2] = {tokenize_state::op, ""};
}

constexpr void fsm_slash(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::op);

    table['+'] = {tokenize_state::op, "+"};
    table['-'] = {tokenize_state::op, "+"};
    table['/'] = {tokenize_state::line_comment, "+"};
    table['*'] = {tokenize_state::slash_star, "+"};
    table['%'] = {tokenize_state::op, "+"};
    table['^'] = {tokenize_state::op, "+"};
    table['&'] = {tokenize_state::op, "+"};
    table['|'] = {tokenize_state::op, "+"};
    table['~'] = {tokenize_state::op, "+"};
    table['!'] = {tokenize_state::op, "+"};
    table['='] = {tokenize_state::op, "+"};
    table['<'] = {tokenize_state::op, "+"};
    table['>'] = {tokenize_state::op, "+"};
    table['?'] = {tokenize_state::op, "+"};
    table[':'] = {tokenize_state::op, "+"};
    table['.'] = {tokenize_state::op, "+"};
    table['@'] = {tokenize_state::op, "+"};
    table['#'] = {tokenize_state::op, "+"};
    table['\\'] = {tokenize_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenize_state::op, ""};
    table[0xe2] = {tokenize_state::op, ""};
}

constexpr void fsm_line_comment(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::line_comment, "+");

    table['\0'] = {tokenize_state::idle, ""};
    table['\f'] = {tokenize_state::idle, ""};
    table['\n'] = {tokenize_state::idle, ""};
    table['\r'] = {tokenize_state::idle, ""};
}

constexpr void fsm_slash_star(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::block_comment, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['*'] = {tokenize_state::doc_comment, "+"};
}


constexpr void fsm_block_comment(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::block_comment, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['*'] = {tokenize_state::block_comment_star, "+"};
}

constexpr void fsm_block_comment_star(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::block_comment, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['/'] = {tokenize_state::idle, "+"};
}

constexpr void fsm_doc_comment(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::doc_comment, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::doc_comment_eof_error};
    table['*'] = {tokenize_state::doc_comment_star, "+"};
}

constexpr void fsm_doc_comment_star(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::doc_comment, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::doc_comment_eof_error};
    table['/'] = {tokenize_state::doc_comment_end, "+"};
}

constexpr void fsm_doc_comment_end(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::doc_comment);
}

constexpr void fsm_c2(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::identifier, "+");
    fsm_utf8_continue(table);

    table[0xa1] = {tokenize_state::op, "+"}; // BROKEN BAR
    table[0xac] = {tokenize_state::op, "+"}; // NOT SIGN
    table[0xb1] = {tokenize_state::op, "+"}; // PLUS-MINUS SIGN
    table[0xb2] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT TWO
    table[0xb3] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT THREE
    table[0xb7] = {tokenize_state::op, "+"}; // MIDDLE DOT
    table[0xb9] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT ONE
    table[0xbf] = {tokenize_state::op, "+"}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenize_state::op, "+"}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenize_state::op, "+"}; // DIVISION SIGN
}

constexpr void fsm_e2(std::span<tokenize_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    fsm_any(table, tokenize_state::e2_id, "+");
    fsm_utf8_continue(table);

    // Superscript digits
    table[0x81] = {tokenize_state::e2_81, "+"};

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenize_state::e2_op, "+"};
    }
}

constexpr void fsm_e2_81(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::identifier, "+");
    fsm_utf8_continue(table);

    // Superscript digits
    table[0xb0] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT ZERO
    table[0xb4] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT FOUR
    table[0xb5] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT FIVE
    table[0xb6] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT SIX
    table[0xb7] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT SEVEN
    table[0xb8] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT EIGHT
    table[0xb9] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT NINE
    table[0xba] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT PLUS
    table[0xbb] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT MINUS
}

constexpr void fsm_e2_op(std::span<tokenize_instruction, 256> table)
{
    // The Unicode Pages selected by the previous two bytes can only form operators.
    fsm_any(table, tokenize_state::op, "+");
    fsm_utf8_continue(table);
}

constexpr void fsm_e2_id(std::span<tokenize_instruction, 256> table)
{
    // The Unicode Pages selected by the previous two bytes can only form operators.
    fsm_any(table, tokenize_state::identifier, "+");
    fsm_utf8_continue(table);
}

constexpr void fsm_op(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::op);

    table['+'] = {tokenize_state::op, "+"};
    table['-'] = {tokenize_state::op, "+"};
    table['*'] = {tokenize_state::op, "+"};
    table['/'] = {tokenize_state::op, "+"};
    table['%'] = {tokenize_state::op, "+"};
    table['^'] = {tokenize_state::op, "+"};
    table['&'] = {tokenize_state::op, "+"};
    table['|'] = {tokenize_state::op, "+"};
    table['~'] = {tokenize_state::op, "+"};
    table['!'] = {tokenize_state::op, "+"};
    table['='] = {tokenize_state::op, "+"};
    table['<'] = {tokenize_state::op, "+"};
    table['>'] = {tokenize_state::op, "+"};
    table['?'] = {tokenize_state::op, "+"};
    table[':'] = {tokenize_state::op, "+"};
    table['.'] = {tokenize_state::op, "+"};
    table['@'] = {tokenize_state::op, "+"};
    table['#'] = {tokenize_state::op, "+"};
    table['\\'] = {tokenize_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenize_state::op_c2, "+"};
    table[0xe2] = {tokenize_state::op_e2, "+"};
}

constexpr void fsm_op_c2(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::op);
    fsm_utf8_continue(table);

    table[0xa1] = {tokenize_state::op, "+"}; // BROKEN BAR
    table[0xac] = {tokenize_state::op, "+"}; // NOT SIGN
    table[0xb1] = {tokenize_state::op, "+"}; // PLUS-MINUS SIGN
    table[0xb7] = {tokenize_state::op, "+"}; // MIDDLE DOT
    table[0xbf] = {tokenize_state::op, "+"}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenize_state::op, "+"}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenize_state::op, "+"}; // DIVISION SIGN
}

constexpr void fsm_op_e2(std::span<tokenize_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::op);
    fsm_utf8_continue(table);

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenize_state::e2_op, "+"};
    }
}

constexpr void fsm_integer_0(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::integer_dec, "+"};
    }
    table['\''] = {tokenize_state::integer_dec, "+"};
    table['d'] = {tokenize_state::integer_dec, "+"};
    table['D'] = {tokenize_state::integer_dec, "+"};
    table['x'] = {tokenize_state::integer_hex, "+"};
    table['X'] = {tokenize_state::integer_hex, "+"};
    table['o'] = {tokenize_state::integer_oct, "+"};
    table['O'] = {tokenize_state::integer_oct, "+"};
    table['b'] = {tokenize_state::integer_bin, "+"};
    table['B'] = {tokenize_state::integer_bin, "+"};
    table['.'] = {tokenize_state::floating_point_dot, "+"};
    table['e'] = {tokenize_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenize_state::floating_point_exp_dec, "+"};
}

constexpr void fsm_integer_hex(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::integer_hex, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenize_state::integer_hex, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenize_state::integer_hex, "+"};
    }
    table['\''] = {tokenize_state::integer_hex, "+"};
    table['.'] = {tokenize_state::floating_point_hex, "+"};
    table['p'] = {tokenize_state::floating_point_exp_hex, "+"};
    table['P'] = {tokenize_state::floating_point_exp_hex, "+"};
}

constexpr void fsm_integer_dec(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::integer_dec, "+"};
    }
    table['\''] = {tokenize_state::integer_dec, "+"};
    table['.'] = {tokenize_state::floating_point_dot, "+"};
    table['e'] = {tokenize_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenize_state::floating_point_exp_dec, "+"};
}

constexpr void fsm_integer_oct(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '7'; ++c) {
        table[c] = {tokenize_state::integer_oct, "+"};
    }
    table['\''] = {tokenize_state::integer_oct, "+"};
}

constexpr void fsm_integer_bin(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::integer);

    table['0'] = {tokenize_state::integer_bin, "+"};
    table['1'] = {tokenize_state::integer_bin, "+"};
    table['\''] = {tokenize_state::integer_bin, "+"};
}

constexpr void fsm_superscript_integer(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::superscript_integer);

    table[0xc2] = {tokenize_state::superscript_integer_c2, "+"};
    table[0xe2] = {tokenize_state::superscript_integer_e2, "+"};
}

constexpr void fsm_superscript_integer_c2(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::superscript_integer);
    fsm_utf8_continue(table);

    table[0xb2] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT TWO
    table[0xb3] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT THREE
    table[0xb9] = {tokenize_state::superscript_integer, "+"}; // SUPERSCRIPT ONE
}

constexpr void fsm_superscript_integer_e2(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::superscript_integer);
    fsm_utf8_continue(table);

    // Superscript digits
    table[0x81] = {tokenize_state::superscript_integer_e2_81, "+"};
}

constexpr void fsm_superscript_integer_e2_81(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::superscript_integer);
    fsm_utf8_continue(table);

    // Superscript digits
    table[0xb0] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT ZERO
    table[0xb4] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT FOUR
    table[0xb5] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT FIVE
    table[0xb6] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT SIX
    table[0xb7] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT SEVEN
    table[0xb8] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT EIGHT
    table[0xb9] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT NINE
    table[0xba] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT PLUS
    table[0xbb] = {tokenize_state::superscript_integer, "+"};  // SUPERSCRIPT MINUS
}

constexpr void fsm_floating_point_dot(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_dec, "+"};
    }
    table['*'] = {tokenize_state::version_minor_wildcard, "+"};
    table['e'] = {tokenize_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenize_state::floating_point_exp_dec, "+"};
}

constexpr void fsm_floating_point_dec(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_dec, "+"};
    }
    table['.'] = {tokenize_state::version_dot, "+"};
    table['e'] = {tokenize_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenize_state::floating_point_exp_dec, "+"};
}

constexpr void fsm_version_dot(std::span<tokenize_instruction, 256> table)
{
    // Without a digit this is not a version; rewind so that the '.' starts an
    // operator, which keeps ranges such as `0...9` intact.
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::version, "+"};
    }
    table['*'] = {tokenize_state::version_patch_wildcard, "+"};
}

constexpr void fsm_version_minor_wildcard(std::span<tokenize_instruction, 256> table)
{
    // Without a following '.' the '*' is an operator, as in `1.*x`.
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::floating_point);

    table['.'] = {tokenize_state::version_minor_wildcard_dot, "+"};
}

constexpr void fsm_version_minor_wildcard_dot(std::span<tokenize_instruction, 256> table)
{
    // Only one byte can be rewound, so an incomplete version ends before the
    // second '.'.
    fsm_any(table, tokenize_state::idle, "-T", token::kind_type::version);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::version, "+"};
    }
    table['*'] = {tokenize_state::version_patch_wildcard, "+"};
}

constexpr void fsm_version_patch_wildcard(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::version);
}

constexpr void fsm_version(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::version);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::version, "+"};
    }
}

constexpr void fsm_floating_point_exp_dec(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_dec_continue, "+"};
    }
    table['+'] = {tokenize_state::floating_point_exp_dec_continue, "+"};
    table['-'] = {tokenize_state::floating_point_exp_dec_continue, "+"};
}

constexpr void fsm_floating_point_exp_dec_continue(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_dec_continue, "+"};
    }
}

constexpr void fsm_floating_point_hex(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_hex, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenize_state::floating_point_hex, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenize_state::floating_point_hex, "+"};
    }
    table['p'] = {tokenize_state::floating_point_exp_hex, "+"};
    table['P'] = {tokenize_state::floating_point_exp_hex, "+"};
}

constexpr void fsm_floating_point_exp_hex(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
    table['+'] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    table['-'] = {tokenize_state::floating_point_exp_hex_continue, "+"};
}

constexpr void fsm_floating_point_exp_hex_continue(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenize_state::floating_point_exp_hex_continue, "+"};
    }
}


constexpr void fsm_double_quoted_string(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::double_quoted_string, "+");

    table['\0'] = { tokenize_state::idle, "T!", token::kind_type::double_quoted_string_eof_error};
    table['"'] = {tokenize_state::double_quoted_string_end, "+"};
    table['\\'] = {tokenize_state::double_quoted_string_escape, "+"};
}

constexpr void fsm_double_quoted_string_escape(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::double_quoted_string, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::double_quoted_string_eof_error};
}

constexpr void fsm_double_quoted_string_end(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::double_quoted_string);
}

constexpr void fsm_single_quoted_string(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::single_quoted_string, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::single_quoted_string_eof_error};
    table['\''] = {tokenize_state::single_quoted_string_end, "+"};
    table['\\'] = {tokenize_state::single_quoted_string_escape, "+"};
}

constexpr void fsm_single_quoted_string_escape(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::single_quoted_string, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::single_quoted_string_eof_error};
}

constexpr void fsm_single_quoted_string_end(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::single_quoted_string);
}

constexpr void fsm_backtick_quoted_string(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::backtick_quoted_string, "+");

    table['\0'] = { tokenize_state::idle, "T!", token::kind_type::backtick_quoted_string_eof_error};
    table['`'] = {tokenize_state::backtick_quoted_string_end, "+"};
    table['\\'] = {tokenize_state::backtick_quoted_string_escape, "+"};
}

constexpr void fsm_backtick_quoted_string_escape(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::backtick_quoted_string, "+");

    table['\0'] = {tokenize_state::idle, "T!", token::kind_type::backtick_quoted_string_eof_error};
}

constexpr void fsm_backtick_quoted_string_end(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::backtick_quoted_string);
}

constexpr void fsm_identifier(std::span<tokenize_instruction, 256> table)
{
    // Continuation bytes are ASCII letters, digits, '_' and '$', plus all
    // bytes in the high half of the byte range.
    fsm_any(table, tokenize_state::idle, "T", token::kind_type::identifier);

    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenize_state::identifier, "+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenize_state::identifier, "+"};
    }
    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenize_state::identifier, "+"};
    }
    table['_'] = {tokenize_state::identifier, "+"};
    table['$'] = {tokenize_state::identifier, "+"};

    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenize_state::identifier, "+"};
    }

    table[0xc2] = {tokenize_state::id_c2, "+"};
    table[0xe2] = {tokenize_state::id_e2, "+"};
}

constexpr void fsm_id_c2(std::span<tokenize_instruction, 256> table)
{
    fsm_any(table, tokenize_state::identifier, "+");
    fsm_utf8_continue(table);

    table[0xa1] = {tokenize_state::op, "-T", token::kind_type::identifier}; // BROKEN BAR
    table[0xac] = {tokenize_state::op, "-T", token::kind_type::identifier}; // NOT SIGN
    table[0xb1] = {tokenize_state::op, "-T", token::kind_type::identifier}; // PLUS-MINUS SIGN
    table[0xb7] = {tokenize_state::op, "-T", token::kind_type::identifier}; // MIDDLE DOT
    table[0xbf] = {tokenize_state::op, "-T", token::kind_type::identifier}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenize_state::op, "-T", token::kind_type::identifier}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenize_state::op, "-T", token::kind_type::identifier}; // DIVISION SIGN
}


constexpr void fsm_id_e2(std::span<tokenize_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    fsm_any(table, tokenize_state::e2_id, "+");
    fsm_utf8_continue(table);

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenize_state::idle, "-T", token::kind_type::identifier};
    }
}

constexpr auto tokenize_table_subspan(std::span<tokenize_instruction, tokenize_table_size> table, tokenize_state state)
{
    return std::span<tokenize_instruction, 256>(table.data() + static_cast<size_t>(state) * 256, 256);
}

/** Ensure table construction populated at least one transition for every
 * declared state. This catches omitted state initializers during constexpr
 * table setup.
 */
constexpr bool tokenize_table_check(std::span<tokenize_instruction, tokenize_table_size> table)
{
    for (auto state = uint16_t{0}; state != tokenize_state_size; ++state) {
        // Each state must have at least one non-empty instruction
        auto empty = true;
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = table[(static_cast<uint32_t>(state) << 8u) | c];
            if (not instruction.empty()) {
                empty = false;
                break;
            }
        }

        if (empty) {
            return false;
        }
    }
    return true;
}

constexpr void fsm_optimize(std::span<tokenize_instruction, tokenize_table_size> table)
{
    // Fold compatible transitions into one instruction so the scanner can
    // skip intermediate states while preserving operation order.
    for (auto state = uint16_t{0}; state != tokenize_state_size; ++state) {
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = table[(static_cast<uint32_t>(state) << 8u) | c];

            // Continue folding transitions until we hit an instruction that advances, ends, or rewinds UTF-8.
            // Each one changes the position of the cursor or ends parsing..
            while (not instruction.advance() and not instruction.eof() and not instruction.rewind_utf8()) {
                auto const next_instruction = table[instruction.next_state() | c];
                if (not instruction.merge(next_instruction)) {
                    break;
                }
            }
        }
    }
}

constexpr auto fsm()
{
    // Build the complete state/byte matrix, validate it, then optimize it
    // before it is stored as the tokenize's compile-time lookup table.
    auto table = std::array<tokenize_instruction, tokenize_table_size>{};
#define X(name) fsm_##name(tokenize_table_subspan(table, tokenize_state::name));

    X(idle)
    X(line_feed)
    X(carriage_return)
    X(punctuation)
    X(identifier)
    X(double_quoted_string)
    X(double_quoted_string_escape)
    X(double_quoted_string_end)
    X(single_quoted_string)
    X(single_quoted_string_escape)
    X(single_quoted_string_end)
    X(backtick_quoted_string)
    X(backtick_quoted_string_escape)
    X(backtick_quoted_string_end)
    X(plus_minus)
    X(slash)
    X(line_comment)
    X(slash_star)
    X(block_comment)
    X(block_comment_star)
    X(doc_comment)
    X(doc_comment_star)
    X(doc_comment_end)
    X(integer_0)
    X(integer_dec)
    X(integer_hex)
    X(integer_oct)
    X(integer_bin)
    X(floating_point_dot)
    X(floating_point_dec)
    X(version_dot)
    X(version_minor_wildcard)
    X(version_minor_wildcard_dot)
    X(version_patch_wildcard)
    X(version)
    X(floating_point_exp_dec)
    X(floating_point_exp_dec_continue)
    X(floating_point_hex)
    X(floating_point_exp_hex)
    X(floating_point_exp_hex_continue)
    X(superscript_integer)
    X(superscript_integer_c2)
    X(superscript_integer_e2)
    X(superscript_integer_e2_81)
    X(c2)
    X(e2)
    X(e2_81)
    X(e2_op)
    X(e2_id)
    X(op)
    X(op_c2)
    X(op_e2)
    X(id_c2)
    X(id_e2)
#undef X

    if (not tokenize_table_check(table)) {
        throw std::runtime_error("tokenize table check failed");
    }

    fsm_optimize(table);
    return table;
}


std::array<tokenize_instruction, tokenize_table_size> tokenize_fsm = fsm();

// NOLINTEND(readability-magic-numbers)

}
