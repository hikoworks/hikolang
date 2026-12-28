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


    line_table() = default;

    /** Find the character location in a string.
     */
    [[nodiscard]] line_info find(size_t offset) const;

    /** Add a line with the given offset and source line number.
     *
     * @note Lines should be added in ascending order of their offsets.
     * @param offset The byte offset of the line in the source code.
     * @param source_line_nr The line number in the source code.
     */
    void add_line(size_t offset, size_t source_line_nr);

    /** Add a line with the given offset, original line number, and original file path.
     *
     * @note Offsets should already be added by `add_line(size_t offset, size_t source_line_nr)`.
     * @param offset The byte offset of the line in the source code.
     * @param origin_line_nr The line number in the original file.
     * @param origin_path The path to the original file, or empty to retain the current path.
     */
    void add_line(size_t offset, size_t origin_line_nr, hk::interned_string origin_path);

    /** Add the physical lines from the input text. */
    void add_lines(std::string_view text);

    /** Apply #line directives and mark their tokens as deleted.
     *
     * Physical lines must be added first. Relative paths are resolved against
     * the directory containing path.
     */
    void add_lines(std::string_view text, std::vector<token> &tokens, std::filesystem::path const &path);

    /** Finalize the line table.
     *
     * This function should be called after all lines have been added.
     * It performs any necessary processing to prepare the line table for use.
     */
    void finalize();

private:
    std::vector<line_info> _v = {};
};

}