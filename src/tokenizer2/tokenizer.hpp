
#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <stdexcept>
#include <cassert>
#include <utility>
#include <bit>
#include "token.hpp"

namespace hk2 {

namespace detail {

enum tokenizer_state : uint8_t {
    idle,
    error,
    line_start,
    directive,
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
    op,

    tokenizer_state_count
};

constexpr size_t tokenizer_state_size = static_cast<size_t>(tokenizer_state::tokenizer_state_count);
constexpr size_t tokenizer_table_size = tokenizer_state_size * 256;

/**
 * A tokenizer instruction encodes the next state, flags, and token kind into a single 32-bit value.
 * 
 *  - v[0] : emit token flag
 *  - v[1] : directive
 *  - v[2] : start token flag
 *  - v[3] : eof mask
 *  - v[4] : advance flag
 *  - v[5] : reserved
 *  - v[6] : reserved
 *  - v[7] : token kind from start character (single byte)
 *  - v[15:8] : token kind
 *  - v[31:16] : next state
 */
struct tokenizer_instruction {
    uint32_t v = 0;

    constexpr static uint32_t emit_token_mask     = 0x0000'0001;
    constexpr static uint32_t directive_mask      = 0x0000'0002;
    constexpr static uint32_t start_token_mask    = 0x0000'0004;
    constexpr static uint32_t eof_mask            = 0x0000'0008;
    constexpr static uint32_t advance_mask        = 0x0000'0010;

    constexpr static uint32_t kind_from_char_mask = 0x0000'0020;

    constexpr tokenizer_instruction() = default;

    constexpr tokenizer_instruction(tokenizer_state next_state, char const *flags = "", token::kind_type token_kind = token::kind_type::nil) :
        v(0)
    {
        // Next state is pre-shifted by 8 bits, ready to be combined with the character byte.
        v |= static_cast<uint32_t>(next_state) << 24;
        v |= static_cast<uint32_t>(token_kind) << 8;

        for (auto i = 0uz; flags[i] != '\0'; ++i) {
            auto c = flags[i];
            switch (c) {
                case 'E':
                    v |= emit_token_mask;
                    break;
                case 'K':
                    v |= kind_from_char_mask;
                    break;
                case 'D':
                    v |= directive_mask;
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

    [[nodiscard]] constexpr bool empty() const
    {
        return v == 0;
    }

    [[nodiscard]] constexpr bool kind_from_char() const
    {
        return static_cast<bool>(v & kind_from_char_mask);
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

    [[nodiscard]] constexpr bool directive() const
    {
        return static_cast<bool>(v & directive_mask);
    }

    [[nodiscard]] constexpr bool eof() const
    {
        return static_cast<bool>(v & eof_mask);
    }

    [[nodiscard]] constexpr bool unlikely_operation() const
    {
        return static_cast<bool>(v & (emit_token_mask | directive_mask | start_token_mask | eof_mask));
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
        return static_cast<uint8_t>(v & 0x1f);
    }

    /** Merge two instructions together and return if changes were made.
     *
     * The order of operations from a single instruction is:
     *  1. Emit a token (the token does not contain the character at the current
     *     position).
     *  2. Start a new token at the current position.
     *  3. Advance the position
     *
     * We can merge two instructions together as long as the order of operations
     * is preserved.
     * 
     */
    constexpr bool merge(tokenizer_instruction const &other) {
        auto const conflict_mask_table = std::array<uint8_t, 32>{
            0b00000, // no flags set
            0b00001, // 0b00001
            0b00011, 0b00011, // 0b0001x
            0b00111, 0b00111, 0b00111, 0b00111, // 0b001xx
            0b01111, 0b01111, 0b01111, 0b01111, 0b01111, 0b01111, 0b01111, 0b01111, // 0b01xxx
            0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111,
            0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, // 0b1xxxx
        };

        auto const old_flags = flags();
        // Other may not trigger an operation that conflicts with the current
        // flags.
        auto const conflict_mask = conflict_mask_table[flags()];
        
        if ((other.flags() & conflict_mask) == 0) {
            v |= other.flags();

            if (other.emit_token()) {
                set_kind(other.kind());
            }

            set_next_state(other.next_state());
            return flags() != old_flags;

        } else {
            return false;
        }
    }
};


constexpr void tokenizer_table_init_any(
    std::span<tokenizer_instruction, 256> table, tokenizer_state next_state, char const *flags, token::kind_type token_kind = token::kind_type::nil)
{
    for (auto c = 0uz; c != 256; ++c) {
        table[c] = {next_state, flags, token_kind};
    }
}

constexpr void tokenizer_table_init_any(
    std::span<tokenizer_instruction, 256> table, tokenizer_state next_state, char const *flags, char simple)
{
    return tokenizer_table_init_any(table, next_state, flags, static_cast<token::kind_type>(simple));
}

constexpr void tokenizer_table_init_idle(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::error, "S+");

    table['\0'] = {tokenizer_state::idle, "!"};

    table[' '] = {tokenizer_state::idle, "+"};
    table['\t'] = {tokenizer_state::idle, "+"};
    table['\f'] = {tokenizer_state::line_start, "+"};
    table['\r'] = {tokenizer_state::line_start, "+"};
    table['\n'] = {tokenizer_state::line_start, "+"};

    table['0'] = {tokenizer_state::integer_0, "S+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "S+"};
    }
    table['+'] = {tokenizer_state::plus_minus, "S+"};
    table['-'] = {tokenizer_state::plus_minus, "S+"};
    table['/'] = {tokenizer_state::slash, "S+"};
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

    table['('] = {tokenizer_state::punctuation, "S+"};
    table[')'] = {tokenizer_state::punctuation, "S+"};
    table['['] = {tokenizer_state::punctuation, "S+"};
    table[']'] = {tokenizer_state::punctuation, "S+"};
    table['{'] = {tokenizer_state::punctuation, "S+"};
    table['}'] = {tokenizer_state::punctuation, "S+"};
    table[','] = {tokenizer_state::punctuation, "S+"};
    table[';'] = {tokenizer_state::punctuation, "S+"};

    table['"'] = {tokenizer_state::double_quoted_string, "S+"};
    table['`'] = {tokenizer_state::backtick_quoted_string, "S+"};
    table['\''] = {tokenizer_state::single_quoted_string, "S+"};

    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }
    table['_'] = {tokenizer_state::identifier, "S+"};
    table['$'] = {tokenizer_state::identifier, "S+"};
    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenizer_state::identifier, "S+"};
    }
}

constexpr void tokenizer_table_init_error(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::error);
}

constexpr void tokenizer_table_init_line_start(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "");

    table[' '] = {tokenizer_state::line_start, "+"};
    table['\t'] = {tokenizer_state::line_start, "+"};
    table['\f'] = {tokenizer_state::line_start, "+"};
    table['\r'] = {tokenizer_state::line_start, "+"};
    table['\n'] = {tokenizer_state::line_start, "+"};

    table['#'] = {tokenizer_state::directive, "S+"};
}

constexpr void tokenizer_table_init_directive(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "+");

    table['\f'] = {tokenizer_state::idle, "D", token::kind_type::directive};
    table['\r'] = {tokenizer_state::idle, "D", token::kind_type::directive};
    table['\n'] = {tokenizer_state::idle, "D", token::kind_type::directive};
}

constexpr void tokenizer_table_init_punctuation(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "KE");
}

constexpr void tokenizer_table_init_plus_minus(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::op);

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
}

constexpr void tokenizer_table_init_slash(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::op);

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

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
    table['*'] = {tokenizer_state::doc_comment, "+"};
}


constexpr void tokenizer_table_init_block_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
    table['*'] = {tokenizer_state::block_comment_star, "+"};
}

constexpr void tokenizer_table_init_block_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
    table['/'] = {tokenizer_state::idle, "+"};
}

constexpr void tokenizer_table_init_doc_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
    table['*'] = {tokenizer_state::doc_comment_star, "+"};
}

constexpr void tokenizer_table_init_doc_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
    table['/'] = {tokenizer_state::doc_comment_end, "+"};
}

constexpr void tokenizer_table_init_doc_comment_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::doc_comment);
}

constexpr void tokenizer_table_init_op(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::op);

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
}

constexpr void tokenizer_table_init_integer_0(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::integer);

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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::integer);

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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::integer);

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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::integer);

    for (auto c = '0'; c <= '7'; ++c) {
        table[c] = {tokenizer_state::integer_oct, "+"};
    }
    table['\''] = {tokenizer_state::integer_oct, "+"};
}

constexpr void tokenizer_table_init_integer_bin(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::integer);

    table['0'] = {tokenizer_state::integer_bin, "+"};
    table['1'] = {tokenizer_state::integer_bin, "+"};
    table['\''] = {tokenizer_state::integer_bin, "+"};
}

constexpr void tokenizer_table_init_floating_point_dec(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_dec, "+"};
    }
    table['e'] = {tokenizer_state::floating_point_exp_dec, "+"};
    table['E'] = {tokenizer_state::floating_point_exp_dec, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_dec(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    }
    table['+'] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    table['-'] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
}

constexpr void tokenizer_table_init_floating_point_exp_dec_continue(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

    for (auto c = '0'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::floating_point_exp_dec_continue, "+"};
    }
}

constexpr void tokenizer_table_init_floating_point_hex(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::floating_point);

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

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::double_quoted_string);
}

constexpr void tokenizer_table_init_single_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::single_quoted_string, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::single_quoted_string);
}

constexpr void tokenizer_table_init_backtick_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::backtick_quoted_string, "+");

    table['\0'] = { tokenizer_state::idle, "E", token::kind_type::unexpected_eof_error};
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
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::backtick_quoted_string);
}

constexpr void tokenizer_table_init_identifier(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::identifier);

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
}

constexpr auto tokenizer_table_subspan(std::span<tokenizer_instruction, tokenizer_table_size> table, tokenizer_state state)
{
    return std::span<tokenizer_instruction, 256>(table.data() + static_cast<size_t>(state) * 256, 256);
}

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
    auto made_changes = false;
    do {
        made_changes = false;
        for (auto state = uint16_t{0}; state != tokenizer_state_size; ++state) {
            for (auto c = uint16_t{0}; c != 0x100; ++c) {
                auto &instruction = table[state | c];
                auto &next_instruction = table[instruction.next_state() | c];

                made_changes |= instruction.merge(next_instruction);
            }
        }

    } while (made_changes);
}

constexpr auto tokenizer_table_init()
{
    auto table = std::array<tokenizer_instruction, tokenizer_table_size>{};
#define X(name) tokenizer_table_init_##name(tokenizer_table_subspan(table, tokenizer_state::name));

    X(idle)
    X(error)
    X(line_start)
    X(directive)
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
    X(op)
#undef X

    if (not tokenizer_table_check(table)) {
        throw std::runtime_error("Tokenizer table check failed");
    }

    tokenizer_table_init_optimize(table);
    return table;
}

constexpr static auto tokenizer_table = tokenizer_table_init();

} // namespace detail

struct tokenize_result {
    /** The vector of tokens extracted from the input string.
     */
    std::vector<token> tokens;

    /** Offsets of the start of the directive in the input string.
     */
    std::vector<uint32_t> directive_offsets;
};

/** Tokenizes a string into a vector of tokens.
 *
 * The tokenization is done in a single pass, and the tokens are returned in the
 * order they appear in the string.
 *
 * @param s The string to tokenize.
 * @param token_ratio The ratio of the string length to the number of tokens.
 *                    This is used to estimate the number of tokens to allocate
 *                    for the vector. The default value is 0.25, which means
 *                    that the vector will be allocated with a size of 25% of
 *                    the string length.
 * @return A `tokenize_result` containing the vector of tokens and directive offsets.
 */
[[nodiscard]] constexpr tokenize_result tokenize(std::u8string_view s, double token_ratio = 0.25)
{
    assert(s.size() < 0x1'0000'0000);

    auto result = tokenize_result{};

    // Manage token storage and capacity to skip expensive std::vector::push_back calls.
    // Reduce register pressure by storing token size and capacity in a single variable.
    auto token_size_cap = static_cast<size_t>(s.size() * token_ratio) << 32;
    result.tokens.resize(token_size_cap >> 32);

    auto state = uint16_t{0};
    auto i = 0uz;
    auto size = s.size();
    auto data = s.data();
    auto token_start = i;
    while (true) {
        auto const table_index = [=]{
            if (i < size) [[likely]] {
                auto const c = data[i];
                return static_cast<uint16_t>(state | c);
            } else {
                return static_cast<uint16_t>(state);
            }
        }();

        auto const instruction = detail::tokenizer_table[table_index];

        if (instruction.unlikely_operation()) [[unlikely]] {
            if (instruction.emit_token()) {
                auto t = token{};

                assert(token_start < 0x1'0000'0000);
                t.set_offset(token_start);

                auto const size = i - token_start;
                assert(size >= 0 and size < 0x100'0000); // Ensure size fits in a 24-bit unsigned integer
                t.set_size(size);

                if (instruction.kind_from_char()) {
                    t.set_kind(static_cast<token::kind_type>(data[token_start]));
                } else {
                    t.set_kind(instruction.kind());
                }

                if (static_cast<uint32_t>(token_size_cap) != (token_size_cap >> 32)) [[likely]] {
                    result.tokens[static_cast<uint32_t>(token_size_cap)] = t;
                    ++token_size_cap;

                } else {
                    // If we reach here, it means the token storage is full and we need to expand it.
                    // Use normal std::vector::push_back() to naturally expand the storage.
                    assert(result.tokens.size() == static_cast<uint32_t>(token_size_cap));
                    result.tokens.push_back(t);

                    // Update the token capacity and resize the storage accordingly.
                    token_size_cap = (result.tokens.capacity() << 32) | result.tokens.size();
                    result.tokens.resize(result.tokens.capacity());
                }
            }

            if (instruction.directive()) {
                assert(i < 0x1'0000'0000);

                result.directive_offsets.push_back(i);
            }

            if (instruction.start_token()) {
                token_start = i;
            }

            if (instruction.eof()) {
                // Trim any excess capacity before returning
                result.tokens.resize(static_cast<uint32_t>(token_size_cap));
                return result;
            }
        }

        // Advance is done after emitting, so that the idle table can be merged
        // in the other tables.
        if (instruction.advance()) {
            ++i;
        }

        state = instruction.next_state();
    }
}

[[nodiscard]] constexpr tokenize_result tokenize(std::string_view s, double token_ratio = 0.25)
{
    auto const s8 = std::u8string_view(reinterpret_cast<char8_t const *>(s.data()), s.size());
    return tokenize(s8, token_ratio);
}

}
