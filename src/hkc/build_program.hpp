
#pragma once

#include "options.hpp"

/** Build the program declared in `main.hkm` of the compile directory.
 *
 * The executable is written into the output directory and is named after the
 * program declaration.
 *
 * @param o The command line options.
 * @return exit code.
 */
[[nodiscard]] int build_program(options const& o);
