#include "parse_top.hpp"
#include "ast/module_declaration_node.hpp"
#include "ast/program_declaration_node.hpp"
#include "tokenizer/tokenizer.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(parse_top_suite)
{
    TEST_CASE(parses_versions_imports_and_guards_from_new_tokens) {
        auto const text = std::string{
            "module example.main 12.34.56 if true\n"
            "import ...sibling.child as alias\n"
            "import git \"https://example.com/repo\" \"main\"\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const& declaration = dynamic_cast<hk::ast::module_declaration_node const&>((*result)->declaration());
        REQUIRE(declaration.name.string() == ".example.main");
        REQUIRE(declaration.version.major == 12);
        REQUIRE(declaration.version.minor == 34);
        REQUIRE(declaration.version.patch == 56);
        REQUIRE(declaration.build_guard != nullptr);
        auto value = declaration.build_guard->evaluate_expression(hk::datum_namespace{});
        REQUIRE(value.has_value());
        REQUIRE(static_cast<bool>(*value));
        REQUIRE((*result)->module_imports.size() == 1);
        REQUIRE((*result)->module_imports[0]->name.string() == "...sibling.child");
        REQUIRE((*result)->module_imports[0]->as.string() == "alias");
        REQUIRE((*result)->remote_repositories.size() == 1);
        REQUIRE((*result)->remote_repositories[0]->url.url() == "https://example.com/repo");
        REQUIRE((*result)->remote_repositories[0]->url.rev() == "main");
    }

    TEST_CASE(parses_literal_values_and_eof_semicolon) {
        auto const text = std::string{"program \"a\\\"b\" 1.2.* if 0x10 == 16"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        auto const& declaration = dynamic_cast<hk::ast::program_declaration_node const&>((*result)->declaration());
        REQUIRE(declaration.filename_stem == "a\"b");
        REQUIRE(declaration.version.major == 1);
        REQUIRE(declaration.version.minor == 2);
        REQUIRE(declaration.version.patch_is_wildcard());
        REQUIRE(declaration.build_guard != nullptr);
        auto value = declaration.build_guard->evaluate_expression(hk::datum_namespace{});
        REQUIRE(value.has_value());
        REQUIRE(static_cast<bool>(*value));
        REQUIRE(errors.empty());
    }

    TEST_CASE(reports_location_of_invalid_escape_sequence) {
        auto const text = std::string{"program \"ab\\u{d800}\"\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_literal);
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].to_string(lines, text, path).starts_with("main.hkm:1:12:"));
    }

    TEST_CASE(reports_invalid_escape_sequence_in_line_directive) {
        auto const text = std::string{"#line 5 \"ab\\xg\"\nprogram \"main\"\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_token);
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].to_string(lines, text, path).starts_with("main.hkm:1:12:"));
    }

    TEST_CASE(reports_invalid_import_without_crashing) {
        auto const text = std::string{"program \"main\"\nimport git\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::missing_git_url);
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(reports_unterminated_string_as_token_error) {
        auto const text = std::string{"program \"main"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_token);
    }

    TEST_CASE(reports_unclosed_parenthesis_in_build_guard) {
        auto const text = std::string{"program \"main\" if ("};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_token);
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(reports_embedded_nul_in_prologue) {
        auto text = std::string{"program \"main\""};
        text.push_back('\0');
        text += "ignored";
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_token);
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].first() == text.data() + 14);
    }

    TEST_CASE(reports_integer_overflow_in_build_guard) {
        auto const text = std::string{"program \"main\" if 99999999999999999999999999\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.error() == hk::hkc_error::invalid_literal);
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(resolves_build_guard_variables) {
        auto const text = std::string{"program \"main\" if compiler.enabled\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        auto environment = hk::datum_namespace{};
        environment.set(hk::fqname{".compiler.enabled"}, hk::datum{true});
        auto value = (*result)->declaration().build_guard->evaluate_expression(environment);
        REQUIRE(value.has_value());
        REQUIRE(static_cast<bool>(*value));
        REQUIRE(errors.empty());
    }

    TEST_CASE(parses_wildcard_version_in_build_guard) {
        auto const text = std::string{"program \"main\" if 1.*.* == 1.2.3\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(path, text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        auto value = (*result)->declaration().build_guard->evaluate_expression(hk::datum_namespace{});
        REQUIRE(value.has_value());
        REQUIRE(static_cast<bool>(*value));
        REQUIRE(errors.empty());
    }
};
