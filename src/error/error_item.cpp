

#include "error_item.hpp"
#include <format>
#include <print>
#include <cassert>

namespace hk {

void error_item::print(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const
{
    println(stderr, "{}", to_string(lines, text, path));
}

[[nodiscard]] std::string error_item::to_string(hk::line_table const& lines, std::string_view text, std::filesystem::path const& path) const
{
    auto const heading = [&] {
        auto result = std::format("{}: {}", _warning_keyword.empty() ? "error" : "warning", _message);
        if (not _warning_keyword.empty()) {
            result += std::format(" [{}]", _warning_keyword);
        }
        return result;
    }();
    auto const details = [&] {
        auto result = std::string{};
        if (not _explanation.empty()) {
            result += std::format("\n  {}", _explanation);
        }
        if (not _debug_information.empty()) {
            result += std::format("\n  debug: {}", _debug_information);
        }
        return result;
    }();
    if (_first == nullptr) {
        return std::format("{}: {}{}", path.string(), heading, details);
    }

    auto const offset = static_cast<size_t>(_first - text.data());
    assert(offset <= text.size());
    auto const line = lines.get(text, offset);
    auto line_start = offset;
    while (line_start > 0) {
        auto const previous = text[line_start - 1];
        if (previous == '\n' or previous == '\v' or previous == '\f' or
            (previous == '\r' and (line_start == text.size() or text[line_start] != '\n'))) {
            break;
        }
        --line_start;
    }
    auto const line_end = text.find_first_of("\r\n\v\f", line_start);
    auto const end = line_end == std::string_view::npos ? text.size() : line_end;
    auto const column = lines.get(text, std::min(offset, end)).column_nr;
    auto filename = path;
    if (not line.origin_path.empty()) {
        filename = (path.parent_path() / line.origin_path.string()).lexically_normal();
    }
    auto r = std::format("{}:{}:{}: {}", filename.string(), line.origin_line_nr, column + 1, heading);

    r += std::format("\n{:5} | {}\n      | {}^", line.origin_line_nr, text.substr(line_start, end - line_start), std::string(column, ' '));
    if (_last != nullptr and _last > _first) {
        auto const last_offset = std::min(static_cast<size_t>(_last - text.data()), end);
        auto const last_column = lines.get(text, last_offset).column_nr;
        if (last_column > column + 1) {
            r += std::string(last_column - column - 1, '~');
        }
    }
    r += details;
    r += '\n';
    return r;
}

} // namespace hk