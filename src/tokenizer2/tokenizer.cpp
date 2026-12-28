
#include <algorithm>
#include "tokenizer.hpp"
#include "tokenize.hpp"
#include "line_table.hpp"
#include "insert_semicolons.hpp"

namespace hk2 {

std::pair<std::vector<token>, line_table> tokenizer(std::filesystem::path const &path, std::string_view text)
{
    // Reserve space for tokens to avoid frequent reallocations.
    auto tokens = std::vector<token>{};
    tokens.reserve(text.size() / 4 + 16);

    // Tokenize the input text into individual tokens.
    tokenize(text, tokens);

    // Append sentinel tokens to simplify parsing logic.
    for (auto i = 0uz; i != 9; ++i) {
        tokens.emplace_back('\0', 0, text.size());
    }

    // Build line table for the input and #line directives.
    auto lt = line_table{};
    lt.add_lines(text);
    lt.add_lines(text, tokens, path);
    lt.finalize();

    // Replace newlines with semicolons where appropriate. Other newlines are deleted.
    tokenize_insert_semicolons(tokens);

    // Remove all deleted tokens.
    std::erase_if(tokens, [](token const &t) {
        return t == token::kind_type::deleted;
    });
    tokens.shrink_to_fit();

    return {std::move(tokens), std::move(lt)};
}

}
