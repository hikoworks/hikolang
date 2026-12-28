

#include "error_item.hpp"
#include <format>
#include <print>
#include <cassert>
#include <unicode/utf8.h>

namespace hk {

void error_item::print(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const
{
    println(stderr, "{}", to_string(lines, text, path));
}

[[nodiscard]] std::string error_item::to_string(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const
{
    if (_first == nullptr) {
        return std::format("{}: {} {}{}", path.string(), to_code(code()), code(),
            message().empty() ? std::string{} : std::format(": {}", message()));
    }

    auto const offset = static_cast<size_t>(_first - text.data());
    assert(offset <= text.size());
    auto const line = lines.find(offset);
    auto const line_end = text.find_first_of("\r\n\v\f", line.offset);
    auto const end = line_end == std::string_view::npos ? text.size() : line_end;
    auto const column_at = [&](size_t position) {
        auto column = 0uz;
        auto i = line.offset;
        auto const limit = std::min(position, end);
        while (i < limit) {
            auto c = UChar32{};
            U8_NEXT(text.data(), i, limit, c);
            column += c > 0xffff ? 2 : 1;
        }
        return column;
    };
    auto const column = column_at(offset);
    auto const filename = line.origin_path.empty() ? path.string() : std::string{line.origin_path.string()};
    auto r = std::format("{}:{}:{}: {} {}", filename, line.origin_line_nr, column + 1, to_code(code()), code());

    if (auto const m = message(); not m.empty()) {
        r += std::format(": {}", m);
    }

    r += std::format("\n{:5} | {}\n      | {}^", line.origin_line_nr, text.substr(line.offset, end - line.offset), std::string(column, ' '));
    if (_last != nullptr and _last > _first) {
        auto const last_offset = std::min(static_cast<size_t>(_last - text.data()), end);
        auto const last_column = column_at(last_offset);
        if (last_column > column + 1) {
            r += std::string(last_column - column - 1, '~');
        }
    }
    r += '\n';
    return r;
}

} // namespace hk