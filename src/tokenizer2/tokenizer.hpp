
#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <stdexcept>
#include <cassert>
#include "token.hpp"

namespace hk {

namespace detail {

enum tokenizer_state : uint8_t {
    idle,
    merge_white_space,
    error,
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
    _operator,
    tokenizer_state_count
};

static_assert(static_cast<size_t>(tokenizer_state::tokenizer_state_count) < 64, "tokenizer_state must fit in 6 bits");

struct tokenizer_instruction {
    uint8_t _next_state : 6;
    uint8_t _emit_token : 1;
    uint8_t _advance : 1;
    uint8_t _token_kind;

    constexpr tokenizer_instruction() : _next_state(0), _emit_token(0), _advance(0), _token_kind(0)  {}

    constexpr tokenizer_instruction(tokenizer_state next_state, char const *flags = "", token::kind_type token_kind = token::kind_type::nil) :
        _next_state(static_cast<uint8_t>(next_state)),
        _emit_token(0),
        _advance(0),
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
                default:
                    throw std::invalid_argument("Invalid flag character");
            }
        }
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

    [[nodiscard]] constexpr token::kind_type token_kind() const
    {
        return static_cast<token::kind_type>(_token_kind);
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
    tokenizer_table_init_any(table, tokenizer_state::error, "+");

    table[' '] = {tokenizer_state::merge_white_space, "+"};
    table['\t'] = {tokenizer_state::merge_white_space, "+"};
    table['\f'] = {tokenizer_state::merge_white_space, "+"};
    table['\r'] = {tokenizer_state::merge_white_space, "+"};
    table['\n'] = {tokenizer_state::merge_white_space, "+"};

    table['0'] = {tokenizer_state::integer_0, "+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "+"};
    }
    table['+'] = {tokenizer_state::plus_minus, "+"};
    table['-'] = {tokenizer_state::plus_minus, "+"};
    table['*'] = {tokenizer_state::_operator, "+"};
    table['/'] = {tokenizer_state::_operator, "+"};
    table['%'] = {tokenizer_state::_operator, "+"};
    table['^'] = {tokenizer_state::_operator, "+"};
    table['&'] = {tokenizer_state::_operator, "+"};
    table['|'] = {tokenizer_state::_operator, "+"};
    table['~'] = {tokenizer_state::_operator, "+"};
    table['!'] = {tokenizer_state::_operator, "+"};
    table['='] = {tokenizer_state::_operator, "+"};
    table['<'] = {tokenizer_state::_operator, "+"};
    table['>'] = {tokenizer_state::_operator, "+"};
    table['?'] = {tokenizer_state::_operator, "+"};
    table[':'] = {tokenizer_state::_operator, "+"};
    table['.'] = {tokenizer_state::_operator, "+"};
    table['@'] = {tokenizer_state::_operator, "+"};
    table['#'] = {tokenizer_state::_operator, "+"};

    table['('] = {tokenizer_state::punctuation, "+"};
    table[')'] = {tokenizer_state::punctuation, "+"};
    table['['] = {tokenizer_state::punctuation, "+"};
    table[']'] = {tokenizer_state::punctuation, "+"};
    table['{'] = {tokenizer_state::punctuation, "+"};
    table['}'] = {tokenizer_state::punctuation, "+"};
    table[','] = {tokenizer_state::punctuation, "+"};
    table[';'] = {tokenizer_state::punctuation, "+"};

    table['"'] = {tokenizer_state::double_quoted_string, "+"};
    table['`'] = {tokenizer_state::backtick_quoted_string, "+"};
    table['\''] = {tokenizer_state::single_quoted_string, "+"};

    for (auto c = 'A'; c <= 'Z'; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
    for (auto c = 'a'; c <= 'z'; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
    table['_'] = {tokenizer_state::identifier, "+"};
    table['$'] = {tokenizer_state::identifier, "+"};
    for (auto c = 0x80; c <= 0xFF; ++c) {
        table[c] = {tokenizer_state::identifier, "+"};
    }
}

constexpr void tokenizer_table_init_merge_white_space(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", static_cast<token::kind_type>(' '));

    table[' '] = {tokenizer_state::merge_white_space, "+"};
    table['\t'] = {tokenizer_state::merge_white_space, "+"};
    table['\f'] = {tokenizer_state::merge_white_space, "+"};
    table['\r'] = {tokenizer_state::merge_white_space, "+"};
    table['\n'] = {tokenizer_state::merge_white_space, "+"};
}

constexpr void tokenizer_table_init_error(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::error);
}

constexpr void tokenizer_table_init_punctuation(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E");
}

constexpr void tokenizer_table_init_plus_minus(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::_operator);

    table['0'] = {tokenizer_state::integer_0, "+"};
    for (auto c = '1'; c <= '9'; ++c) {
        table[c] = {tokenizer_state::integer_dec, "+"};
    }

    table['+'] = {tokenizer_state::_operator, "+"};
    table['-'] = {tokenizer_state::_operator, "+"};
    table['*'] = {tokenizer_state::_operator, "+"};
    table['/'] = {tokenizer_state::_operator, "+"};
    table['%'] = {tokenizer_state::_operator, "+"};
    table['^'] = {tokenizer_state::_operator, "+"};
    table['&'] = {tokenizer_state::_operator, "+"};
    table['|'] = {tokenizer_state::_operator, "+"};
    table['~'] = {tokenizer_state::_operator, "+"};
    table['!'] = {tokenizer_state::_operator, "+"};
    table['='] = {tokenizer_state::_operator, "+"};
    table['<'] = {tokenizer_state::_operator, "+"};
    table['>'] = {tokenizer_state::_operator, "+"};
    table['?'] = {tokenizer_state::_operator, "+"};
    table[':'] = {tokenizer_state::_operator, "+"};
    table['.'] = {tokenizer_state::_operator, "+"};
    table['@'] = {tokenizer_state::_operator, "+"};
    table['#'] = {tokenizer_state::_operator, "+"};
}

constexpr void tokenizer_table_init_operator(std::span<tokenizer_instruction, 256> table)
{
    tokenizer_table_init_any(table, tokenizer_state::idle, "E", token::kind_type::_operator);

    table['+'] = {tokenizer_state::_operator, "+"};
    table['-'] = {tokenizer_state::_operator, "+"};
    table['*'] = {tokenizer_state::_operator, "+"};
    table['/'] = {tokenizer_state::_operator, "+"};
    table['%'] = {tokenizer_state::_operator, "+"};
    table['^'] = {tokenizer_state::_operator, "+"};
    table['&'] = {tokenizer_state::_operator, "+"};
    table['|'] = {tokenizer_state::_operator, "+"};
    table['~'] = {tokenizer_state::_operator, "+"};
    table['!'] = {tokenizer_state::_operator, "+"};
    table['='] = {tokenizer_state::_operator, "+"};
    table['<'] = {tokenizer_state::_operator, "+"};
    table['>'] = {tokenizer_state::_operator, "+"};
    table['?'] = {tokenizer_state::_operator, "+"};
    table[':'] = {tokenizer_state::_operator, "+"};
    table['.'] = {tokenizer_state::_operator, "+"};
    table['@'] = {tokenizer_state::_operator, "+"};
    table['#'] = {tokenizer_state::_operator, "+"};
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

    

    return num_changes;
}

constexpr auto tokenizer_table_init()
{
    auto table = std::array<tokenizer_instruction, static_cast<size_t>(tokenizer_state::tokenizer_state_count) * 256>{};
    tokenizer_table_init_idle(tokenizer_table_subspan(table, tokenizer_state::idle));
    tokenizer_table_init_error(tokenizer_table_subspan(table, tokenizer_state::error));
    tokenizer_table_init_punctuation(tokenizer_table_subspan(table, tokenizer_state::punctuation));
    tokenizer_table_init_double_quoted_string(tokenizer_table_subspan(table, tokenizer_state::double_quoted_string));
    tokenizer_table_init_double_quoted_string_escape(tokenizer_table_subspan(table, tokenizer_state::double_quoted_string_escape));
    tokenizer_table_init_double_quoted_string_end(tokenizer_table_subspan(table, tokenizer_state::double_quoted_string_end));
    tokenizer_table_init_single_quoted_string(tokenizer_table_subspan(table, tokenizer_state::single_quoted_string));
    tokenizer_table_init_single_quoted_string_escape(tokenizer_table_subspan(table, tokenizer_state::single_quoted_string_escape));
    tokenizer_table_init_single_quoted_string_end(tokenizer_table_subspan(table, tokenizer_state::single_quoted_string_end));
    tokenizer_table_init_backtick_quoted_string(tokenizer_table_subspan(table, tokenizer_state::backtick_quoted_string));
    tokenizer_table_init_backtick_quoted_string_escape(tokenizer_table_subspan(table, tokenizer_state::backtick_quoted_string_escape));
    tokenizer_table_init_backtick_quoted_string_end(tokenizer_table_subspan(table, tokenizer_state::backtick_quoted_string_end));
    tokenizer_table_init_identifier(tokenizer_table_subspan(table, tokenizer_state::identifier));
    tokenizer_table_init_plus_minus(tokenizer_table_subspan(table, tokenizer_state::plus_minus));
    tokenizer_table_init_integer_0(tokenizer_table_subspan(table, tokenizer_state::integer_0));
    tokenizer_table_init_integer_dec(tokenizer_table_subspan(table, tokenizer_state::integer_dec));
    tokenizer_table_init_integer_hex(tokenizer_table_subspan(table, tokenizer_state::integer_hex));
    tokenizer_table_init_integer_oct(tokenizer_table_subspan(table, tokenizer_state::integer_oct));
    tokenizer_table_init_integer_bin(tokenizer_table_subspan(table, tokenizer_state::integer_bin));
    tokenizer_table_init_floating_point_dec(tokenizer_table_subspan(table, tokenizer_state::floating_point_dec));
    tokenizer_table_init_floating_point_exp_dec(tokenizer_table_subspan(table, tokenizer_state::floating_point_exp_dec));
    tokenizer_table_init_floating_point_exp_dec_continue(tokenizer_table_subspan(table, tokenizer_state::floating_point_exp_dec_continue));
    tokenizer_table_init_floating_point_hex(tokenizer_table_subspan(table, tokenizer_state::floating_point_hex));
    tokenizer_table_init_floating_point_exp_hex(tokenizer_table_subspan(table, tokenizer_state::floating_point_exp_hex));
    tokenizer_table_init_floating_point_exp_hex_continue(tokenizer_table_subspan(table, tokenizer_state::floating_point_exp_hex_continue));
    tokenizer_table_init_operator(tokenizer_table_subspan(table, tokenizer_state::_operator));

    auto num_changes = 0uz;
    do {
        num_changes = tokenizer_table_init_optimize(table);
    } while (num_changes != 0);

    return table;
}

constexpr static auto tokenizer_table = tokenizer_table_init();

}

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
 */
[[nodiscard]] constexpr std::vector<token> tokenize(std::string_view s, double token_ratio = 0.25, size_t lookahead = 0)
{
    auto out = std::vector<token>();
    out.reserve(static_cast<size_t>(s.size() * token_ratio));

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
                out.emplace_back(static_cast<token::kind_type>(c), 1, token_start);
                break;

            case static_cast<token::kind_type>(' '):
                // Whitespace is dropped.
                break;

            default:
                out.emplace_back(kind, i - token_start, token_start);
            }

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
        out.emplace_back(token::kind_type::nil, 0, i);
    }
    out.shrink_to_fit();
    return out;
}

}
