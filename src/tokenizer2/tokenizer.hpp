
#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <stdexcept>
#include <cassert>
#include <utility>
#include "token.hpp"

namespace hk {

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


struct tokenizer_instruction {
    uint8_t _emit_token : 1;
    uint8_t _advance : 1;
    uint8_t _start_token : 1;
    uint8_t _next_state;
    uint8_t _token_kind;

    constexpr tokenizer_instruction() : _next_state(0), _emit_token(0), _advance(0), _start_token(0), _token_kind(0)  {}

    constexpr tokenizer_instruction(tokenizer_state next_state, char const *flags = "", token::kind_type token_kind = token::kind_type::nil) :
        _next_state(static_cast<uint8_t>(next_state)),
        _emit_token(0),
        _advance(0),
        _start_token(0),
        _token_kind(static_cast<uint8_t>(token_kind))
    {
        for (auto i = 0uz; flags[i] != '\0'; ++i) {
            auto c = flags[i];
            switch (c) {
                case 'E':
                    _emit_token = 1;
                    break;
                case '+':
                    _advance = 1;
                    break;
                case 'S':
                    _start_token = 1;
                    break;
                default:
                    throw std::invalid_argument("Invalid flag character");
            }
        }
    }

    [[nodiscard]] constexpr bool empty() const
    {
        return _emit_token == 0 and _advance == 0 and _start_token == 0 and _next_state == 0 and _token_kind == 0;
    }

    [[nodiscard]] constexpr tokenizer_state next_state() const
    {
        return static_cast<tokenizer_state>(_next_state);
    }

    [[nodiscard]] constexpr bool emit_token() const
    {
        return static_cast<bool>(_emit_token);
    }

    [[nodiscard]] constexpr bool advance() const
    {
        return static_cast<bool>(_advance);
    }

    [[nodiscard]] constexpr bool start_token() const
    {
        return static_cast<bool>(_start_token);
    }

    [[nodiscard]] constexpr token::kind_type token_kind() const
    {
        return static_cast<token::kind_type>(_token_kind);
    }

    constexpr size_t merge(tokenizer_instruction const &other) {
        auto changes = size_t{0};
        assert(not other._emit_token);
        assert(not _advance);

        {
            auto tmp = _advance;
            _advance |= other._advance;
            changes += static_cast<size_t>(_advance != tmp);
        }

        {
            auto tmp = _emit_token;
            _emit_token |= other._emit_token;
            changes += static_cast<size_t>(_emit_token != tmp);
        }

        {
            auto tmp = _start_token;
            _start_token |= other._start_token;
            changes += static_cast<size_t>(_start_token != tmp);
        }

        {
            auto tmp = _next_state;
            _next_state = other._next_state;
            changes += static_cast<size_t>(_next_state != tmp);
        }

        {
            auto tmp = _token_kind;
            _token_kind = other._token_kind;
            changes += static_cast<size_t>(_token_kind != tmp);
        }

        return changes;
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
    table['/'] = {tokenizer_state::op, "S+"};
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

    table['\f'] = {tokenizer_state::idle, "E", token::kind_type::directive};
    table['\r'] = {tokenizer_state::idle, "E", token::kind_type::directive};
    table['\n'] = {tokenizer_state::idle, "E", token::kind_type::directive};
}

constexpr void tokenizer_table_init_punctuation(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::nil);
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

    table['\f'] = {tokenizer_state::idle, "+"};
    table['\n'] = {tokenizer_state::idle, "+"};
    table['\r'] = {tokenizer_state::idle, "+"};
}

constexpr void tokenizer_table_init_slash_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['*'] = {tokenizer_state::doc_comment, "+"};
}


constexpr void tokenizer_table_init_block_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['*'] = {tokenizer_state::block_comment_star, "+"};
}

constexpr void tokenizer_table_init_block_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::block_comment, "+");

    table['/'] = {tokenizer_state::idle, "+"};
}

constexpr void tokenizer_table_init_doc_comment(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

    table['*'] = {tokenizer_state::doc_comment_star, "+"};
}

constexpr void tokenizer_table_init_doc_comment_star(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::doc_comment, "+");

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

    table['"'] = {tokenizer_state::double_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::double_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_double_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::double_quoted_string, "+");
}

constexpr void tokenizer_table_init_double_quoted_string_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::double_quoted_string);
}

constexpr void tokenizer_table_init_single_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::single_quoted_string, "+");

    table['\''] = {tokenizer_state::single_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::single_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_single_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::single_quoted_string, "+");
}

constexpr void tokenizer_table_init_single_quoted_string_end(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::single_quoted_string);
}

constexpr void tokenizer_table_init_backtick_quoted_string(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::backtick_quoted_string, "+");

    table['`'] = {tokenizer_state::backtick_quoted_string_end, "+"};
    table['\\'] = {tokenizer_state::backtick_quoted_string_escape, "+"};
}

constexpr void tokenizer_table_init_backtick_quoted_string_escape(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::backtick_quoted_string, "+");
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

constexpr auto tokenizer_table_subspan(std::span<tokenizer_instruction, static_cast<size_t>(tokenizer_state::tokenizer_state_count) * 256> table, tokenizer_state state)
{
    return std::span<tokenizer_instruction, 256>(table.data() + static_cast<size_t>(state) * 256, 256);
}

constexpr auto tokenizer_table_init_optimize(std::span<tokenizer_instruction, static_cast<size_t>(tokenizer_state::tokenizer_state_count) * 256> table)
{
    auto num_changes = 0uz;

    for (auto state = uint16_t{0}; state != static_cast<uint16_t>(tokenizer_state::tokenizer_state_count); ++state) {
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = table[(state << 8) | c];
            auto &next_instruction = table[(static_cast<uint16_t>(instruction.next_state()) << 8) | c];

            if (not instruction.advance() and not next_instruction.emit_token()) {
                num_changes += instruction.merge(next_instruction);
            }
        }
    }

    return num_changes;
}

constexpr auto tokenizer_table_init()
{
    auto table = std::array<tokenizer_instruction, static_cast<size_t>(tokenizer_state::tokenizer_state_count) * 256>{};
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

    for (auto state = uint16_t{0}; state != static_cast<uint16_t>(tokenizer_state::tokenizer_state_count); ++state) {
        auto empty = true;
        for (auto c = uint16_t{0}; c != 0x100; ++c) {
            auto &instruction = detail::tokenizer_table[(state << 8) | c];
            if (not instruction.empty()) {
                empty = false;
                break;
            }
        }

        if (empty) {
            throw std::runtime_error("Empty tokenizer state detected");
        }
    }

    auto num_changes = 0uz;
    do {
        num_changes = tokenizer_table_init_optimize(table);
    } while (num_changes != 0);

    return table;
}

constexpr static auto tokenizer_table = tokenizer_table_init();

}

struct tokenize_result {
    std::vector<token> tokens;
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
 * @param lookahead The number of eof token to append to the end of the vector.
 *                  This is used to allow for lookahead in the parser. The
 *                  default value is 0, which means that no eof tokens will be
 *                  appended.
 * @return A `tokenize_result` containing the vector of tokens and directive offsets.
 */
[[nodiscard]] constexpr tokenize_result tokenize(std::string_view s, double token_ratio = 0.25, size_t lookahead = 0)
{
    auto result = tokenize_result{};
    result.tokens.reserve(static_cast<size_t>(s.size() * token_ratio));

    auto i = uint32_t{0};
    auto state = detail::tokenizer_state::idle;
    auto token_start = i;
    while (i != s.size()) {
        auto const c = s[i];
        auto const table_index = (static_cast<uint16_t>(state) << 8) | static_cast<uint16_t>(c);

        auto const &instruction = detail::tokenizer_table[table_index];

        if (instruction.emit_token()) {
            auto const kind = instruction.token_kind();

            switch (kind) {
            case static_cast<token::kind_type>('\0'):
                // Unknown token is extracted based on a single character token.
                assert(i - token_start == 1);
                result.tokens.emplace_back(static_cast<token::kind_type>(c), 1, token_start);
                break;

            case static_cast<token::kind_type>(' '):
                // Whitespace is dropped.
                break;

            case token::kind_type::directive:
                result.directive_offsets.push_back(token_start);
                break;

            default:
                result.tokens.emplace_back(kind, i - token_start, token_start);
            }
        }

        if (instruction.start_token()) {
            token_start = i;
        }

        // Advance is done after emitting, so that the idle table can be merged
        // in the other tables.
        if (instruction.advance()) {
            ++i;
        }

        state = instruction.next_state();
    }

    for (auto count = 0uz; count != lookahead; ++count) {
        result.tokens.emplace_back(token::kind_type::nil, 0, i);
    }
    result.tokens.shrink_to_fit();
    return result;
}

}
