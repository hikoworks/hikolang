
#include "parse_top.hpp"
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

namespace hk {

[[nodiscard]] parse_result_ptr<ast::top_node> parse_top(token_iterator& it, parse_context &ctx, bool only_prologue)
{
    if (not ctx.check_statement_tokens(it)) {
        return parse_failure;
    }
    auto const first = ctx.begin(*it);
    auto remote_repositories = std::vector<ast::import_repository_declaration_node_ptr>{};
    auto module_imports = std::vector<ast::import_module_declaration_node_ptr>{};
    auto parse_imports = [&]() -> bool {
        while (ctx.matches(*it, "import")) {
            if (not ctx.check_statement_tokens(it)) {
                return false;
            }
            auto const import_first = ctx.begin(*it);
            if (auto remote = parse_import_repository_declaration(it, ctx)) {
                remote_repositories.push_back(std::move(remote).value());
            } else if (remote.has_failure()) {
                return false;
            } else if (auto module = parse_import_module_declaration(it, ctx)) {
                module_imports.push_back(std::move(module).value());
            } else if (module.has_failure()) {
                return false;
            } else {
                ctx.error(import_first, ctx.end(*it), "Invalid prologue statement.", "Check the syntax of the import declaration.");
                return false;
            }
        }
        return true;
    };
    if (not parse_imports()) {
        return parse_failure;
    }

    auto r = std::unique_ptr<ast::top_node>{};
    if (auto module_node = parse_module_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::module_node>(first, std::move(module_node).value());
        r = std::move(r_);

    } else if (module_node.has_failure()) {
        return parse_failure;

    } else if (auto program_node = parse_program_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::program_node>(first, std::move(program_node).value());
        r = std::move(r_);

    } else if (program_node.has_failure()) {
        return parse_failure;

    } else if (auto library_node = parse_library_declaration(it, ctx)) {
        auto r_ = std::make_unique<ast::library_node>(first, std::move(library_node).value());
        r = std::move(r_);

    } else if (library_node.has_failure()) {
        return parse_failure;

    } else {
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
