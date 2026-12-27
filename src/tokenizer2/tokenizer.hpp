
#pragma once

#include <vector>
#include <string_view>
#include <filesystem>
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
[[nodiscard]] std::pair<std::vector<token>, line_table> tokenizer(std::filesystem::path const &path, std::string_view input);


}
