
#include "parse_top.hpp"
#include "parse_import_module_declaration.hpp"
#include "parse_import_repository_declaration.hpp"
//#include "parse_import_library_declaration.hpp"
#include "parse_module_declaration.hpp"
#include "parse_program_declaration.hpp"
#include "parse_library_declaration.hpp"
#include "ast/module_node.hpp"
#include "ast/program_node.hpp"
#include "ast/library_node.hpp"

namespace hk {

[[nodiscard]] static parse_result<void> check_statement_tokens(token_iterator it, parse_context& ctx)
{
    for (; *it != '\0' and *it != ';'; ++it) {
        using enum hk::token::kind_type;
        auto const message = [&]() -> std::string_view {
            switch (it->kind()) {
            case unexpected_character_error: return "unexpected character";
            case eof_in_utf8_sequence_error: return "incomplete UTF-8 sequence";
            case utf8_sequence_error: return "invalid UTF-8 sequence";
            case mismatched_closing_paren_error: return "mismatched parenthesis";
            case mismatched_closing_bracket_error: return "mismatched bracket";
            case mismatched_closing_brace_error: return "mismatched brace";
            case line_directive_missing_line_number_error: return "invalid line number";
            case line_directive_missing_line_feed_error: return "missing line feed in directive";
            case line_directive_missing_file_name_error: return "missing file name in directive";
            case line_directive_invalid_file_name_error: return "invalid escape sequence in file name";
            case double_quoted_string_eof_error:
            case single_quoted_string_eof_error:
            case backtick_quoted_string_eof_error: return "unterminated string";
            case block_comment_eof_error:
            case doc_comment_eof_error: return "unterminated comment";
            default: return {};
            }
        }();
        if (not message.empty()) {
            return ctx.error(ctx.begin(*it), ctx.end(*it), std::string{message},
                "Check the highlighted text for invalid characters, delimiters, or incomplete syntax.");
        }
    }
    return {};
}

[[nodiscard]] parse_result_ptr<ast::top_node> parse_top(token_iterator& it, parse_context &ctx, bool only_prologue)
{
    if (auto result = check_statement_tokens(it, ctx); not result) {
        return std::unexpected{result.error()};
    }
    auto const first = ctx.begin(*it);
    auto r = std::unique_ptr<ast::top_node>{};
    if (auto module_node = parse_module_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::module_node>(first, std::move(module_node).value());
        r = std::move(r_);

    } else if (to_bool(module_node.error())) {
        return std::unexpected{module_node.error()};

    } else if (auto program_node = parse_program_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::program_node>(first, std::move(program_node).value());
        r = std::move(r_);

    } else if (to_bool(program_node.error())) {
        return std::unexpected{program_node.error()};

    } else if (auto library_node = parse_library_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::library_node>(first, std::move(library_node).value());
        r = std::move(r_);

    } else if (to_bool(library_node.error())) {
        return std::unexpected{library_node.error()};

    } else {
        return ctx.error(first, ctx.end(*it), "Missing top-level declaration.",
            "Start the file with a module, program, or library declaration.");
    }

    while (ctx.matches(*it, "import")) {
        if (auto result = check_statement_tokens(it, ctx); not result) {
            return std::unexpected{result.error()};
        }
        auto const first = ctx.begin(*it);

        // parse_import_repository_declaration() must be executed before
        // parse_import_module_declaration() so that it can handle modules
        // that start with `zip` or `git`.
        if (auto remote_repository = parse_import_repository_declaration(it, ctx)) {
            r->remote_repositories.push_back(std::move(remote_repository).value());

        } else if (to_bool(remote_repository.error())) {
            return std::unexpected{remote_repository.error()};

        } else if (auto import_module = parse_import_module_declaration(it, ctx)) {
            r->module_imports.push_back(std::move(import_module).value());

        } else if (to_bool(import_module.error())) {
            return std::unexpected{import_module.error()};

        } else {
            return ctx.error(first, ctx.end(*it), "Invalid prologue statement.",
                "Check the syntax of the import declaration.");
        }
    }

    if (ctx.has_errors()) {
        return std::unexpected{parse_failure::reported};
    }

    if (only_prologue) {
        // If we are only parsing the prologue, we stop here.
        auto const last = ctx.begin(*it);
        r->last = last;
        return r;
    }

    auto const last = ctx.begin(*it);
    r->last = last;
    return r;
}

}
