
#pragma once

#include <cstdint>
#include <stdexcept>
#include <bit>
#include "token.hpp"

namespace hk {

/** States used by the byte-oriented tokenize state machine.
 *
 * The transition table is indexed by the current state and input byte. States
 * ending in `_escape` consume one escaped byte, while the corresponding
 * `_end` states finish a quoted token. Numeric states distinguish radix and
 * exponent parsing; comment states track delimiters as they are recognized.
 * The zero byte is also used as the end-of-input sentinel by the scanner.
 */
enum tokenize_state : uint8_t {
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
    floating_point_dot,
    floating_point_dec,
    version_dot,
    version_minor_wildcard,
    version_minor_wildcard_dot,
    version_patch_wildcard,
    version,
    floating_point_exp_dec,
    floating_point_exp_dec_continue,
    floating_point_hex,
    floating_point_exp_hex,
    floating_point_exp_hex_continue,
    superscript_integer,
    superscript_integer_c2,
    superscript_integer_e2,
    superscript_integer_e2_81,
    c2,
    e2,
    e2_81,
    e2_op,
    e2_id,
    op,
    op_c2,
    op_e2,
    id_c2,
    id_e2,

    tokenize_state_count,
};

constexpr size_t tokenize_state_size = static_cast<size_t>(tokenize_state::tokenize_state_count);
// Every state has one transition for each possible byte value.
constexpr size_t tokenize_table_size = tokenize_state_size * 256;

/**
 * A tokenize instruction encodes the next state, flags, and token kind into a single 32-bit value.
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
struct tokenize_instruction {
    uint32_t v = 0;

    // order: emit, directive, start, eof, advance
    constexpr static uint32_t rewind_utf8_mask    = 0x0000'0001;
    constexpr static uint32_t emit_token_mask     = 0x0000'0002;
    constexpr static uint32_t kind_from_char_mask = 0x0000'0004; // Can only be set if emit_token is also set
    constexpr static uint32_t start_token_mask    = 0x0000'0008;
    constexpr static uint32_t eof_mask            = 0x0000'0010;
    constexpr static uint32_t advance_mask        = 0x0000'0020;


    constexpr tokenize_instruction() = default;

    /** Build an instruction from its destination state, compact flag string,
     * and optional token kind. Flag letters are decoded at compile time when
     * used to initialize the constexpr transition table.
     */
    constexpr tokenize_instruction(tokenize_state next_state, char const *flags = "", token::kind_type token_kind = token::kind_type::nil) :
        v(0)
    {
        // Next state is pre-shifted by 8 bits, ready to be combined with the character byte.
        v |= static_cast<uint32_t>(next_state) << 24u;
        v |= static_cast<uint32_t>(token_kind) << 8u;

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
        return static_cast<uint16_t>(v >> 16u);
    }

    constexpr void set_next_state(uint16_t s)
    {
        v = (v & 0x0000ffffu) | (static_cast<uint32_t>(s) << 16u);
    }

    [[nodiscard]] constexpr token::kind_type kind() const
    {
        return static_cast<token::kind_type>(static_cast<uint8_t>(v >> 8u));
    }

    constexpr void set_kind(token::kind_type k)
    {
        set_kind(static_cast<uint8_t>(k));
    }

    constexpr void set_kind(uint8_t c)
    {
        v = (v & 0xffff00ff) | (static_cast<uint32_t>(c) << 8u);
    }

    [[nodiscard]] constexpr uint8_t flags() const
    {
        return static_cast<uint8_t>(v);
    }

    
    /** Merge two instructions together and return if changes were made.
     *
     * We can merge two instructions together as long as the order of operations
     * is preserved.
     * 
     */
    constexpr bool merge(tokenize_instruction const &other) {
        auto const old_v = v;

        // Other may not trigger an operation that conflicts with the current
        // flags.
        auto const conflict_mask = [&]{
            if (flags() == 0) {
                return 0u;
            } else {
                return (static_cast<unsigned int>(std::bit_floor(flags())) << 1u) - 1u;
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

}
