
#include "repository.hpp"
#include "test_utilities/paths.hpp"
#include "utility/path.hpp"
#include <hikotest/hikotest.hpp>
#include <ranges>
#include <filesystem>
#include <fstream>

TEST_SUITE(repository_suite) 
{

TEST_CASE(single_repository_scan) 
{
    auto test_data_path = test::test_data_path();
    auto repository_path = std::filesystem::canonical(test_data_path / "single_repository_scan");
    auto repository = hk::repository{repository_path};
    auto modules = hk::module_list{};
    repository.scan_prologues(hk::datum_namespace{}, modules);

    auto nodes = std::ranges::to<std::vector>(repository.remote_repositories());
    REQUIRE(nodes.size() == 1);
    REQUIRE(nodes[0]->url.url() == "https://github.com/hikoworks/hikolang-test-a.git");
    REQUIRE(nodes[0]->url.rev() == "main");
}

TEST_CASE(source_reports_parse_errors_at_directive_location)
{
    auto directory = hk::scoped_temporary_directory("source_parse_error");
    auto const path = directory.path() / "main.hkm";
    {
        auto file = std::ofstream{path};
        file << "#line 42 \"origin.hkm\"\nprogram \"main\"\nimport git\n";
    }
    auto repository = hk::repository{directory};
    auto source = hk::source{repository, std::filesystem::canonical(path)};
    auto result = source.parse_prologue();

    REQUIRE(not result.has_value());
    REQUIRE(result.error() == std::make_error_code(std::errc::invalid_argument));
    REQUIRE(source.errors().size() == 1);
    auto const message = source.errors()[0].to_string(source.lines(), source.text(), source.path());
    REQUIRE(message.find((source.path().parent_path() / "origin.hkm").string() + ":43:1:") == 0);
    REQUIRE(message.find("import git") != std::string::npos);
    REQUIRE(message.find("Missing repository location.") != std::string::npos);
}

TEST_CASE(source_reports_build_guard_errors_without_codes)
{
    auto directory = hk::scoped_temporary_directory("source_guard_error");
    auto const path = directory.path() / "main.hkm";
    {
        auto file = std::ofstream{path};
        file << "program \"main\" if missing\n";
    }
    auto repository = hk::repository{directory};
    auto source = hk::source{repository, std::filesystem::canonical(path)};
    REQUIRE(source.parse_prologue().has_value());
    REQUIRE(not source.evaluate_build_guard(hk::datum_namespace{}));
    REQUIRE(source.errors().size() == 1);
    REQUIRE(source.errors()[0].warning_keyword().empty());
    REQUIRE(source.errors()[0].message() == "Unknown build-guard constant `.missing`.");
    REQUIRE(source.errors()[0].explanation() == "Define the constant or correct its name.");
    REQUIRE(source.errors()[0].to_string(source.lines(), source.text(), source.path()).find("error: Unknown build-guard constant") != std::string::npos);
}

TEST_CASE(source_reports_incompatible_build_guard_operands)
{
    auto directory = hk::scoped_temporary_directory("source_guard_operands");
    auto const path = directory.path() / "main.hkm";
    {
        auto file = std::ofstream{path};
        file << "program \"main\" if 1 == \"text\"\n";
    }
    auto repository = hk::repository{directory};
    auto source = hk::source{repository, std::filesystem::canonical(path)};
    REQUIRE(source.parse_prologue().has_value());
    REQUIRE(not source.evaluate_build_guard(hk::datum_namespace{}));
    REQUIRE(source.errors().size() == 1);
    REQUIRE(source.errors()[0].message() == "Invalid operand types in build guard.");
    REQUIRE(not source.errors()[0].debug_information().empty());
}

TEST_CASE(ast_warnings_follow_repository_policy)
{
    auto directory = hk::scoped_temporary_directory("source_ast_warning");
    auto const path = directory.path() / "main.hkm";
    {
        auto file = std::ofstream{path};
        file << "program \"main\"\n";
    }
    auto repository = hk::repository{directory};
    auto source = hk::source{repository, std::filesystem::canonical(path)};
    REQUIRE(source.parse_prologue().has_value());
    auto& node = source.file_declaration();

    repository.warnings["repository-clone"] = hk::warning_action::ignore;
    REQUIRE(not node.warning("repository-clone", "Clone failed.", "Check the URL."));
    REQUIRE(source.errors().empty());
    repository.warnings["repository-clone"] = hk::warning_action::warn;
    REQUIRE(not node.warning("repository-clone", "Clone failed.", "Check the URL.", "git detail"));
    REQUIRE(source.errors().size() == 1);
    REQUIRE(source.errors()[0].warning_keyword() == "repository-clone");
    REQUIRE(source.errors()[0].debug_information() == "git detail");
    repository.warnings["repository-clone"] = hk::warning_action::error;
    REQUIRE(node.warning("repository-clone", "Clone failed.", "Check the URL.", "git detail"));
    REQUIRE(source.errors().size() == 2);
    REQUIRE(source.errors()[0].warning_keyword().empty());
}

TEST_CASE(recursive_repository_scan) 
{
    auto source_path = std::filesystem::canonical(test::test_data_path() / "recursive_repository_scan");
    auto repository_path = hk::scoped_temporary_directory("recursive_repository_scan");
    std::filesystem::copy(source_path, repository_path);

    auto repository = hk::repository{repository_path};
    repository.print_diagnostics = true;
    repository.recursive_scan_prologues(hk::datum_namespace{}, hk::repository_flags{});

    REQUIRE(repository.child_repositories().size() == 2);
    REQUIRE(repository.child_repositories()[0]->print_diagnostics);
    REQUIRE(repository.child_repositories()[1]->print_diagnostics);
    REQUIRE(repository.child_repositories()[0]->remote.url() == "https://github.com/hikoworks/hikolang-test-a.git");
    REQUIRE(repository.child_repositories()[1]->remote.url() == "https://github.com/hikoworks/hikolang-test-b.git");

    //REQUIRE(repository.anchors().size() == 2);
}

TEST_CASE(parse_repository_in_dependency_order)
{
    auto source_path = std::filesystem::canonical(test::test_data_path() / "return42");
    auto repository_path = hk::scoped_temporary_directory("parse_repository");
    std::filesystem::copy(source_path, repository_path);
    auto repository = hk::repository{repository_path};
    auto modules = hk::module_list{};
    repository.scan_prologues(hk::datum_namespace{}, modules);
    modules.deduplicate();
    auto roots = std::vector<hk::source*>{};
    for (auto const& source : repository.sources()) {
        if (source->kind() == hk::source::kind_type::program) {
            roots.push_back(source.get());
        }
    }

    auto order = std::vector<hk::source*>{};
    REQUIRE(modules.compilation_order(roots, order));
    REQUIRE(order.size() == 4);
    REQUIRE(order[0]->module_name() == hk::fqname{".r42.operators"});
    REQUIRE(order[1]->module_name() == hk::fqname{".r42"});
    auto operators = hk::operator_table{};
    for (auto* source : order) {
        REQUIRE(source->parse(operators).has_value());
        REQUIRE(source->errors().empty());
    }
    REQUIRE(order[2]->top().repr().find("operator_expression \"&+\" __mod_add__") != std::string::npos);
    REQUIRE(order[3]->top().repr().find("operator_expression \"&+\" __mod_add__") != std::string::npos);
}

TEST_CASE(compilation_order_reports_missing_and_cyclic_imports)
{
    auto directory = hk::scoped_temporary_directory("dependency_errors");
    {
        auto file = std::ofstream{directory.path() / "package.hkm"};
        file << "import p.child; package p 1.0.0;\n";
    }
    {
        auto file = std::ofstream{directory.path() / "child.hkm"};
        file << "import p; import missing; module p.child;\n";
    }
    {
        auto file = std::ofstream{directory.path() / "main.hkm"};
        file << "import p; program \"main\";\n";
    }
    auto repository = hk::repository{directory};
    auto modules = hk::module_list{};
    repository.scan_prologues(hk::datum_namespace{}, modules);
    modules.deduplicate();
    auto roots = std::vector<hk::source*>{};
    for (auto const& source : repository.sources()) {
        if (source->kind() == hk::source::kind_type::program) {
            roots.push_back(source.get());
        }
    }

    auto order = std::vector<hk::source*>{};
    REQUIRE(not modules.compilation_order(roots, order));
    auto* child = modules.find(hk::fqname{".p.child"});
    REQUIRE(child != nullptr);
    REQUIRE(child->errors().size() == 2);
}

TEST_CASE(compilation_order_selects_package_version_and_alphabetical_ready_modules)
{
    auto directory = hk::scoped_temporary_directory("dependency_order");
    auto first_path = directory.path() / "first";
    auto second_path = directory.path() / "second";
    std::filesystem::create_directories(first_path);
    std::filesystem::create_directories(second_path);
    {
        auto file = std::ofstream{first_path / "package.hkm"};
        file << "package p 1.0.0;\n";
    }
    {
        auto file = std::ofstream{first_path / "old.hkm"};
        file << "module p.old;\n";
    }
    {
        auto file = std::ofstream{first_path / "main.hkm"};
        file << "import p; program \"main\";\n";
    }
    {
        auto file = std::ofstream{second_path / "package.hkm"};
        file << "package p 2.0.0;\n";
    }
    {
        auto file = std::ofstream{second_path / "a.hkm"};
        file << "import p.z; module p.a;\n";
    }
    {
        auto file = std::ofstream{second_path / "b.hkm"};
        file << "module p.b;\n";
    }
    {
        auto file = std::ofstream{second_path / "z.hkm"};
        file << "module p.z;\n";
    }
    auto first = hk::repository{first_path};
    auto second = hk::repository{second_path};
    auto modules = hk::module_list{};
    first.scan_prologues(hk::datum_namespace{}, modules);
    second.scan_prologues(hk::datum_namespace{}, modules);
    modules.deduplicate();
    auto roots = std::vector<hk::source*>{};
    for (auto const& source : first.sources()) {
        if (source->kind() == hk::source::kind_type::program) {
            roots.push_back(source.get());
        }
    }

    auto order = std::vector<hk::source*>{};
    REQUIRE(modules.compilation_order(roots, order));
    REQUIRE(order.size() == 5);
    REQUIRE(order[0]->module_name() == hk::fqname{".p"});
    REQUIRE(order[1]->module_name() == hk::fqname{".p.b"});
    REQUIRE(order[2]->module_name() == hk::fqname{".p.z"});
    REQUIRE(order[3]->module_name() == hk::fqname{".p.a"});
    REQUIRE(&order[0]->repository() == &second);
    REQUIRE(modules.find(hk::fqname{".p.old"}) == nullptr);
}

};
