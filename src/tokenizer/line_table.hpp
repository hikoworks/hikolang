#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>
#include <vector>
#include "utility/interned_string.hpp"
#include "token.hpp"

namespace hk {

class line_table {
public:
    struct line_info {
        /** The byte-offset of this line in the source code.
         */
        size_t offset = 0;

        /** The zero-based line number in the source code.
         */
        size_t source_line_nr = 0;

        /** The line number in the original file. Without a directive this is
         * the one-based source line; otherwise it starts at the supplied value.
         */
        size_t origin_line_nr = 0;

        /** The path to the original file or empty.
         *
         * If empty, the line originates from the current source file.
         * If set, it indicates the original source file from from which the current source file was generated.
         */
        hk::interned_string origin_path = {};

        /** Whether the original line number was explicitly supplied. */
        bool has_origin_line = false;
    };


    /** Construct a line table for the given source file and tokens.
     *
     * @param path The path to the source file.
     * @param text The source code text.
     * @param tokens The tokens extracted from the source code.
     */
    line_table(std::filesystem::path const &path, std::string_view text, std::vector<token> &tokens);

    struct location_type {
        /** The column number in the source code, counted in UTF-16 code-units.
         */
        size_t column_nr = 0;

        /** The line number in the source code, counted from zero.
         */
        size_t line_nr = 0;

        /** The original line number, one-based unless overridden by a directive.
         */
        size_t origin_line_nr = 0;

        /** The path to the original file or empty.
         *
         * If empty, the line originates from the source file.
         * If set, it indicates the original file from from which the source file was generated.
         */
        hk::interned_string origin_path = {};
    };

    /** Get the character location in the source code.
     *
     * @param text The source code text.
     * @param offset The byte offset in the source code.
     * @return The find result corresponding to the given offset.
     */
    [[nodiscard]] location_type get(std::string_view text, size_t offset) const;

private:
    std::vector<line_info> _v = {};

    /** Find the character location in a string.
     *
     * @param offset The byte offset in the source code.
     * @return The line information corresponding to the given offset.
     */
    [[nodiscard]] line_info find(size_t offset) const;
};

}