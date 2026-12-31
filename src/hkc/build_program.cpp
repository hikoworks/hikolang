
#include "build_program.hpp"
#include "generate_executable.hpp"
#include "ast/program_declaration_node.hpp"
#include "ast/top_node.hpp"
#include "repository/repository.hpp"
#include <algorithm>
#include <print>
#include <set>

[[nodiscard]] int build_program(options const& o)
{
    auto repository = hk::repository{o.compile_directory};
    repository.warnings = o.warnings;
    repository.print_diagnostics = true;
    try {
        repository.recursive_scan_prologues(hk::datum_namespace{}, hk::repository_flags::none);
    } catch (std::filesystem::filesystem_error const& e) {
        std::println(stderr, "Error: could not scan source directory: {}", e.what());
        return 1;
    }

    auto names = std::set<std::filesystem::path>{};
    auto failed = false;
    auto check_errors = [&](hk::repository const& repo) {
        for (auto const& source : repo.sources()) {
            if (source->enabled() == hk::logic::X or
                std::ranges::any_of(source->errors(), [](auto const& error) { return error.warning_keyword().empty(); })) {
                failed = true;
            }
        }
    };
    check_errors(repository);
    for (auto const& child : repository.child_repositories()) {
        check_errors(*child);
    }

    if (failed) {
        return 1;
    }

    auto modules = hk::module_list{};
    auto roots = std::vector<hk::source*>{};
    for (auto const& source : repository.sources()) {
        modules.add(*source);
        if (hk::to_bool(source->enabled()) and
            (source->kind() == hk::source::kind_type::program or source->kind() == hk::source::kind_type::library)) {
            roots.push_back(source.get());
        }
    }
    for (auto const& child : repository.child_repositories()) {
        for (auto const& source : child->sources()) {
            modules.add(*source);
        }
    }
    modules.deduplicate();
    auto order = std::vector<hk::source*>{};
    if (not modules.compilation_order(roots, order)) {
        failed = true;
    }
    check_errors(repository);
    for (auto const& child : repository.child_repositories()) {
        check_errors(*child);
    }
    if (failed) {
        return 1;
    }

    auto operators = hk::operator_table{};
    for (auto* source : order) {
        if (not source->parse(operators)) {
            failed = true;
            break;
        }
        auto const* program = dynamic_cast<hk::ast::program_declaration_node const*>(&source->file_declaration());
        if (program == nullptr) {
            continue;
        }
        // The name must not be able to place the executable outside of the output directory.
        auto name = std::filesystem::path{std::u8string{program->filename_stem.begin(), program->filename_stem.end()}};
        if (name.empty() or name != name.filename() or name == "." or name == "..") {
            std::println(stderr, "Error: invalid program name '{}'.", program->filename_stem);
            failed = true;
            continue;
        }
#ifdef _WIN32
        name += ".exe";
#endif
        if (not names.insert(name).second) {
            std::println(stderr, "Error: duplicate program name '{}'.", program->filename_stem);
            failed = true;
        }
    }

    if (failed) {
        return 1;
    }

    if (names.empty()) {
        return 0;
    }

    auto ec = std::error_code{};
    std::filesystem::create_directories(o.output_directory, ec);
    if (ec) {
        std::println(stderr, "Error: could not create directory '{}': {}", o.output_directory.string(), ec.message());
        return 1;
    }

    for (auto const& name : names) {
        // Code generation from the AST is not yet implemented; `main()` returns a fixed value.
        if (auto r = generate_executable(o.output_directory / name, 5); not r) {
            std::println(stderr, "Error: {}", r.error());
            return 1;
        }
    }

    return 0;
}
