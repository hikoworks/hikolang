
#include "build_program.hpp"
#include "options.hpp"
#include <utility/command_line.hpp>
#include <print>


int main(int argc, char const *const *argv)
{
    auto o = options{};
    if (auto exit_code = o.parse(argc, argv); exit_code != -1) {
        return exit_code;
    }

    if (not o.output_directory.empty()) {
        return build_program(o);
    }

    return 0;
}