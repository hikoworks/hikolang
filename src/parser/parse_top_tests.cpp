#include "parse_top.hpp"
#include "parse_module_declaration.hpp"
#include "parse_build_guard.hpp"
#include "parse_function_definition.hpp"
#include "parse_return_statement.hpp"
#include "parse_syntax_operator.hpp"
#include "ast/literal_expression_node.hpp"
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

    TEST_CASE(recovers_after_invalid_prologue_imports) {
        auto const text = std::string{R"(import git "one"; import git "two"; module test;)"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();

        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 2);
        REQUIRE(errors[0].message() == "Missing Git revision.");
        REQUIRE(errors[1].message() == "Missing Git revision.");
        REQUIRE(*it == '\0');
    }

    TEST_CASE(parses_return42_function_into_ast) {
        auto const path = test::test_data_path() / "return42" / "main.hkm";
        auto text = hk::read_file(path);
        REQUIRE(text.has_value());
        auto [tokens, lines] = hk::tokenizer(*text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{*text, path, lines, errors};
        REQUIRE(ctx.operators.add("&+", 5000, hk::operator_table::kind_type::binary,
            hk::operator_table::associativity_type::left, "__mod_add__"));
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE(*it == '\0');
        REQUIRE((*result)->repr() == R"(program
  program_declaration "return42"
  import_module_declaration r42
  function_definition .main()
    code_block
      return_statement
        operator_expression "&+" __mod_add__
          identifier_expression __i32_40
          identifier_expression __i32_2
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .main()
    code_block
      return_statement
        operator_expression "^" power
          operator_expression "+" add
            operator_expression "~" neg
              identifier_expression a
            operator_expression "*" mul
              identifier_expression b
              identifier_expression c
          operator_expression "^" power
            operator_expression "!" post
              call_expression []
                call_expression ()
                  identifier_expression f
                  identifier_expression x
                  identifier_expression y
                identifier_expression z
            identifier_expression d
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .f()
    code_block
      return_statement
        call_expression []
          call_expression ()
            operator_expression "plus" add
              operator_expression "plus" add
                operator_expression "plus" positive
                  identifier_expression a
                identifier_expression b
              identifier_expression c
            identifier_expression x
          identifier_expression y
)");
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

    TEST_CASE(accepts_redundant_operator_declarations) {
        auto const text = std::string{
            "program \"main\"; syntax operator left 5000 + add; syntax operator left 5000 + add; "
            "fn main() { return a + b; }"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, false);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
    }

    TEST_CASE(shared_operator_declarations_reject_conflicts) {
        auto const first = std::string{"module p.first; syntax operator left 5000 + add;"};
        auto [first_tokens, first_lines] = hk::tokenizer(first);
        auto first_errors = hk::error_list{};
        auto first_ctx = hk::parse_context{first, "first.hkm", first_lines, first_errors};
        auto first_it = first_tokens.cbegin();
        REQUIRE(hk::parse_top(first_it, first_ctx, false).has_value());

        auto const second = std::string{"module p.second; syntax operator right 5000 + add;"};
        auto [second_tokens, second_lines] = hk::tokenizer(second);
        auto second_errors = hk::error_list{};
        auto second_ctx = hk::parse_context{second, "second.hkm", second_lines, second_errors};
        second_ctx.operators = first_ctx.operators;
        auto second_it = second_tokens.cbegin();
        REQUIRE(hk::parse_top(second_it, second_ctx, false).has_failure());
        REQUIRE(second_errors.size() == 1);
        REQUIRE(second_errors[0].message() == "Duplicate operator declaration.");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .f()
    code_block
      return_statement
        operator_expression "!" binary
          identifier_expression a
          identifier_expression b
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .f()
    code_block
      return_statement
        call_expression ()
          operator_expression "!" post
            identifier_expression a
          identifier_expression b
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .f()
    code_block
      return_statement
        operator_expression "!" post
          identifier_expression a
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
  function_definition .first()
    code_block
      return_statement
  function_definition .second()
    code_block
      return_statement
        identifier_expression value
)");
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
)");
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

    TEST_CASE(build_guard_uses_prologue_operators_from_context) {
        auto const text = std::string{"if true and false"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        ctx.operators = hk::make_prologue_operator_table();
        using kind = hk::operator_table::kind_type;
        auto it = tokens.cbegin();

        auto result = hk::parse_build_guard(it, ctx);

        REQUIRE(result.has_value());
        REQUIRE((*result)->repr() ==
            "operator_expression \"and\" and\n"
            "  literal_expression true\n"
            "  literal_expression false\n");
        REQUIRE(ctx.operators.find("and", kind::binary).has_value());
        REQUIRE(errors.empty());
    }

    TEST_CASE(build_guard_rejects_operators_outside_the_prologue_set) {
        auto const text = std::string{"program \"main\" if 1 + 2"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, "main.hkm", lines, errors};
        ctx.operators = hk::make_prologue_operator_table();
        auto it = tokens.cbegin();

        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_failure());
        REQUIRE(errors.size() == 1);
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
        ctx.operators = hk::make_prologue_operator_table();
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE((*result)->repr() == R"(module
  module_declaration .example.main 12.34.56
    literal_expression true
  import_repository_declaration git "https://example.com/repo" "main"
  import_module_declaration ...sibling.child as alias
)");
    }

    TEST_CASE(parses_library_with_negated_guard_and_zip_import) {
        auto const text = std::string{
            "library \"util\" if not false\n"
            "import zip \"archive.zip\" if 1 != 2\n"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        ctx.operators = hk::make_prologue_operator_table();
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE(errors.empty());
        REQUIRE((*result)->repr() == R"(library
  library_declaration "util"
    operator_expression "not" not
      literal_expression false
  import_repository_declaration zip "archive.zip"
    operator_expression "!=" !=
      literal_expression 1
      literal_expression 2
)");
    }

    TEST_CASE(parses_literal_values_and_eof_semicolon) {
        auto const text = std::string{R"(program "a\"b" 1.2.* if 0x10 == 16)"};
        auto const path = std::filesystem::path{"main.hkm"};
        auto [tokens, lines] = hk::tokenizer(text);
        auto errors = hk::error_list{};
        auto ctx = hk::parse_context{text, path, lines, errors};
        ctx.operators = hk::make_prologue_operator_table();
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE((*result)->repr() == R"(program
  program_declaration "a\"b" 1.2.*
    operator_expression "==" ==
      literal_expression 0x10
      literal_expression 16
)");
        auto value = (*result)->declaration().build_guard->evaluate_expression(hk::datum_namespace{});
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
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
    identifier_expression compiler.enabled
)");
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
        ctx.operators = hk::make_prologue_operator_table();
        auto it = tokens.cbegin();
        auto result = hk::parse_top(it, ctx, true);

        REQUIRE(result.has_value());
        REQUIRE((*result)->repr() == R"(program
  program_declaration "main"
    operator_expression "==" ==
      literal_expression 1.*.*
      literal_expression 1.2.3
)");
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
