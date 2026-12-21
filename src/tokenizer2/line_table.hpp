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

    /** Create a line number table of source-code.
     * 
     * @param path The path of the source file.
     * @param source The source code to analyze.
     * @param tokens The vector of tokens generated from the source code.
     */
    line_table(hk::interned_string path, std::string_view source, std::vector<token> &tokens);

    /** Find the character location in a string.
     * 
     */
    std::tuple<hk::interned_string, size_t, size_t> find(size_t offset) const;

private:
    hk::interned_string _path;
    std::string_view _source;
    std::vector<line_info> _lines;
};

}