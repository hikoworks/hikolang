
#include "build_program.hpp"
#include "generate_executable.hpp"
#include "ast/program_declaration_node.hpp"
#include "ast/top_node.hpp"
#include "parser/parse_context.hpp"
#include "parser/parse_top.hpp"
#include "tokenizer/tokenizer.hpp"
#include "utility/read_file.hpp"
#include <print>

[[nodiscard]] int build_program(options const& o)
{
    auto const source_path = o.compile_directory / "main.hkm";
    auto const text = hk::read_file(source_path);
    if (not text) {
        std::println(stderr, "Error: could not read '{}'.", source_path.string());
        return 1;
    }

    auto [tokens, lines] = hk::tokenizer(*text);
    auto errors = hk::error_list{};
    auto ctx = hk::parse_context{*text, source_path, lines, errors, o.warnings};
    ctx.print_diagnostics = true;

    auto it = tokens.cbegin();
    auto const top = hk::parse_top(it, ctx, false);
    if (not top or ctx.has_errors()) {
        return 1;
    }

    auto const* program = dynamic_cast<hk::ast::program_declaration_node const*>(&(*top)->declaration());
    if (program == nullptr) {
        std::println(stderr, "Error: '{}' does not declare a program.", source_path.string());
        return 1;
    }

    // The name must not be able to place the executable outside of the output directory.
    auto name = std::filesystem::path{std::u8string{program->filename_stem.begin(), program->filename_stem.end()}};
    if (name.empty() or name != name.filename() or name == "." or name == "..") {
        std::println(stderr, "Error: invalid program name '{}'.", program->filename_stem);
        return 1;
    }
#ifdef _WIN32
    name += ".exe";
#endif

    auto ec = std::error_code{};
    std::filesystem::create_directories(o.output_directory, ec);
    if (ec) {
        std::println(stderr, "Error: could not create directory '{}': {}", o.output_directory.string(), ec.message());
        return 1;
    }

    // Code generation from the AST is not yet implemented; `main()` returns a fixed value.
    if (auto r = generate_executable(o.output_directory / name, 5); not r) {
        std::println(stderr, "Error: {}", r.error());
        return 1;
    }

    return 0;
}
