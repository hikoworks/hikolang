
#include "parse_top.hpp"
#include "utility.hpp"
#include "parse_import_module_declaration.hpp"
#include "parse_import_repository_declaration.hpp"
//#include "parse_import_library_declaration.hpp"
#include "parse_module_declaration.hpp"
#include "parse_program_declaration.hpp"
#include "parse_library_declaration.hpp"
#include "parse_function_definition.hpp"
#include "parse_syntax_operator.hpp"
#include "ast/module_node.hpp"
#include "ast/program_node.hpp"
#include "ast/library_node.hpp"
#include <utility>
#include <variant>

namespace hk {

[[nodiscard]] parse_result_ptr<ast::top_node> parse_top(token_iterator& it, parse_context &ctx, bool only_prologue)
{
    if (not ctx.check_statement_tokens(it)) {
        return parse_failure;
    }
    auto const first = ctx.begin(*it);
    auto remote_repositories = std::vector<ast::import_repository_declaration_node_ptr>{};
    auto module_imports = std::vector<ast::import_module_declaration_node_ptr>{};
    auto parse_imports = [&] -> bool {
        while (ctx.matches(*it, "import")) {
            if (not ctx.check_statement_tokens(it)) {
                return false;
            }
            auto const import_first = ctx.begin(*it);
            auto imported = parse_any(it, ctx,
                parse_import_repository_declaration, parse_import_module_declaration);
            switch (imported.index()) {
            case 1:
                remote_repositories.push_back(std::move(std::get<1>(imported)).value());
                break;
            case 2:
                module_imports.push_back(std::move(std::get<2>(imported)).value());
                break;
            case 3:
                consume_statement_after_error(it);
                break;
            case 4:
            default:
                ctx.error(import_first, ctx.end(*it), "Invalid prologue statement.",
                    "Check the syntax of the import declaration.");
                return false;
            }
        }
        return true;
    };
    if (not parse_imports()) {
        return parse_failure;
    }

    auto declaration = parse_any(it, ctx,
        parse_module_declaration, parse_program_declaration, parse_library_declaration);
    auto r = std::unique_ptr<ast::top_node>{};
    switch (declaration.index()) {
    case 1:
        r = std::make_unique<ast::module_node>(first, std::move(std::get<1>(declaration)).value());
        break;
    case 2:
        r = std::make_unique<ast::program_node>(first, std::move(std::get<2>(declaration)).value());
        break;
    case 3:
        r = std::make_unique<ast::library_node>(first, std::move(std::get<3>(declaration)).value());
        break;
    case 4:
        return parse_failure;
    case 5:
    default:
        return ctx.error(first, ctx.end(*it), "Missing top-level declaration.",
            "Start the file with a module, program, or library declaration.");
    }

    if (not parse_imports()) {
        return parse_failure;
    }
    r->remote_repositories = std::move(remote_repositories);
    r->module_imports = std::move(module_imports);

    if (ctx.has_errors()) {
        return parse_failure;
    }

    if (only_prologue) {
        // If we are only parsing the prologue, we stop here.
        auto const last = ctx.begin(*it);
        r->last = last;
        return r;
    }

    while (*it != '\0') {
        if (not ctx.check_statement_tokens(it)) {
            return parse_failure;
        }
        if (ctx.matches(*it, "syntax")) {
            if (not parse_syntax_operator(it, ctx)) {
                return parse_failure;
            }
            continue;
        }
        if (not ctx.matches(*it, "fn")) {
            return ctx.error(ctx.begin(*it), ctx.end(*it), "Expected a function definition.",
                "Add a function definition after the prologue.");
        }
        auto function = parse_function_definition(it, ctx);
        if (not function) {
            return parse_failure;
        }
        r->body.push_back(std::move(function).value());
        if (*it == ';' and ctx.spelling(*it) != ";") {
            ++it;
        }
    }

    auto const last = ctx.begin(*it);
    r->last = last;
    return r;
}

}
