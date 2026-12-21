
#include "line_table.hpp"
#include <cassert>

namespace hk2 {

struct parse_line_directive_result {
    size_t offset = 0;
    size_t line_nr = 0;
    std::string_view file_name = std::string_view{};
    std::vector<token>::iterator it = {};

    parse_line_directive_result(std::vector<token>::iterator it) :
        it(it)
    {}
};

[[nodiscard]] static parse_line_directive_result parse_next_line_directive(std::string_view s, std::vector<token>::iterator it)
{
    auto r = parse_line_directive_result{it};

    auto start_of_line = true;
    while (*it != '\0') {
        if (start_of_line and it[0] == '#' and it[1].string_view(s) == "line") {
            if (it[2].kind() != token::kind_type::integer) {
                it[0].set_kind(token::kind_type::line_directive_missing_line_number_error);
                it[0].set_size(it[1].offset() + it[1].size() - it[0].offset());
                it[1].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            if (auto tmp = it[2].to_ull(s)) {
                assert(*tmp != 0);
                r.line_nr = *tmp - 1;
            } else {
                it[0].set_kind(token::kind_type::line_directive_missing_line_number_error);
                it[0].set_size(it[1].offset() + it[1].size() - it[0].offset());
                it[1].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            if (it[3] == '\n') {
                it[0].set_kind('\x7f'); // Delete token.
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                r.offset = it[3].offset() + it[3].size();
                r.it = it + 4;
                return r;
            }

            if (it[3].kind() != token::kind_type::double_quoted_string) {
                it[0].set_kind(token::kind_type::line_directive_missing_file_name_error);
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                it[3].set_kind('\x7f'); // Delete token.
                return parse_line_directive_result{it};
            }

            r.file_name = it[3].unquoted_string_view(s);

            if (it[4] == '\n') {
                it[0].set_kind('\x7f'); // Delete token.
                it[1].set_kind('\x7f'); // Delete token.
                it[2].set_kind('\x7f'); // Delete token.
                it[3].set_kind('\x7f'); // Delete token.
                r.offset = it->offset() + it->size();
                r.it = it;
                return r;
            }

            it[0].set_kind(token::kind_type::line_directive_missing_line_feed_error);
            it[1].set_kind('\x7f'); // Delete token.
            it[2].set_kind('\x7f'); // Delete token.
            it[3].set_kind('\x7f'); // Delete token.
            return parse_line_directive_result{it};

        } else if (*it == '\n') {
            ++it;
            start_of_line = true;

        } else {
            start_of_line = false;
        }
    }

    return parse_line_directive_result{it};
}

[[nodiscard]] line_table::line_table(std::string_view s, std::vector<token> &tokens)
{
    assert(tokens.size() > 8);
    assert(tokens[tokens.size() - 1] == '\0');
    assert(tokens[tokens.size() - 2] == '\0');
    assert(tokens[tokens.size() - 3] == '\0');
    assert(tokens[tokens.size() - 4] == '\0');
    assert(tokens[tokens.size() - 5] == '\0');
    assert(tokens[tokens.size() - 6] == '\0');
    assert(tokens[tokens.size() - 7] == '\0');
    assert(tokens[tokens.size() - 8] == '\0');

    auto pnld_result = parse_next_line_directive(s, tokens.begin());
    auto i = 0uz;
    auto line_nr = 0uz;
    auto file_name = std::string_view{};

    // The first line starts at offset 0.
    _lines.emplace_back(i, line_nr, file_name);

    // Scan the source so line breaks inside comments are included as well.
    for (auto i = 0uz; i < s.size(); ++i) {
        auto const c = s[i];
        if (c != '\n' and c != '\f' and c != '\v' and c != '\r') {
            continue;
        }

        if (c == '\r' and i + 1 < s.size() and s[i + 1] == '\n') {
            ++i;
        }
        auto const next_line_offset = i + 1;
        ++line_nr;

        if (pnld_result.offset != 0 and next_line_offset == pnld_result.offset) {
            // Resync line number and file name using the line directive.
            line_nr = pnld_result.line_nr;
            if (not pnld_result.file_name.empty()) {
                file_name = pnld_result.file_name;
            }
            pnld_result = parse_next_line_directive(s, pnld_result.it);
        }

        _lines.emplace_back(next_line_offset, line_nr, file_name);
    }
}

}
