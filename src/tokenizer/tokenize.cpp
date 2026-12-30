
#include "tokenize.hpp"
#include "tokenize_fsm.hpp"
#include <utility>
#include <cstddef>
#include <gsl/gsl>

namespace hk {


[[clang::noinline]] static std::vector<token>::iterator tokenize_reserve_tokens(std::vector<token> &tokens)
{
    auto const old_size = tokens.size();

    // If we reach here, it means the token storage is full and we need to expand it.
    // Use normal std::vector::push_back() to naturally expand the storage.
    tokens.push_back(token{});

    // Expose the newly available capacity as writable elements. The caller
    // later trims this temporary size to the number of emitted tokens.
    tokens.resize(tokens.capacity());
    return tokens.begin() + gsl::narrow<ptrdiff_t>(old_size);
}


void tokenize(std::string_view s, std::vector<token> &tokens)
{
    tokens.resize(tokens.capacity());

    auto token_it = tokens.begin();
    auto state = static_cast<uint16_t>(static_cast<uint16_t>(tokenize_state::idle) << 8u);
    auto i = 0uz;
    auto size = s.size();
    auto data = s.data();
    auto token_start = i;
    while (true) {
        if (i < size and data[i] == '\0') [[unlikely]] {
            tokenize(s.substr(0, i), tokens);
            tokens.emplace_back(token::kind_type::unexpected_character_error, 1, i);
            return;
        }
        auto const table_index = [=]{
            if (i != size) [[likely]] {
                auto const c = static_cast<uint16_t>(static_cast<unsigned char>(data[i]));
                return static_cast<uint16_t>(state | c);

            } else {
                // NUL is supplied as the table byte once the input is exhausted, which
                // lets state-specific EOF transitions finish or diagnose a token.
                return static_cast<uint16_t>(state);
            }
        }();

        auto const instruction = tokenize_fsm[table_index];

        if (instruction.unlikely_operation()) [[unlikely]] {
            if (instruction.rewind_utf8()) {
                // Move the cursor back to the UTF-8 code point start.
                --i;
                while ((static_cast<unsigned char>(data[i]) & 0xc0u) == 0x80) { // NOLINT(readability-magic-numbers)
                    --i;
                }
            }

            if (instruction.emit_token()) {
                if (token_it == tokens.end()) [[unlikely]] {
                    token_it = tokenize_reserve_tokens(tokens);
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
                return;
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

[[nodiscard]] std::vector<token> tokenize(std::string_view s)
{
    std::vector<token> tokens;
    tokenize(s, tokens);
    return tokens;
}


}
