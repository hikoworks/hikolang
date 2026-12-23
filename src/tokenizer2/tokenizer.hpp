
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


/**
 * Tokenizes the input text into a sequence of tokens and builds a line table.
 *
 * @param path The path of the source file.
 * @param input The input text to tokenize.
 * @return A pair containing the vector of tokens and the corresponding line table.
 */
[[nodiscard]] std::pair<std::vector<token>, line_table> tokenizer(hk::interned_string path, std::string_view input);


}
