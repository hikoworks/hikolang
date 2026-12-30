#include "parse_top.hpp"
#include "parse_module_declaration.hpp"
#include "parse_build_guard_expression.hpp"
#include "parse_function_definition.hpp"
#include "parse_return_statement.hpp"
#include "parse_syntax_operator.hpp"
#include "ast/build_guard_literal_node.hpp"
#include "ast/call_expression_node.hpp"
#include "ast/function_definition_node.hpp"
#include "ast/identifier_expression_node.hpp"
#include "ast/operator_expression_node.hpp"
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
        REQUIRE((*result)->body.size() == 2);
        auto const* implementation = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(implementation != nullptr);
        REQUIRE(implementation->parameters.size() == 2);
        REQUIRE(implementation->parameters[0].name == "a");
        REQUIRE(implementation->parameters[0].type.string() == "__i32");
        REQUIRE(implementation->return_type.has_value());
        REQUIRE((implementation->return_type && implementation->return_type->string() == "__i32"));
        auto const* implementation_return = dynamic_cast<hk::ast::return_statement_node const*>(implementation->body->statements[0].get());
        REQUIRE(implementation_return != nullptr);
        auto const* call = dynamic_cast<hk::ast::call_expression_node const*>(implementation_return->expression.get());
        REQUIRE(call != nullptr);
        REQUIRE(call->arguments.size() == 2);
        auto const* callee = dynamic_cast<hk::ast::identifier_expression_node const*>(call->callee.get());
        REQUIRE(callee != nullptr);
        REQUIRE(callee->name == "__builtin_mod_add__");
        auto const* function = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[1].get());
        REQUIRE(function != nullptr);
        REQUIRE(function->name.string() == ".main");
        REQUIRE(function->body != nullptr);
        REQUIRE(function->body->statements.size() == 1);
        auto const* statement = dynamic_cast<hk::ast::return_statement_node const*>(function->body->statements[0].get());
        REQUIRE(statement != nullptr);
        REQUIRE(statement->expression != nullptr);
        auto const* op = dynamic_cast<hk::ast::operator_expression_node const*>(statement->expression.get());
        REQUIRE(op != nullptr);
        REQUIRE(op->symbol == "&+");
        REQUIRE(op->function == "__mod_add__");
        REQUIRE(op->operands.size() == 2);
        auto const* identifier = dynamic_cast<hk::ast::identifier_expression_node const*>(op->operands[0].get());
        REQUIRE(identifier != nullptr);
        REQUIRE(identifier->name == "__i32_40");
        REQUIRE(std::string_view(identifier->first, identifier->last) == "__i32_40");
        (*result)->fixup(nullptr);
        REQUIRE(&function->body->parent() == function);
        REQUIRE(&statement->parent() == function->body.get());
        REQUIRE(&statement->expression->parent() == statement);
        REQUIRE(&identifier->parent() == op);
        REQUIRE(&call->arguments[0]->parent() == call);
    }

    TEST_CASE(operator_precedence_associativity_and_calls) {
        auto const text = std::string{
            "program \"main\"; syntax operator left 5000 + add; syntax operator left 4000 * mul; "
            "syntax operator right 6000 ^ power; syntax operator prefix 2000 ~ neg; "
            "syntax operator suffix 1000 ! post; "
            "fn main() { return ~a + b * c ^ f(x, y)[z]! ^ d; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const* fn = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        auto const* ret = dynamic_cast<hk::ast::return_statement_node const*>(fn->body->statements[0].get());
        auto const* power = dynamic_cast<hk::ast::operator_expression_node const*>(ret->expression.get());
        REQUIRE(power != nullptr);
        REQUIRE(power->function == "power");
        auto const* add = dynamic_cast<hk::ast::operator_expression_node const*>(power->operands[0].get());
        REQUIRE(add != nullptr);
        REQUIRE(add->function == "add");
        auto const* neg = dynamic_cast<hk::ast::operator_expression_node const*>(add->operands[0].get());
        REQUIRE(neg != nullptr);
        REQUIRE(neg->function == "neg");
        auto const* mul = dynamic_cast<hk::ast::operator_expression_node const*>(add->operands[1].get());
        REQUIRE(mul != nullptr);
        REQUIRE(mul->function == "mul");
        auto const* right_power = dynamic_cast<hk::ast::operator_expression_node const*>(power->operands[1].get());
        REQUIRE(right_power != nullptr);
        REQUIRE(right_power->function == "power");
        auto const* post = dynamic_cast<hk::ast::operator_expression_node const*>(right_power->operands[0].get());
        REQUIRE(post != nullptr);
        REQUIRE(post->function == "post");
        auto const* index = dynamic_cast<hk::ast::call_expression_node const*>(post->operands[0].get());
        REQUIRE(index != nullptr);
        REQUIRE(index->index);
        REQUIRE(index->arguments.size() == 1);
        auto const* call = dynamic_cast<hk::ast::call_expression_node const*>(index->callee.get());
        REQUIRE(call != nullptr);
        REQUIRE(not call->index);
        REQUIRE(call->arguments.size() == 2);
    }

    TEST_CASE(operator_directives_only_affect_following_expressions) {
        auto const text = std::string{
            "program \"main\"; fn first() { return a + b; } "
            "syntax operator left 5000 + add; fn second() { return a + b; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
    }

    TEST_CASE(left_associative_keyword_operators_and_grouped_calls) {
        auto const text = std::string{
            "program \"main\"; syntax operator left 5000 plus add; "
            "syntax operator prefix 2000 plus positive; "
            "fn f() { return (plus a plus b plus c)(x)[y]; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const* fn = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(fn != nullptr);
        auto const* ret = dynamic_cast<hk::ast::return_statement_node const*>(fn->body->statements[0].get());
        REQUIRE(ret != nullptr);
        auto const* index = dynamic_cast<hk::ast::call_expression_node const*>(ret->expression.get());
        REQUIRE(index != nullptr);
        REQUIRE(index->index);
        auto const* call = dynamic_cast<hk::ast::call_expression_node const*>(index->callee.get());
        REQUIRE(call != nullptr);
        auto const* outer = dynamic_cast<hk::ast::operator_expression_node const*>(call->callee.get());
        REQUIRE(outer != nullptr);
        REQUIRE(outer->function == "add");
        auto const* inner = dynamic_cast<hk::ast::operator_expression_node const*>(outer->operands[0].get());
        REQUIRE(inner != nullptr);
        REQUIRE(inner->function == "add");
        auto const* prefix = dynamic_cast<hk::ast::operator_expression_node const*>(inner->operands[0].get());
        REQUIRE(prefix != nullptr);
        REQUIRE(prefix->function == "positive");
    }

    TEST_CASE(rejects_duplicate_operators) {
        auto const text = std::string{
            "program \"main\"; syntax operator left 5000 + add; syntax operator right 5000 + other;"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Duplicate operator declaration.");
    }

    TEST_CASE(operator_declarations_store_distinct_kinds_and_associativity) {
        auto const text = std::string{
            "syntax operator prefix 2000 ! prefix_fn; syntax operator suffix 1000 ! suffix_fn; "
            "syntax operator right 5000 ! binary_fn; syntax operator left 5000 + add;"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        REQUIRE(hk::parse_syntax_operator(it, ctx).has_value());
        REQUIRE(hk::parse_syntax_operator(it, ctx).has_value());
        REQUIRE(hk::parse_syntax_operator(it, ctx).has_value());
        REQUIRE(hk::parse_syntax_operator(it, ctx).has_value());
        REQUIRE(errors.empty());
        using kind = hk::operator_table::kind_type;
        using assoc = hk::operator_table::associativity_type;
        auto prefix = ctx.operators.find("!", kind::prefix);
        auto suffix = ctx.operators.find("!", kind::suffix);
        auto binary = ctx.operators.find("!", kind::binary);
        auto left = ctx.operators.find("+", kind::binary);
        REQUIRE(prefix.has_value());
        REQUIRE(suffix.has_value());
        REQUIRE(binary.has_value());
        REQUIRE(left.has_value());
        REQUIRE((prefix && prefix->function == "prefix_fn"));
        REQUIRE((prefix && prefix->associativity == assoc::right));
        REQUIRE((suffix && suffix->function == "suffix_fn"));
        REQUIRE((suffix && suffix->associativity == assoc::left));
        REQUIRE((binary && binary->function == "binary_fn"));
        REQUIRE((binary && binary->associativity == assoc::right));
        REQUIRE((left && left->associativity == assoc::left));
        REQUIRE(not ctx.operators.find("+", kind::suffix).has_value());
    }

    TEST_CASE(chooses_tighter_binary_over_suffix) {
        auto const text = std::string{
            "program \"main\"; syntax operator suffix 2000 ! post; syntax operator left 1000 ! binary; "
            "fn f() { return a ! (b); }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const* fn = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(fn != nullptr);
        auto const* ret = dynamic_cast<hk::ast::return_statement_node const*>(fn->body->statements[0].get());
        REQUIRE(ret != nullptr);
        auto const* op = dynamic_cast<hk::ast::operator_expression_node const*>(ret->expression.get());
        REQUIRE(op != nullptr);
        REQUIRE(op->function == "binary");
        REQUIRE(op->operands.size() == 2);
    }

    TEST_CASE(chooses_tighter_suffix_over_binary) {
        auto const text = std::string{
            "program \"main\"; syntax operator suffix 1000 ! post; syntax operator left 2000 ! binary; "
            "fn f() { return a ! (b); }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const* fn = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(fn != nullptr);
        auto const* ret = dynamic_cast<hk::ast::return_statement_node const*>(fn->body->statements[0].get());
        REQUIRE(ret != nullptr);
        auto const* call = dynamic_cast<hk::ast::call_expression_node const*>(ret->expression.get());
        REQUIRE(call != nullptr);
        auto const* op = dynamic_cast<hk::ast::operator_expression_node const*>(call->callee.get());
        REQUIRE(op != nullptr);
        REQUIRE(op->function == "post");
        REQUIRE(op->operands.size() == 1);
    }

    TEST_CASE(rejects_equal_precedence_suffix_binary_ambiguity) {
        auto const text = std::string{
            "program \"main\"; syntax operator suffix 1000 ! post; syntax operator left 1000 ! binary; "
            "fn f() { return a ! (b); }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Ambiguous operator.");
    }

    TEST_CASE(uses_suffix_without_a_binary_operand_even_at_equal_precedence) {
        auto const text = std::string{
            "program \"main\"; syntax operator suffix 1000 ! post; syntax operator left 1000 ! binary; "
            "fn f() { return a !; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        auto const* fn = dynamic_cast<hk::ast::function_definition_node const*>((*result)->body[0].get());
        REQUIRE(fn != nullptr);
        auto const* ret = dynamic_cast<hk::ast::return_statement_node const*>(fn->body->statements[0].get());
        REQUIRE(ret != nullptr);
        auto const* op = dynamic_cast<hk::ast::operator_expression_node const*>(ret->expression.get());
        REQUIRE(op != nullptr);
        REQUIRE(op->function == "post");
        REQUIRE(op->operands.size() == 1);
    }

    TEST_CASE(invalid_operator_declaration_does_not_change_table) {
        auto const text = std::string{"syntax operator left 5000 + add other;"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_syntax_operator(it, ctx);
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(not ctx.operators.find("+", hk::operator_table::kind_type::binary).has_value());
    }

    TEST_CASE(rejects_missing_operator_operand) {
        auto const text = std::string{"program \"main\"; syntax operator left 5000 + add; fn f() { return a +; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);
        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
        REQUIRE(errors[0].message() == "Missing operator operand.");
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
        if (value.has_value()) {
            REQUIRE(static_cast<bool>(*value));
        }
        REQUIRE((*result)->module_imports.size() == 1);
        REQUIRE((*result)->module_imports[0]->name.string() == "...sibling.child");
        REQUIRE((*result)->module_imports[0]->as.string() == "alias");
        REQUIRE((*result)->remote_repositories.size() == 1);
        REQUIRE((*result)->remote_repositories[0]->url.url() == "https://example.com/repo");
        REQUIRE((*result)->remote_repositories[0]->url.rev() == "main");
    }

    TEST_CASE(parses_literal_values_and_eof_semicolon) {
        auto const text = std::string{R"(program "a\"b" 1.2.* if 0x10 == 16)"};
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
        if (value.has_value()) {
            REQUIRE(static_cast<bool>(*value));
        }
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
        if (value.has_value()) {
            REQUIRE(static_cast<bool>(*value));
        }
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
        if (value.has_value()) {
            REQUIRE(static_cast<bool>(*value));
        }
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
        char const* args[] = {"hkc", "--no-warning=example", "--warning-as-error=example", "--no-warning=other"}; // NOLINT(modernize-avoid-c-arrays)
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
        char const* args[] = {"hkc", "--warning-as-error="}; // NOLINT(modernize-avoid-c-arrays)
        REQUIRE(opts.parse(2, args) == 2);
    }

    TEST_CASE(command_line_short_options_remain_usable) {
        auto opts = options{};
        char const* args[] = {"hkc", "-O2", "-h"}; // NOLINT(modernize-avoid-c-arrays)
        REQUIRE(opts.parse(3, args) == 0);
        REQUIRE(opts.optimize_level == options::optimize_level_type::aggressive);
        REQUIRE(opts.help);
    }
};
