
#pragma once

#include "error_item.hpp"
#include <vector>
#include <algorithm>
#include <map>

namespace hk {

enum class warning_action { warn, ignore, error };
using warning_options = std::map<std::string, warning_action, std::less<>>;

class error_list : public std::vector<error_item> {
public:
    using element_type = error_item;

    std::pair<iterator, bool> add(hk::line_table const& lines, std::string_view text,
        std::filesystem::path const& path, error_item item, bool print = true)
    {
        auto it = std::lower_bound(begin(), end(), item);
        if (it != end() and *it == item) {
            return {it, false};
        }
        it = insert(it, std::move(item));
        if (print) {
            it->print(lines, text, path);
        }
        return {it, true};
    }

};

} // namespace hk
