
#pragma once

#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <stdexcept>
#include <cassert>
#include <utility>
#include <algorithm>
#include <bit>
#include "utility/numeric_iterator.hpp"
#include "line_table.hpp"
#include "token.hpp"

namespace hk2 {

namespace detail {

/** States used by the byte-oriented tokenizer state machine.
 *
 * The transition table is indexed by the current state and input byte. States
 * ending in `_escape` consume one escaped byte, while the corresponding
 * `_end` states finish a quoted token. Numeric states distinguish radix and
 * exponent parsing; comment states track delimiters as they are recognized.
 * The zero byte is also used as the end-of-input sentinel by the scanner.
 */
enum tokenizer_state : uint8_t {
    idle,
    carriage_return,
    line_feed,
    punctuation,
    identifier,
    double_quoted_string,
    double_quoted_string_escape,
    double_quoted_string_end,
    single_quoted_string,
    single_quoted_string_escape,
    single_quoted_string_end,
    backtick_quoted_string,
    backtick_quoted_string_escape,
    backtick_quoted_string_end,
    plus_minus,
    slash,
    line_comment,
    slash_star,
    block_comment,
    block_comment_star,
    doc_comment,
    doc_comment_star,
    doc_comment_end,
    integer_0,
    integer_dec,
    integer_hex,
    integer_oct,
    integer_bin,
    floating_point_dec,
    floating_point_exp_dec,
    floating_point_exp_dec_continue,
    floating_point_hex,
    floating_point_exp_hex,
    floating_point_exp_hex_continue,
    c2,
    e2,
    e2_op,
    e2_id,
    op,
    op_c2,
    op_e2,
    id_c2,
    id_e2,

    tokenizer_state_count
};

constexpr size_t tokenizer_state_size = static_cast<size_t>(tokenizer_state::tokenizer_state_count);
// Every state has one transition for each possible byte value.
constexpr size_t tokenizer_table_size = tokenizer_state_size * 256;

/**
 * A tokenizer instruction encodes the next state, flags, and token kind into a single 32-bit value.
 * 
 *  - v[0] : rewind utf-8 flag
 *  - v[1] : emit token flag
 *  - v[2] : token kind from start character (single byte)
 *  - v[3] : start token flag
 *  - v[4] : eof mask
 *  - v[5] : advance flag
 *  - v[6] : reserved
 *  - v[7] : reserved
 *  - v[15:8] : token kind
 *  - v[31:16] : next state
 */
struct tokenizer_instruction {
    uint32_t v = 0;

    // order: emit, directive, start, eof, advance
    constexpr static uint32_t rewind_utf8_mask    = 0x0000'0001;
    constexpr static uint32_t emit_token_mask     = 0x0000'0002;
    constexpr static uint32_t kind_from_char_mask = 0x0000'0004; // Can only be set if emit_token is also set
    constexpr static uint32_t start_token_mask    = 0x0000'0008;
    constexpr static uint32_t eof_mask            = 0x0000'0010;
    constexpr static uint32_t advance_mask        = 0x0000'0020;


    constexpr tokenizer_instruction() = default;

    /** Build an instruction from its destination state, compact flag string,
     * and optional token kind. Flag letters are decoded at compile time when
     * used to initialize the constexpr transition table.
     */
    constexpr tokenizer_instruction(tokenizer_state next_state, char const *flags = "", token::kind_type token_kind = token::kind_type::nil) :
        v(0)
    {
        // Next state is pre-shifted by 8 bits, ready to be combined with the character byte.
        v |= static_cast<uint32_t>(next_state) << 24;
        v |= static_cast<uint32_t>(token_kind) << 8;

        for (auto i = 0uz; flags[i] != '\0'; ++i) {
            auto c = flags[i];
            switch (c) {
                case '-':
                    v |= rewind_utf8_mask;
                    break;
                case 'T':
                    v |= emit_token_mask;
                    break;
                case 'K':
                    v |= kind_from_char_mask;
                    break;
                case '!':
                    v |= eof_mask;
                    break;
                case 'S':
                    v |= start_token_mask;
                    break;
                case '+':
                    v |= advance_mask;
                    break;
                default:
                    throw std::invalid_argument("Invalid flag character");
            }
        }
    }

    /** True when no transition data or operation flags are present. */
    [[nodiscard]] constexpr bool empty() const
    {
        return v == 0;
    }

    [[nodiscard]] constexpr bool kind_from_char() const
    {
        return static_cast<bool>(v & kind_from_char_mask);
    }

    [[nodiscard]] constexpr bool rewind_utf8() const
    {
        return static_cast<bool>(v & rewind_utf8_mask);
    }

    [[nodiscard]] constexpr bool emit_token() const
    {
        return static_cast<bool>(v & emit_token_mask);
    }

    [[nodiscard]] constexpr bool start_token() const
    {
        return static_cast<bool>(v & start_token_mask);
    }

    [[nodiscard]] constexpr bool advance() const
    {
        return static_cast<bool>(v & advance_mask);
    }

    [[nodiscard]] constexpr bool eof() const
    {
        return static_cast<bool>(v & eof_mask);
    }

    /** Fast-path predicate for instructions that perform work beyond a state
     * transition or input advance.
     */
    [[nodiscard]] constexpr bool unlikely_operation() const
    {
        // kind_from_char_mask is included to make the test faster.
        return static_cast<bool>(v & (rewind_utf8_mask | emit_token_mask | kind_from_char_mask | start_token_mask | eof_mask));
    }

    [[nodiscard]] constexpr uint16_t next_state() const
    {
        return static_cast<uint16_t>(v >> 16);
    }

    constexpr void set_next_state(uint16_t s)
    {
        v = (v & 0x0000ffff) | (static_cast<uint32_t>(s) << 16);
    }

    [[nodiscard]] constexpr token::kind_type kind() const
    {
        return static_cast<token::kind_type>(static_cast<uint8_t>(v >> 8));
    }

    constexpr void set_kind(token::kind_type k)
    {
        set_kind(static_cast<uint8_t>(k));
    }

    constexpr void set_kind(uint8_t c)
    {
        v = (v & 0xffff00ff) | (static_cast<uint32_t>(c) << 8);
    }

    constexpr uint8_t flags() const
    {
        return static_cast<uint8_t>(v);
    }

    
    /** Merge two instructions together and return if changes were made.
     *
     * We can merge two instructions together as long as the order of operations
     * is preserved.
     * 
     */
    constexpr bool merge(tokenizer_instruction const &other) {
        auto const old_v = v;

        // Other may not trigger an operation that conflicts with the current
        // flags.
        auto const conflict_mask = [&]{
            if (flags() == 0) {
                return 0;
            } else {
                return (std::bit_floor(flags()) << 1) - 1;
            }
        }();
        
        if ((other.flags() & conflict_mask) == 0) {
            // Merge operations.
            v |= other.flags();

            if (other.emit_token()) {
                set_kind(other.kind());
            }

            set_next_state(other.next_state());
        }

        return v != old_v;
    }
};

/** Initialize a state for each possible input byte.
 * 
 * @param table A span representing the 256-entry table for a single tokenizer state.
 * @param next_state The next state to transition to for each input byte.
 * @param flags A string representing the flags for each input byte.
 * @param token_kind The kind of token to emit for each input byte.
 */
constexpr void tokenizer_table_init_any(
    std::span<tokenizer_instruction, 256> table, tokenizer_state next_state, char const *flags, token::kind_type token_kind = token::kind_type::nil)
{
    for (auto c = 0uz; c != 256; ++c) {
        table[c] = {next_state, flags, token_kind};
    }
}

/** Initialize a state for each possible input byte, with a simple token kind (single character).
 *
 * @param table A span representing the 256-entry table for a single tokenizer state.
 * @param next_state The next state to transition to for each input byte.
 * @param flags A string representing the flags for each input byte.
 * @param simple The simple token kind to emit for each input byte.
 */
constexpr void tokenizer_table_init_any(
    std::span<tokenizer_instruction, 256> table, tokenizer_state next_state, char const *flags, char simple)
{
    return tokenizer_table_init_any(table, next_state, flags, static_cast<token::kind_type>(simple));
}

/** Initialize a state only allowing UTF-8 continuation bytes.
 * 
 * This state is used to handle the continuation bytes of a UTF-8 sequence.
 * It marks invalid sequences and the end of input appropriately.
 *
 * @param table A span representing the 256-entry table for a single tokenizer state.
 */
constexpr void tokenizer_table_init_utf8_continue(std::span<tokenizer_instruction, 256> table)
{
    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::eof_in_utf8_sequence_error};
    for (auto i = 0x01; i != 0x80; ++i) {
        table[i] = {tokenizer_state::idle, "T", token::kind_type::utf8_sequence_error};
    }
    for (auto i = 0xc0; i != 0x100; ++i) {
        table[i] = {tokenizer_state::idle, "T", token::kind_type::utf8_sequence_error};
    }
}

/** Initialize the idle state for each possible input byte.
 *
 * This state represents the idle state of the tokenizer, where it waits for the next token to begin.
 * It handles whitespace and recognized token starters.
 * 
 * The idle state is not the first state, the first state is `line_start`.
 * 
 * @param table A span representing the 256-entry table for a single tokenizer state.
 */
constexpr void tokenizer_table_init_idle(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T!", token::kind_type::unexpected_character_error);

    // In idle state, a null character indicates end of input.
    table['\0'] = {tokenizer_state::idle, "!"};

    // Handle horizontal whitespace characters.
    table[' '] = {tokenizer_state::idle, "+"};
    table['\t'] = {tokenizer_state::idle, "+"};

    // Vertical whitespace characters indicate a new line.
    table['\f'] = {tokenizer_state::line_feed, "S+"};
    table['\v'] = {tokenizer_state::line_feed, "S+"};
    table['\r'] = {tokenizer_state::carriage_return, "S+"};
    table['\n'] = {tokenizer_state::line_feed, "S+"};

    // Handle numeric literals starting with a digit.
    table['0'] = {tokenizer_state::integer_0, "S+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "S+"};
    }

    // Handle operators that may be part of numbers, comments or documentation.
    table['+'] = {tokenizer_state::plus_minus, "S+"};
    table['-'] = {tokenizer_state::plus_minus, "S+"};
    table['/'] = {tokenizer_state::slash, "S+"};

    // Handle normal operators.
    table['*'] = {tokenizer_state::op, "S+"};
    table['%'] = {tokenizer_state::op, "S+"};
    table['^'] = {tokenizer_state::op, "S+"};
    table['&'] = {tokenizer_state::op, "S+"};
    table['|'] = {tokenizer_state::op, "S+"};
    table['~'] = {tokenizer_state::op, "S+"};
    table['!'] = {tokenizer_state::op, "S+"};
    table['='] = {tokenizer_state::op, "S+"};
    table['<'] = {tokenizer_state::op, "S+"};
    table['>'] = {tokenizer_state::op, "S+"};
    table['?'] = {tokenizer_state::op, "S+"};
    table[':'] = {tokenizer_state::op, "S+"};
    table['.'] = {tokenizer_state::op, "S+"};
    table['@'] = {tokenizer_state::op, "S+"};
    table['#'] = {tokenizer_state::op, "S+"};
    table['\\'] = {tokenizer_state::op, "S+"};

    // Handle punctuation characters.
    table['('] = {tokenizer_state::punctuation, "S+"};
    table[')'] = {tokenizer_state::punctuation, "S+"};
    table['['] = {tokenizer_state::punctuation, "S+"};
    table[']'] = {tokenizer_state::punctuation, "S+"};
    table['{'] = {tokenizer_state::punctuation, "S+"};
    table['}'] = {tokenizer_state::punctuation, "S+"};
    table[','] = {tokenizer_state::punctuation, "S+"};
    table[';'] = {tokenizer_state::punctuation, "S+"};

    // Handle string literals.
    table['"'] = {tokenizer_state::double_quoted_string, "S+"};
    table['`'] = {tokenizer_state::backtick_quoted_string, "S+"};
    table['\''] = {tokenizer_state::single_quoted_string, "S+"};

    // Handle identifier characters (letters, underscore, dollar sign, and extended ASCII).
    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }
    table['_'] = {tokenizer_state::identifier, "S+"};
    table['$'] = {tokenizer_state::identifier, "S+"};

    // Handle high-bit UTF-8 characters as the start of identifiers.
    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenizer_state::c2, "S+"};
    table[0xe2] = {tokenizer_state::e2, "S+"};
}

constexpr void tokenizer_table_init_line_feed(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", '\n');
}

constexpr void tokenizer_table_init_carriage_return(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", '\n');

    table['\n'] = {tokenizer_state::line_feed, "+"};
}

constexpr void tokenizer_table_init_punctuation(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "KT");
}

constexpr void tokenizer_table_init_plus_minus(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::op);

    table['0'] = {tokenizer_state::integer_0, "+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "+"};
    }

    table['+'] = {tokenizer_state::op, "+"};
    table['-'] = {tokenizer_state::op, "+"};
    table['*'] = {tokenizer_state::op, "+"};
    table['/'] = {tokenizer_state::op, "+"};
    table['%'] = {tokenizer_state::op, "+"};
    table['^'] = {tokenizer_state::op, "+"};
    table['&'] = {tokenizer_state::op, "+"};
    table['|'] = {tokenizer_state::op, "+"};
    table['~'] = {tokenizer_state::op, "+"};
    table['!'] = {tokenizer_state::op, "+"};
    table['='] = {tokenizer_state::op, "+"};
    table['<'] = {tokenizer_state::op, "+"};
    table['>'] = {tokenizer_state::op, "+"};
    table['?'] = {tokenizer_state::op, "+"};
    table[':'] = {tokenizer_state::op, "+"};
    table['.'] = {tokenizer_state::op, "+"};
    table['@'] = {tokenizer_state::op, "+"};
    table['#'] = {tokenizer_state::op, "+"};
    table['\\'] = {tokenizer_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenizer_state::op, ""};
    table[0xe2] = {tokenizer_state::op, ""};
}

constexpr void tokenizer_table_init_slash(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::op);

    table['+'] = {tokenizer_state::op, "+"};
    table['-'] = {tokenizer_state::op, "+"};
    table['/'] = {tokenizer_state::line_comment, "+"};
    table['*'] = {tokenizer_state::slash_star, "+"};
    table['%'] = {tokenizer_state::op, "+"};
    table['^'] = {tokenizer_state::op, "+"};
    table['&'] = {tokenizer_state::op, "+"};
    table['|'] = {tokenizer_state::op, "+"};
    table['~'] = {tokenizer_state::op, "+"};
    table['!'] = {tokenizer_state::op, "+"};
    table['='] = {tokenizer_state::op, "+"};
    table['<'] = {tokenizer_state::op, "+"};
    table['>'] = {tokenizer_state::op, "+"};
    table['?'] = {tokenizer_state::op, "+"};
    table[':'] = {tokenizer_state::op, "+"};
    table['.'] = {tokenizer_state::op, "+"};
    table['@'] = {tokenizer_state::op, "+"};
    table['#'] = {tokenizer_state::op, "+"};
    table['\\'] = {tokenizer_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenizer_state::op, ""};
    table[0xe2] = {tokenizer_state::op, ""};
}

constexpr void tokenizer_table_init_line_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::line_comment, "+");

    table['\0'] = {tokenizer_state::idle, ""};
    table['\f'] = {tokenizer_state::idle, ""};
    table['\n'] = {tokenizer_state::idle, ""};
    table['\r'] = {tokenizer_state::idle, ""};
}

constexpr void tokenizer_table_init_slash_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['*'] = {tokenizer_state::doc_comment, "+"};
}


constexpr void tokenizer_table_init_block_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['*'] = {tokenizer_state::block_comment_star, "+"};
}

constexpr void tokenizer_table_init_block_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::block_comment_eof_error};
    table['/'] = {tokenizer_state::idle, "+"};
}

constexpr void tokenizer_table_init_doc_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::doc_comment_eof_error};
    table['*'] = {tokenizer_state::doc_comment_star, "+"};
}

constexpr void tokenizer_table_init_doc_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::doc_comment_eof_error};
    table['/'] = {tokenizer_state::doc_comment_end, "+"};
}

constexpr void tokenizer_table_init_doc_comment_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::doc_comment);
}

constexpr void tokenizer_table_init_c2(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::identifier, "+");
    tokenizer_table_init_utf8_continue(table);

    table[0xa1] = {tokenizer_state::op, "+"}; // BROKEN BAR
    table[0xac] = {tokenizer_state::op, "+"}; // NOT SIGN
    table[0xb1] = {tokenizer_state::op, "+"}; // PLUS-MINUS SIGN
    table[0xb7] = {tokenizer_state::op, "+"}; // MIDDLE DOT
    table[0xbf] = {tokenizer_state::op, "+"}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenizer_state::op, "+"}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenizer_state::op, "+"}; // DIVISION SIGN
}

constexpr void tokenizer_table_init_e2(std::span<tokenizer_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    tokenizer_table_init_any(table, tokenizer_state::e2_id, "+");
    tokenizer_table_init_utf8_continue(table);

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenizer_state::e2_op, "+"};
    }
}

constexpr void tokenizer_table_init_e2_op(std::span<tokenizer_instruction, 256> table)
{
    // The Unicode Pages selected by the previous two bytes can only form operators.
    tokenizer_table_init_any(table, tokenizer_state::op, "+");
    tokenizer_table_init_utf8_continue(table);
}

constexpr void tokenizer_table_init_e2_id(std::span<tokenizer_instruction, 256> table)
{
    // The Unicode Pages selected by the previous two bytes can only form operators.
    tokenizer_table_init_any(table, tokenizer_state::identifier, "+");
    tokenizer_table_init_utf8_continue(table);
}

constexpr void tokenizer_table_init_op(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::op);

    table['+'] = {tokenizer_state::op, "+"};
    table['-'] = {tokenizer_state::op, "+"};
    table['*'] = {tokenizer_state::op, "+"};
    table['/'] = {tokenizer_state::op, "+"};
    table['%'] = {tokenizer_state::op, "+"};
    table['^'] = {tokenizer_state::op, "+"};
    table['&'] = {tokenizer_state::op, "+"};
    table['|'] = {tokenizer_state::op, "+"};
    table['~'] = {tokenizer_state::op, "+"};
    table['!'] = {tokenizer_state::op, "+"};
    table['='] = {tokenizer_state::op, "+"};
    table['<'] = {tokenizer_state::op, "+"};
    table['>'] = {tokenizer_state::op, "+"};
    table['?'] = {tokenizer_state::op, "+"};
    table[':'] = {tokenizer_state::op, "+"};
    table['.'] = {tokenizer_state::op, "+"};
    table['@'] = {tokenizer_state::op, "+"};
    table['#'] = {tokenizer_state::op, "+"};
    table['\\'] = {tokenizer_state::op, "+"};

    // Possible UTF-8 start bytes for operators
    table[0xc2] = {tokenizer_state::op_c2, "+"};
    table[0xe2] = {tokenizer_state::op_e2, "+"};
}

constexpr void tokenizer_table_init_op_c2(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "-T", token::kind_type::op);
    tokenizer_table_init_utf8_continue(table);

    table[0xa1] = {tokenizer_state::op, "+"}; // BROKEN BAR
    table[0xac] = {tokenizer_state::op, "+"}; // NOT SIGN
    table[0xb1] = {tokenizer_state::op, "+"}; // PLUS-MINUS SIGN
    table[0xb7] = {tokenizer_state::op, "+"}; // MIDDLE DOT
    table[0xbf] = {tokenizer_state::op, "+"}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenizer_state::op, "+"}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenizer_state::op, "+"}; // DIVISION SIGN
}

constexpr void tokenizer_table_init_op_e2(std::span<tokenizer_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    tokenizer_table_init_any(table, tokenizer_state::idle, "-T", token::kind_type::op);
    tokenizer_table_init_utf8_continue(table);

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenizer_state::e2_op, "+"};
    }
}

constexpr void tokenizer_table_init_integer_0(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "+"};
    }
    table['\''] = {tokenizer_state::integer_dec, "+"};
    table['d'] = {tokenizer_state::integer_dec, "+"};
    table['D'] = {tokenizer_state::integer_dec, "+"};
    table['x'] = {tokenizer_state::integer_hex, "+"};
    table['X'] = {tokenizer_state::integer_hex, "+"};
    table['o'] = {tokenizer_state::integer_oct, "+"};
    table['O'] = {tokenizer_state::integer_oct, "+"};
    table['b'] = {tokenizer_state::integer_bin, "+"};
    table['B'] = {tokenizer_state::integer_bin, "+"};
    table['.'] = {tokenizer_state::floating_point_dec, "+"};
    table['e'] = {tokenizer_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenizer_state::floating_point_exp_dec, "+"};
}

constexpr void tokenizer_table_init_integer_hex(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_hex, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenizer_state::integer_hex, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenizer_state::integer_hex, "+"};
    }
    table['\''] = {tokenizer_state::integer_hex, "+"};
    table['.'] = {tokenizer_state::floating_point_hex, "+"};
    table['p'] = {tokenizer_state::floating_point_exp_hex, "+"};
    table['P'] = {tokenizer_state::floating_point_exp_hex, "+"};
}

constexpr void tokenizer_table_init_integer_dec(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "+"};
    }
    table['\''] = {tokenizer_state::integer_dec, "+"};
    table['.'] = {tokenizer_state::floating_point_dec, "+"};
    table['e'] = {tokenizer_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenizer_state::floating_point_exp_dec, "+"};
}

constexpr void tokenizer_table_init_integer_oct(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::integer);

    for (auto c = '0'; c <= '7'; ++c) {
        table[c] = {tokenizer_state::integer_oct, "+"};
    }
    table['\''] = {tokenizer_state::integer_oct, "+"};
}

constexpr void tokenizer_table_init_integer_bin(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::integer);

    table['0'] = {tokenizer_state::integer_bin, "+"};
    table['1'] = {tokenizer_state::integer_bin, "+"};
    table['\''] = {tokenizer_state::integer_bin, "+"};
}

constexpr void tokenizer_table_init_floating_point_dec(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_dec, "+"};
    }
    table['e'] = {tokenizer_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenizer_state::floating_point_exp_dec, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_dec(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    }
    table['+'] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    table['-'] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_dec_continue(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    }
}

constexpr void tokenizer_table_init_floating_point_hex(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_hex, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenizer_state::floating_point_hex, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenizer_state::floating_point_hex, "+"};
    }
    table['p'] = {tokenizer_state::floating_point_exp_hex, "+"};
    table['P'] = {tokenizer_state::floating_point_exp_hex, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_hex(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
    table['+'] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    table['-'] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_hex_continue(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'a'; c <= 'f'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
    for (auto c = 'A'; c <= 'F'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_hex_continue, "+"};
    }
}

constexpr void tokenizer_table_init_double_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::double_quoted_string, "+");

    table['\0'] = { tokenizer_state::idle, "T!", token::kind_type::double_quoted_string_eof_error};
    table['"'] = {tokenizer_state::double_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::double_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_double_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::double_quoted_string, "+");

    // Any character including eof can be escaped, eof will then be handled in the double_quoted_string state.
}

constexpr void tokenizer_table_init_double_quoted_string_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::double_quoted_string);
}

constexpr void tokenizer_table_init_single_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::single_quoted_string, "+");

    table['\0'] = {tokenizer_state::idle, "T!", token::kind_type::single_quoted_string_eof_error};
    table['\''] = {tokenizer_state::single_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::single_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_single_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::single_quoted_string, "+");

    // Any character including eof can be escaped, eof will then be handled in the single_quoted_string state.
}

constexpr void tokenizer_table_init_single_quoted_string_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::single_quoted_string);
}

constexpr void tokenizer_table_init_backtick_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::backtick_quoted_string, "+");

    table['\0'] = { tokenizer_state::idle, "T!", token::kind_type::backtick_quoted_string_eof_error};
    table['`'] = {tokenizer_state::backtick_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::backtick_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_backtick_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::backtick_quoted_string, "+");

    // Any character including eof can be escaped, eof will then be handled in the backtick_quoted_string state.
}

constexpr void tokenizer_table_init_backtick_quoted_string_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::backtick_quoted_string);
}

constexpr void tokenizer_table_init_identifier(std::span<tokenizer_instruction, 256> table)
{
    // Continuation bytes are ASCII letters, digits, '_' and '$', plus all
    // bytes in the high half of the byte range.
    tokenizer_table_init_any(table, tokenizer_state::idle, "T", token::kind_type::identifier);

    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
    table['_'] = {tokenizer_state::identifier, "+"};
    table['$'] = {tokenizer_state::identifier, "+"};

    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }

    table[0xc2] = {tokenizer_state::id_c2, "+"};
    table[0xe2] = {tokenizer_state::id_e2, "+"};
}

constexpr void tokenizer_table_init_id_c2(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::identifier, "+");
    tokenizer_table_init_utf8_continue(table);

    table[0xa1] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // BROKEN BAR
    table[0xac] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // NOT SIGN
    table[0xb1] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // PLUS-MINUS SIGN
    table[0xb7] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // MIDDLE DOT
    table[0xbf] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // INVERTED QUESTION MARK
    table[0xd7] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // MULTIPLICATION SIGN
    table[0xf7] = {tokenizer_state::op, "-T", token::kind_type::identifier}; // DIVISION SIGN
}


constexpr void tokenizer_table_init_id_e2(std::span<tokenizer_instruction, 256> table)
{
    // Any other valid UTF-8 sequence starting with 0xE2 byte may possible be
    // a valid identifier.
    tokenizer_table_init_any(table, tokenizer_state::e2_id, "+");
    tokenizer_table_init_utf8_continue(table);

    // Pattern-Syntax U+2180 - U+2E7F
    for (uint8_t i = 0x86; i <= 0xb9; ++i) {
        table[i] = {tokenizer_state::idle, "-T", token::kind_type::identifier};
    }
}

constexpr auto tokenizer_table_subspan(std::span<tokenizer_instruction, tokenizer_table_size> table, tokenizer_state state)
{
    return std::span<tokenizer_instruction, 256>(table.data() + static_cast<size_t>(state) * 256, 256);
}

/** Ensure table construction populated at least one transition for every
 * declared state. This catches omitted state initializers during constexpr
 * table setup.
 */
constexpr bool tokenizer_table_check(std::span<tokenizer_instruction, tokenizer_table_size> table)
{
    for (auto state = uint16_t{0}; state != tokenizer_state_size; ++state) {
        // Each state must have at least one non-empty instruction
        auto empty = true;
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = table[(state << 8) | c];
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

constexpr void tokenizer_table_init_optimize(std::span<tokenizer_instruction, tokenizer_table_size> table)
{
    // Fold compatible transitions into one instruction so the scanner can
    // skip intermediate states while preserving operation order.
    for (auto state = uint16_t{0}; state != tokenizer_state_size; ++state) {
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = table[(state << 8) | c];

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

constexpr auto tokenizer_table_init()
{
    // Build the complete state/byte matrix, validate it, then optimize it
    // before it is stored as the tokenizer's compile-time lookup table.
    auto table = std::array<tokenizer_instruction, tokenizer_table_size>{};
#define X(name) tokenizer_table_init_##name(tokenizer_table_subspan(table, tokenizer_state::name));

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
    X(floating_point_dec)
    X(floating_point_exp_dec)
    X(floating_point_exp_dec_continue)
    X(floating_point_hex)
    X(floating_point_exp_hex)
    X(floating_point_exp_hex_continue)
    X(c2)
    X(e2)
    X(e2_op)
    X(e2_id)
    X(op)
    X(op_c2)
    X(op_e2)
    X(id_c2)
    X(id_e2)
#undef X

    if (not tokenizer_table_check(table)) {
        throw std::runtime_error("Tokenizer table check failed");
    }

    tokenizer_table_init_optimize(table);
    return table;
}

constexpr static auto tokenizer_table = tokenizer_table_init();


} // namespace detail


namespace detail {

[[clang::noinline]] constexpr std::vector<token>::iterator tokenize_reserve_tokens(std::vector<token> &tokens)
{
    auto const old_size = tokens.size();

    // If we reach here, it means the token storage is full and we need to expand it.
    // Use normal std::vector::push_back() to naturally expand the storage.
    tokens.push_back(token{});

    // Expose the newly available capacity as writable elements. The caller
    // later trims this temporary size to the number of emitted tokens.
    tokens.resize(tokens.capacity());
    return tokens.begin() + old_size;
}

}

/** Tokenizes a string into a vector of tokens.
 *
 * The tokenization is done in a single pass, and the tokens are returned in the
 * order they appear in the string.
 * Token spans refer to byte offsets in the original input.
 *
 * @param s The string to tokenize.
 * @param token_ratio The ratio of the string length to the number of tokens.
 *                    This is used to estimate the number of tokens to allocate
 *                    for the vector. The default value is 0.25, which means
 *                    that the vector will be allocated with a size of 25% of
 *                    the string length.
 * @return A `tokenize_result` containing the vector of tokens and directive offsets.
 */
[[nodiscard]] constexpr std::vector<token> tokenize(std::u8string_view s, uint32_t token_ratio_shr = 2)
{
    // Token offsets are stored in uint32_t, so inputs must fit that range.
    assert(s.size() < 0x1'0000'0000);

    auto tokens = std::vector<token>{};

    // Manage token storage and capacity to skip expensive std::vector::push_back calls.
    // Reduce register pressure by storing token size and capacity in a single variable.
    auto const start_num_tokens = static_cast<size_t>((s.size() >> token_ratio_shr) + 1);
    tokens.reserve(start_num_tokens);
    tokens.resize(start_num_tokens);

    auto token_it = tokens.begin();
    auto state = static_cast<uint16_t>(static_cast<uint16_t>(detail::tokenizer_state::idle) << 8);
    auto i = 0uz;
    auto size = s.size();
    auto data = s.data();
    auto token_start = i;
    while (true) {
        auto const table_index = [=]{
            if (i != size) [[likely]] {
                auto const c = data[i];
                return static_cast<uint16_t>(state | c);

            } else {
                // NUL is supplied as the table byte once the input is exhausted, which
                // lets state-specific EOF transitions finish or diagnose a token.
                return static_cast<uint16_t>(state);
            }
        }();

        auto const instruction = detail::tokenizer_table[table_index];

        if (instruction.unlikely_operation()) [[unlikely]] {
            if (instruction.rewind_utf8()) {
                // Move the cursor back to the UTF-8 code point start.
                --i;
                while ((data[i] & 0xc0) == 0x80) {
                    --i;
                }
            }

            if (instruction.emit_token()) {
                if (token_it == tokens.end()) [[unlikely]] {
                    token_it = detail::tokenize_reserve_tokens(tokens);
                }

                *token_it = token{
                    instruction.kind_from_char() ? static_cast<token::kind_type>(data[token_start]) : instruction.kind(),
                    i - token_start,
                    token_start
                };

                ++token_it;
            }

            if (instruction.start_token()) {
                token_start = i;
            }

            if (instruction.eof()) {
                // Trim any excess capacity before returning
                tokens.resize(std::distance(tokens.begin(), token_it));
                return tokens;
            }
        }

        // Advance is done after emitting, so that the idle table can be merged
        // in the other tables.
        if (instruction.advance()) {
            ++i;
        }

        state = instruction.next_state();
    }

    std::unreachable();
}

[[nodiscard]] constexpr std::vector<token> tokenize(std::string_view s, double token_ratio = 0.25)
{
    // The scanner operates on bytes; reinterpret the view without copying.
    auto const s8 = std::u8string_view(reinterpret_cast<char8_t const *>(s.data()), s.size());
    return tokenize(s8, token_ratio);
}

struct parse_line_directive_result {
    size_t offset = 0;
    size_t line_nr = 0;
    std::string_view file_name = std::string_view{};
    std::vector<token>::const_iterator it = {};

    parse_line_directive_result(std::vector<token>::const_iterator it) :
        it(it)
    {}
};

[[nodiscard]] constexpr parse_line_directive_result parse_next_line_directive(std::string_view s, std::vector<token>::iterator it)
{
    auto r = parse_line_directive_result{it};

    auto start_of_line = true;
    while (*it != '\0') {
        if (start_of_line and it[0] == '#' and it[1].string_view(s) == "line") {
            if (it[2].kind() != token::kind_type::integer) {
                it[0].set_kind(token::kind_type::line_directive_missing_line_number_error);
                it[0].set_size(it[1].offset() + it[1].size() - it[0].offset());
                it[1].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            if (auto tmp = it[2].to_ull(s)) {
                assert(*tmp != 0);
                r.line_nr = *tmp - 1;
            } else {
                it[0].set_kind(token::kind_type::line_directive_missing_line_number_error);
                it[0].set_size(it[1].offset() + it[1].size() - it[0].offset());
                it[1].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            if (it[3] == '\n') {
                it[0].set_kind('\x7f'); // Delete token.
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                r.offset = it[3].offset() + it[3].size();
                r.it = it + 4;
                return r;
            }

            if (it[3].kind() != token::kind_type::double_quoted_string) {
                it[0].set_kind(token::kind_type::line_directive_missing_file_name_error);
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                it[3].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            r.file_name = it[3].unquoted_string_view(s);

            if (it[4] == '\n') {
                it[0].set_kind('\x7f'); // Delete token.
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                it[3].set_kind('\x7f'); // Delete token.
                r.offset = it->offset() + it->size();
                r.it = it;
                return r;
            }

            it[0].set_kind(token::kind_type::line_directive_missing_line_feed_error);
            it[1].set_kind('\x7f'); // Delete token.
            it[2].set_kind('\x7f'); // Delete token.
            it[3].set_kind('\x7f'); // Delete token.
            return parse_line_directive_result{it};

        } else if (*it == '\n') {
            ++it;
            start_of_line = true;

        } else {
            start_of_line = false;
        }
    }

    return parse_line_directive_result{it};
}

[[nodiscard]] constexpr line_table tokenize_line_table(std::string_view s, std::vector<token> const &tokens)
{
    assert(tokens.size() > 8);
    assert(tokens[tokens.size() - 1] == '\0');
    assert(tokens[tokens.size() - 2] == '\0');
    assert(tokens[tokens.size() - 3] == '\0');
    assert(tokens[tokens.size() - 4] == '\0');
    assert(tokens[tokens.size() - 5] == '\0');
    assert(tokens[tokens.size() - 6] == '\0');
    assert(tokens[tokens.size() - 7] == '\0');
    assert(tokens[tokens.size() - 8] == '\0');

    auto table = line_table{};

    auto pnld_result = parse_next_line_directive(tokens.begin());
    auto i = 0uz;
    auto line_nr = 0uz;
    auto file_name = std::string_view{};

    // The first line starts at offset 0.
    table.add(0uz, line_nr, file_name);

    // Scan the source so line breaks inside comments are included as well.
    for (auto i = 0uz; i < s.size(); ++i) {
        auto const c = s[i];
        if (c != '\n' and c != '\f' and c != '\v' and c != '\r') {
            continue;
        }

        if (c == '\r' and i + 1 < s.size() and s[i + 1] == '\n') {
            ++i;
        }
        auto const next_line_offset = i + 1;
        ++line_nr;

        if (pnld_result.offset != 0 and next_line_offset == pnld_result.offset) {
            // Resync line number and file name using the line directive.
            line_nr = pnld_result.line_nr;
            if (not pnld_result.file_name.empty()) {
                file_name = pnld_result.file_name;
            }
            pnld_result = parse_next_line_directive(s, pnld_result.it);
        }

        table.add(next_line_offset, line_nr, file_name);
    }

    return table;
}


/** Automatic semicolon insertion.
 *
 * This function replaces the line_feed tokens with semicolons where
 * appropriate.
 *
 * Expressions can only be continued across a line feed if it is grouped within
 * parentheses or brackets.
 *
 * Empty statements ';' are allowed, so semicolons will be inserted after '}'
 * tokens as well. Since the language has control-flow expressions that end in a
 * '}' and may be followed by an operator.
 *
 * Semicolons are not inserted when:
 *  - On the first token
 *  - When the line feed is preceded by:
 *    - An opening parenthesis '('
 *    - An opening bracket '['
 *    - An opening brace '{'
 *    - A comma ','
 *    - A semicolon ';'
 *    - A line feed token itself
 *  - When the top of the bracket stack is:
 *    - An opening parenthesis '('
 *    - An opening bracket '['
 *
 * @param tokens The vector of tokens to process.
 * @param append_eof The number of EOF tokens to append at the end of the token
 *                   stream.
 */
constexpr void tokenizer_insert_semicolons(std::vector<token> &tokens, size_t append_eof = 1)
{
    std::vector<char> bracket_stack;
    auto suppress_semicolon = true;

    auto eof_offset = tokens.empty() ? uint32_t{0} : tokens.back().offset();

    for (size_t i = 0; i != append_eof; ++i) {
        tokens.push_back(token{'\0', uint32_t{0}, eof_offset});
    }

    for (auto it = tokens.begin(); it != tokens.end(); ++it) {
        if (*it == '\0') {
            if (suppress_semicolon) {
                continue;
            }
            if (not bracket_stack.empty()) {
                if (bracket_stack.back() == '(') {
                    it->set_kind(token::kind_type::mismatched_closing_paren_error);
                    return;
                }
                if (bracket_stack.back() == '[') {
                    it->set_kind(token::kind_type::mismatched_closing_bracket_error);
                    return;
                }
                if (bracket_stack.back() == '{') {
                    it->set_kind(token::kind_type::mismatched_closing_brace_error);
                    return;
                }
            }
            it->set_kind(';');
            suppress_semicolon = true;

        } else if (*it == '\n') {
            // After semicolon insertion, there are no line feeds needed anymore.
            it->set_kind('\x7f');

            if (suppress_semicolon) {
                continue;
            }
            if (not bracket_stack.empty() and (bracket_stack.back() == '(' or bracket_stack.back() == '[')) {
                continue;
            }

            it->set_kind(';');
            suppress_semicolon = true;
            continue;

        } else if (*it == ';') {
            suppress_semicolon = true;
            continue;

        } else if (*it == ',') {
            suppress_semicolon = true;
            continue;

        } else if (*it == '(') {
            bracket_stack.push_back('(');
            suppress_semicolon = true;
            continue;

        } else if (*it == '[') {
            bracket_stack.push_back('[');
            suppress_semicolon = true;
            continue;

        } else if (*it == '{') {
            bracket_stack.push_back('{');
            suppress_semicolon = true;
            continue;

        } else if (*it == ')') {
            if (bracket_stack.empty() or bracket_stack.back() != '(') {
                it->set_kind(token::kind_type::mismatched_closing_paren_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (*it == ']') {
            if (bracket_stack.empty() or bracket_stack.back() != '[') {
                it->set_kind(token::kind_type::mismatched_closing_bracket_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (*it == '}') {
            if (bracket_stack.empty() or bracket_stack.back() != '{') {
                it->set_kind(token::kind_type::mismatched_closing_brace_error);
                return;
            }
            bracket_stack.pop_back();
            
        }

        suppress_semicolon = false;
    }
}

}
