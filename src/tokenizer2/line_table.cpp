
#include "line_table.hpp"
#include <algorithm>

namespace hk2 {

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
}

void line_table::finalize()
{
    auto path = hk::interned_string{};
    auto line_nr = 0uz;
    for (auto it = _v.begin(); it != _v.end(); ++it) {
        if (it->origin_path != hk::interned_string{}) {
            path = it->origin_path;
            line_nr = it->origin_line_nr;

        } else {
            it->origin_path = path;
            it->origin_line_nr = ++line_nr;
        }
    }
}


}
