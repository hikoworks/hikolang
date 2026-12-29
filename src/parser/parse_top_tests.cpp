#include "parse_top.hpp"
#include "parse_module_declaration.hpp"
#include "parse_build_guard_expression.hpp"
#include "parse_function_definition.hpp"
#include "parse_return_statement.hpp"
#include "ast/build_guard_literal_node.hpp"
#include "ast/function_definition_node.hpp"
#include "ast/identifier_expression_node.hpp"
#include "ast/return_statement_node.hpp"
#include "ast/module_declaration_node.hpp"
#include "ast/program_declaration_node.hpp"
#include "test_utilities/paths.hpp"
#include "tokenizer/tokenizer.hpp"
#include "utility/read_file.hpp"
#include "hkc/options.hpp"
#include <hikotest/hikotest.hpp>

TEST_SUITE(parse_top_suite)
{
    TEST_CASE(function_and_return_parsers_do_not_consume_nonmatching_tokens) {
        auto const text = std::string{"other"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto const start = it;

        REQUIRE(hk::parse_function_definition(it, ctx).empty());
        REQUIRE(it == start);
        REQUIRE(hk::parse_return_statement(it, ctx).empty());
        REQUIRE(it == start);
        REQUIRE(errors.empty());
    }

    TEST_CASE(parses_return42_function_into_ast) {
        auto const path = test::test_data_path() / "return42" / "main.hkm";
        auto text = hk::read_file(path);
        REQUIRE(text.has_value());
        auto [tokens, lines] = hk::tokenizer(*text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{*text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE(*it == '\0');
        REQUIRE((*result)->body.size() == 1);
        auto const* function = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(function != nullptr);
        REQUIRE(function->name.string() == ".main");
        REQUIRE(function->body != nullptr);
        REQUIRE(function->body->statements.size() == 1);
        auto const* statement = dynamic_cast<hk::ast::return_statement_node const*>(function->body->statements[0].get());
        REQUIRE(statement != nullptr);
        REQUIRE(statement->expression != nullptr);
        auto const* identifier = dynamic_cast<hk::ast::identifier_expression_node const*>(statement->expression.get());
        REQUIRE(identifier != nullptr);
        REQUIRE(identifier->name == "__i32_42");
        REQUIRE(std::string_view(identifier->first, identifier->last) == "__i32_42");
        (*result)->fixup(nullptr);
        REQUIRE(&function->body->parent() == function);
        REQUIRE(&statement->parent() == function->body.get());
        REQUIRE(&statement->expression->parent() == statement);
    }

    TEST_CASE(parses_empty_returns_and_multiple_functions) {
        auto const text = std::string{"program \"main\"\nfn first() { return; }\nfn second { return value\n}\n"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE(*it == '\0');
        REQUIRE((*result)->body.size() == 2);
        auto const* first = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        auto const* second = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[1].get());
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        auto const* first_return = dynamic_cast<hk::ast::return_statement_node const*>(first->body->statements[0].get());
        auto const* second_return = dynamic_cast<hk::ast::return_statement_node const*>(second->body->statements[0].get());
        REQUIRE(first_return != nullptr);
        REQUIRE(second_return != nullptr);
        REQUIRE(first_return->expression == nullptr);
        auto const* identifier = dynamic_cast<hk::ast::identifier_expression_node const*>(second_return->expression.get());
        REQUIRE(identifier != nullptr);
        REQUIRE(identifier->name == "value");
    }

    TEST_CASE(full_parse_rejects_missing_return_semicolon) {
        auto const text = std::string{"program \"main\"; fn main() { return value }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Missing semicolon after return statement.");
    }

    TEST_CASE(full_parse_reports_unclosed_function_body) {
        auto const text = std::string{"program \"main\"; fn main() { return value;"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "mismatched brace");
    }

    TEST_CASE(full_parse_rejects_unparsed_input) {
        auto const text = std::string{"program \"main\"; fn main() { return value; }\nother"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Expected a function definition.");
    }

    TEST_CASE(prologue_only_does_not_parse_function_body) {
        auto const text = std::string{"program \"main\";\nfn main() { return value; }\n"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE((*result)->body.empty());
        REQUIRE(ctx.matches(*it, "fn"));
    }

    TEST_CASE(declaration_no_match_does_not_consume_tokens) {
        auto const text = std::string{"program \"main\"\n"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto const start = it;

        auto result = hk::parse_module_declaration(it, ctx);

        REQUIRE(result.empty());
        REQUIRE(it == start);
        REQUIRE(errors.empty());
    }

    TEST_CASE(declaration_match_with_invalid_name_reports_failure) {
        auto const text = std::string{"module ;"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();

        auto result = hk::parse_module_declaration(it, ctx);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Missing module name.");
    }

    TEST_CASE(expression_preserves_lower_precedence_lookahead) {
        auto const text = std::string{"or true"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto const start = it;

        auto result = hk::parse_build_guard_expression(it, ctx,
            std::make_unique<hk::ast::build_guard_literal_node>(text.data(), text.data(), true), 1000);

        REQUIRE(result.has_value());
        REQUIRE(it == start);
        REQUIRE(errors.empty());
    }

    TEST_CASE(parses_versions_imports_and_guards_from_new_tokens) {
        auto const text = std::string{
            "module example.main 12.34.56 if true\n"
            "import ...sibling.child as alias\n"
            "import git \"https://example.com/repo\" \"main\"\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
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
        auto [tokens, lines] = hk::tokenizer(text);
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
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Invalid string literal.");
        REQUIRE(errors[0].to_string(lines, text, path).starts_with("main.hkm:1:12:"));
    }

    TEST_CASE(reports_invalid_escape_sequence_in_line_directive) {
        auto const text = std::string{"#line 5 \"ab\\xg\"\nprogram \"main\"\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].to_string(lines, text, path).starts_with("main.hkm:1:12:"));
    }

    TEST_CASE(reports_invalid_import_without_crashing) {
        auto const text = std::string{"program \"main\"\nimport git\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(reports_unterminated_string_as_token_error) {
        auto const text = std::string{"program \"main"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
    }

    TEST_CASE(reports_unclosed_parenthesis_in_build_guard) {
        auto const text = std::string{"program \"main\" if ("};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(reports_embedded_nul_in_prologue) {
        auto text = std::string{"program \"main\""};
        text.push_back('\0');
        text += "ignored";
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].first() == text.data() + 14);
    }

    TEST_CASE(reports_integer_overflow_in_build_guard) {
        auto const text = std::string{"program \"main\" if 99999999999999999999999999\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(not result.has_value());
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(resolves_build_guard_variables) {
        auto const text = std::string{"program \"main\" if compiler.enabled\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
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
        auto [tokens, lines] = hk::tokenizer(text);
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

    TEST_CASE(emits_string_diagnostics_without_error_numbers) {
        auto const text = std::string{"program \"main\""};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};

        ctx.error(text.data(), text.data() + 7, "Bad declaration",
            "Use a different declaration.", "parser detail");
        REQUIRE(ctx.has_errors());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].first() == text.data());
        REQUIRE(errors[0].last() == text.data() + 7);
        REQUIRE(errors[0].warning_keyword().empty());
        REQUIRE(errors[0].message() == "Bad declaration");
        REQUIRE(errors[0].explanation() == "Use a different declaration.");
        REQUIRE(errors[0].debug_information() == "parser detail");
        REQUIRE(errors[0].to_string(lines, text, "main.hkm") ==
            "main.hkm:1:1: error: Bad declaration\n"
            "    1 | program \"main\"\n"
            "      | ^~~~~~~\n"
            "  Use a different declaration.\n"
            "  debug: parser detail\n");
    }

    TEST_CASE(warning_policy_filters_and_promotes_by_keyword) {
        auto const text = std::string{"program \"main\""};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto policies = hk::warning_options{{"disabled", hk::warning_action::ignore}, {"strict", hk::warning_action::error}};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors, policies};

        REQUIRE(not ctx.warning(text.data(), text.data() + 7, "disabled", "Disabled", "Explanation"));
        REQUIRE(errors.empty());
        REQUIRE(not ctx.warning(text.data(), text.data() + 7, "normal", "Normal", "Explanation"));
        REQUIRE(not ctx.has_errors());
        REQUIRE(ctx.warning(text.data(), text.data() + 7, "strict", "Strict", "Explanation", "detail"));
        REQUIRE(ctx.has_errors());
        REQUIRE(errors.size() == 2);
        REQUIRE(errors[0].warning_keyword().empty());
        REQUIRE(errors[0].to_string(lines, text, "main.hkm").find("error: Strict") != std::string::npos);
        REQUIRE(errors[1].warning_keyword() == "normal");
        REQUIRE(errors[1].to_string(lines, text, "main.hkm").find("warning: Normal [normal]") != std::string::npos);
        auto it = tokens.cbegin();
        REQUIRE(not hk::parse_top(it, ctx, true));
    }

    TEST_CASE(distinct_diagnostics_at_same_range_are_preserved) {
        auto const text = std::string{"program \"main\""};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};

        ctx.error(text.data(), text.data() + 1, "First", "Explanation");
        ctx.error(text.data(), text.data() + 1, "Second", "Explanation");
        ctx.error(text.data(), text.data() + 1, "First", "Explanation");
        REQUIRE(errors.size() == 2);
    }

    TEST_CASE(rejects_empty_warning_keyword) {
        auto const text = std::string{"program \"main\""};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};

        auto rejected = false;
        try {
            ctx.warning(text.data(), text.data() + 1, "", "Warning", "Explanation");
        } catch (std::invalid_argument const&) {
            rejected = true;
        }
        REQUIRE(rejected);
        REQUIRE(errors.empty());
        REQUIRE(not ctx.has_errors());
    }

    TEST_CASE(command_line_warning_options_set_parser_policy) {
        auto opts = options{};
        char const* args[] = {"hkc", "--no-warning=example", "--warning-as-error=example", "--no-warning=other"};
        REQUIRE(opts.parse(4, args) == -1);
        auto const text = std::string{"program \"main\""};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors, opts.warnings};
        REQUIRE(not ctx.warning(text.data(), text.data() + 1, "other", "Other", "Explanation"));
        REQUIRE(ctx.warning(text.data(), text.data() + 1, "example", "Example", "Explanation"));
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].warning_keyword().empty());
    }

    TEST_CASE(command_line_rejects_empty_warning_keyword) {
        auto opts = options{};
        char const* args[] = {"hkc", "--warning-as-error="};
        REQUIRE(opts.parse(2, args) == 2);
    }

    TEST_CASE(command_line_short_options_remain_usable) {
        auto opts = options{};
        char const* args[] = {"hkc", "-O2", "-h"};
        REQUIRE(opts.parse(3, args) == 0);
        REQUIRE(opts.optimize_level == options::optimize_level_type::aggressive);
        REQUIRE(opts.help);
    }
};
