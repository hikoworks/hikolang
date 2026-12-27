
#pragma once

#include <vector>
#include <string_view>
#include "token.hpp"

namespace hk2 {

/** Tokenizes a string into a vector of tokens.
 *
 * The tokenization is done in a single pass, and the tokens are returned in the
 * order they appear in the string.
 * Token spans refer to byte offsets in the original input.
 *
 * @param s The string to tokenize.
 * @param tokens The vector to store the resulting tokens.
 */
void tokenize(std::string_view s, std::vector<token> &tokens);

[[nodiscard]] inline std::vector<token> tokenize(std::string_view s)
{
    std::vector<token> tokens;
    tokenize(s, tokens);
    return tokens;
}

}
