
#include "line_table.hpp"
#include "unescape_string_literal.hpp"
#include <algorithm>

namespace hk {

static void add_line(std::vector<line_table::line_info> &v, size_t offset, size_t source_line_nr)
{
    assert(v.empty() or v.back().offset < offset);
    v.emplace_back(offset, source_line_nr, 0uz, hk::interned_string{});
}

static void add_lines(std::vector<line_table::line_info> &v, std::string_view text)
{
    auto line_nr = 0uz;
    add_line(v, 0, line_nr++);
    for (auto i = 0uz; i != text.size(); ++i) {
        if (text[i] == '\r' and (i + 1) < text.size() and text[i + 1] == '\n') {
            continue;

        } else if (text[i] == '\n' or text[i] == '\r' or text[i] == '\v' or text[i] == '\f') {
            add_line(v, i + 1, line_nr++);
        }
    }
}

static void add_line(std::vector<line_table::line_info> &v, size_t offset, size_t origin_line_nr, hk::interned_string origin_path)
{
    auto const it = std::lower_bound(v.begin(), v.end(), offset, [](auto const &a, auto const &b) {
        return a.offset < b;
    });

    assert(it != v.end() and it->offset == offset);
    it->origin_line_nr = origin_line_nr;
    it->origin_path = origin_path;
    it->has_origin_line = true;
}

static void add_lines(std::vector<line_table::line_info> &v, std::string_view text, std::vector<token> &tokens, std::filesystem::path const &path)
{
    auto dir = path;
    dir.remove_filename();

    auto start_of_line = true;
    for (auto it = tokens.begin(); it != tokens.end() and *it != '\0'; ++it) {
        auto const remaining = tokens.end() - it;
        if (
            start_of_line and
            remaining >= 4 and
            it[0] == token::kind_type::op and
            it[0].string_view(text) == "#" and
            it[1].is_id(text, "line") and
            it[2] == token::kind_type::integer
        ) {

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
                add_line(v, it[4].end_offset(), *line_nr, path.string());

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);
                it[3].set_kind(token::kind_type::deleted);

            } else if (it[3] == '\n') {
                add_line(v, it[3].end_offset(), *line_nr, {});

                it[0].set_kind(token::kind_type::deleted);
                it[1].set_kind(token::kind_type::deleted);
                it[2].set_kind(token::kind_type::deleted);
            }
        }

        start_of_line = *it == '\n';
    }
}

static void finalize(std::vector<line_table::line_info> &v)
{
    auto path = hk::interned_string{};
    auto line_nr = 0uz;
    for (auto it = v.begin(); it != v.end(); ++it) {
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

line_table::line_table(std::filesystem::path const &path, std::string_view text, std::vector<token> &tokens)
{
    add_lines(_v, text);
    add_lines(_v, text, tokens, path);
    finalize(_v);
}

[[nodiscard]] line_table::location_type line_table::get(std::string_view text, size_t offset) const
{
    auto const info = find(offset);
    assert(info.offset <= offset);

    auto column_nr = 0uz;
    for (auto i = info.offset; i < offset; ++i) {
        auto const c = static_cast<char8_t>(text[i]);

        if ((c & 0xf8) == 0xf0) {
            // Language servers counts columns in UTF-16 code-units, so surrogate pairs take two columns.
            column_nr += 2;
        } else if ((c & 0xc0) == 0x80) {
            // Continuation byte, do not increment column number
        } else {
            // One UTF-16 code-unit, counts as one column
            column_nr += 1;
        }
    }

    return {column_nr, info.source_line_nr, info.origin_line_nr, info.origin_path};
}

[[nodiscard]] line_table::line_info line_table::find(size_t offset) const
{
    auto const it = std::upper_bound(_v.begin(), _v.end(), offset, [](auto const &a, auto const &b) {
        return a < b.offset;
    });
    assert(it != _v.begin());

    return *(it - 1);
}




}
