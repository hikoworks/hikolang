
#pragma once

#include <vector>
#include <string_view>
#include "line_table.hpp"
#include "token.hpp"

namespace hk {


/**
 * Tokenizes the input text into a sequence of tokens and builds a line table.
 *
 * @param input The input text to tokenize.
 * @return A pair containing the vector of tokens and the corresponding line table.
 */
[[nodiscard]] std::pair<std::vector<token>, line_table> tokenizer(std::string_view input);


}
