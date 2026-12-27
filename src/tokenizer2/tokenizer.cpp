
#include <algorithm>
#include "tokenizer.hpp"
#include "tokenize.hpp"
#include "line_table.hpp"
#include "insert_semicolons.hpp"

namespace hk2 {

/** Add line information for each line in the given text.
 *
 * @param lt The line table to populate.
 * @param text The input text to analyze.
 */
static void add_lines(line_table &lt, std::string_view text)
{
    auto line_nr = 0uz;
    lt.add_line(0, line_nr++);
    for (auto i = 0uz; i != text.size(); ++i) {
        if (text[i] == '\r' and (i + 1) < text.size() and text[i + 1] == '\n') {
            continue;

        } else if (text[i] == '\n' or text[i] == '\r' or text[i] == '\v' or text[i] == '\f') {
            lt.add_line(i + 1, line_nr++);
        }
    }
}

static void add_lines(line_table &lt, std::string_view text, std::vector<token> &tokens, std::filesystem::path const &path)
{
    auto dir = path;
    dir.remove_filename();

    auto start_of_line = true;
    for (auto it = tokens.begin(); *it != '\0'; ++it) {
        if (start_of_line and it[0] == '#' and it[1].is_id(text, "line") and it[2] == token::kind_type::integer) {
            auto const optional_line_nr = it[2].to_ull(text);

            auto const line_nr = *optional_line_nr;

            if (it[3] == token::kind_type::double_quoted_string and it[4] == '\n') {
                auto path = dir / it[3].unquoted_string_view(text);
                path = path.lexically_normal();
                lt.add_line(it[4].end_offset(), line_nr, path.string());

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);
                it[3].set_kind(token::kind_type::deleted);

            } else if (it[3] == '\n') {
                lt.add_line(it[3].end_offset(), line_nr, {});

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);

            }
        }

        start_of_line = *it == '\n';
    }
}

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
    auto line_info = line_table{};
    add_lines(line_info, text);
    add_lines(line_info, text, tokens, path);
    line_info.finalize();

    // Replace newlines with semicolons where appropriate. Other newlines are deleted.
    tokenize_insert_semicolons(tokens);

    // Remove all deleted tokens.
    std::erase_if(tokens, [](token const &t) {
        return t == token::kind_type::deleted;
    });
    tokens.shrink_to_fit();

    return {std::move(tokens), std::move(line_info)};
}

}
