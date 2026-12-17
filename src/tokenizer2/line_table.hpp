#pragma once

#include <cstddef>
#include <string_view>
#include <vector>
#include "utility/interned_string.hpp"
#include "token.hpp"

namespace hk2 {

class line_table {
    struct line_info {
        size_t offset;
        size_t line_nr;
        hk::interned_string file;
    };

public:
    line_table() = default;
    line_table(std::string_view s, std::vector<token> &tokens);


private:
    std::vector<line_info> _lines;

    void add(size_t offset, size_t line_nr, hk::interned_string file = hk::interned_string{}) {
        _lines.push_back({offset, line_nr, file});
    }
};

}