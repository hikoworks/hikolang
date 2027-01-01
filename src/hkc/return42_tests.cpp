#include "hkc/build_program.hpp"
#include "test_utilities/paths.hpp"
#include "utility/path.hpp"
#include <hikotest/hikotest.hpp>
#include <cstdlib>
#include <string>

#ifndef _WIN32
#include <sys/wait.h>
#endif

TEST_SUITE(return42_suite)
{
TEST_CASE(build_and_run_programs)
{
    auto output = hk::scoped_temporary_directory{"return42"};
    auto o = options{};
    o.compile_directory = test::test_data_path() / "return42";
    o.output_directory = output.path();

    REQUIRE(build_program(o) == 0);

    for (auto const* name : {"return42", "return11"}) {
        auto executable = output.path() / name;
#ifdef _WIN32
        executable += ".exe";
        auto const command = "\"" + executable.string() + "\"";
#else
        auto command = std::string{"'"};
        for (auto const ch : executable.string()) {
            command += ch == '\'' ? "'\\''" : std::string(1, ch);
        }
        command += '\'';
#endif
        auto const status = std::system(command.c_str()); // NOLINT(bugprone-command-processor)
#ifdef _WIN32
        REQUIRE(status == 5);
#else
        REQUIRE(status != -1);
        REQUIRE(WIFEXITED(status));
        REQUIRE(WEXITSTATUS(status) == 5);
#endif
    }
}
};
