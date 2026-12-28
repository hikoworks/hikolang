
#include "line_table.hpp"
#include "unescape_string_literal.hpp"
#include <algorithm>

namespace hk {

[[nodiscard]] line_table::line_info line_table::find(size_t offset) const
{
    auto const it = std::upper_bound(_v.begin(), _v.end(), offset, [](auto const &a, auto const &b) {
        return a < b.offset;
    });
    assert(it != _v.begin());

    return *(it - 1);
}

void line_table::add_line(size_t offset, size_t source_line_nr)
{
    assert(_v.empty() or _v.back().offset < offset);
    _v.emplace_back(offset, source_line_nr, 0uz, hk::interned_string{});
}

void line_table::add_line(size_t offset, size_t origin_line_nr, hk::interned_string origin_path)
{
    auto const it = std::lower_bound(_v.begin(), _v.end(), offset, [](auto const &a, auto const &b) {
        return a.offset < b;
    });

    assert(it != _v.end() and it->offset == offset);
    it->origin_line_nr = origin_line_nr;
    it->origin_path = origin_path;
    it->has_origin_line = true;
}

void line_table::add_lines(std::string_view text)
{
    auto line_nr = 0uz;
    add_line(0, line_nr++);
    for (auto i = 0uz; i != text.size(); ++i) {
        if (text[i] == '\r' and (i + 1) < text.size() and text[i + 1] == '\n') {
            continue;

        } else if (text[i] == '\n' or text[i] == '\r' or text[i] == '\v' or text[i] == '\f') {
            add_line(i + 1, line_nr++);
        }
    }
}

void line_table::add_lines(std::string_view text, std::vector<token> &tokens, std::filesystem::path const &path)
{
    auto dir = path;
    dir.remove_filename();

    auto start_of_line = true;
    for (auto it = tokens.begin(); it != tokens.end() and *it != '\0'; ++it) {
        auto const remaining = tokens.end() - it;
        if (start_of_line and remaining >= 4 and it[0] == token::kind_type::op and it[0].string_view(text) == "#" and
            it[1].is_id(text, "line") and
            it[2] == token::kind_type::integer) {
            auto const line_nr = it[2].to_ull(text);
            if (not line_nr) {
                it[2].set_kind(token::kind_type::line_directive_missing_line_number_error);
                start_of_line = false;
                continue;
            }
            if (it[3] == token::kind_type::double_quoted_string and remaining >= 5 and it[4] == '\n') {
                auto const file_name = it[3].unquoted_string_view(text);
                auto const unescaped = unescape_string_literal(file_name);
                if (not unescaped) {
                    it[3].set_kind(token::kind_type::line_directive_invalid_file_name_error);
                    it[3].set_offset(file_name.data() - text.data() + unescaped.error().offset);
                    it[3].set_size(unescaped.error().size);
                    start_of_line = false;
                    continue;
                }
                auto path = dir / *unescaped;
                path = path.lexically_normal();
                add_line(it[4].end_offset(), *line_nr, path.string());

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);
                it[3].set_kind(token::kind_type::deleted);

            } else if (it[3] == '\n') {
                add_line(it[3].end_offset(), *line_nr, {});

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);
            }
        }

        start_of_line = *it == '\n';
    }
}

void line_table::finalize()
{
    auto path = hk::interned_string{};
    auto line_nr = 0uz;
    for (auto it = _v.begin(); it != _v.end(); ++it) {
        if (it->has_origin_line) {
            if (not it->origin_path.empty()) {
                path = it->origin_path;
            }
            line_nr = it->origin_line_nr;

        } else {
            it->origin_line_nr = ++line_nr;
        }
        it->origin_path = path;
    }
}


}
