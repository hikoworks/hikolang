#pragma once

#include <string>
#include <cstdint>
#include "utility/interned_string.hpp"

namespace hk2 {

class line_table {
    struct line_info {
        uint32_t offset;
        uint32_t line_nr;
        hk::interned_string file;
    };

public:
    line_table() = default;

    void add_line(uint32_t offset, uint32_t line_nr, hk::interned_string file = hk::interned_string{}) {
        auto it = std::lower_bound(_lines.begin(), _lines.end(), offset, [](const line_info &info, uint32_t off) {
            return info.offset < off;
        });

        if (it != _lines.end() and it->offset == offset) {
            it->line_nr = line_nr;
            it->file = file;
        } else {
            _lines.insert(it, {offset, line_nr, file});
        }
    }

    void finish() {
        std::sort(_lines.begin(), _lines.end(), [](const line_info &a, const line_info &b) {
            return a.offset < b.offset;
        });
        _lines.erase(std::unique(_lines.begin(), _lines.end(), [](const line_info &a, const line_info &b) {
            return a.offset == b.offset;
        }), _lines.end());

        auto current_file = hk::interned_string{};
        for (auto &info : _lines) {            
            if (info.file.empty()) {
                info.file = current_file;
            } else {
                current_file = info.file;
            }
        }
    }

private:
    std::vector<line_info> _lines;
};

}