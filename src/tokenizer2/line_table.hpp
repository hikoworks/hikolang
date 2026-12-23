#pragma once

#include <cstddef>
#include <string_view>
#include <vector>
#include "utility/interned_string.hpp"
#include "token.hpp"

namespace hk2 {

class line_table {
public:
    line_table() = default;

    /** Construct a source_code object with the given path and source code.
     * 
     * @param path The path of the source file.
     * @param source The source code to analyze.
     */
    line_table(hk::interned_string path, std::string_view source, std::vector<token> &tokens);

    /** Find the character location in a string.
     * 
     */
    [[nodiscard]] std::tuple<hk::interned_string, size_t, size_t> find(size_t offset) const;

private:
    struct line_info {
        /** The byte-offset of this line in the source code.
         */
        size_t offset = 0;

        /** The line number in the source code or in the original file.
         */
        size_t source_line_nr = 0;

        /** The line number in the original file.
         */
        size_t origin_line_nr = 0;

        /** The path to the original file or empty.
         * 
         * If empty, the line originates from the current source file.
         * If set, it indicates the original source file from from which the current source file was generated.
         */
        hk::interned_string origin_path = {};

        /** Construct a line_info object.
         * 
         * @param offset The offset of the line in the source code.
         * @param origin_line_nr The line number in the original file.
         * @param origin_path The path to the original file.
         */
        line_info(size_t offset, size_t origin_line_nr, hk::interned_string origin_path = {}) :
            offset(offset), source_line_nr(~0uz), origin_line_nr(origin_line_nr), origin_path(origin_path)
        {}

        /** Construct a line_info object.
         * 
         * @param offset The offset of the line in the source code.
         * @param origin_line_nr The line number in the source code or in the original file.
         * @param origin_path The path to the original file.
         */
        line_info(size_t offset, size_t source_line_nr) :
            offset(offset), source_line_nr(source_line_nr), origin_line_nr(~0uz), origin_path{}
        {}

    };

    std::vector<line_info> _v;

    void populate(std::string_view source);

};

}