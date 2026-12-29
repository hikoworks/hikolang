
#include "parse_import_module_declaration.hpp"
#include "parse_fqname.hpp"
#include "parse_build_guard.hpp"
#include "ast/build_guard_literal_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::import_module_declaration_node> parse_import_module_declaration(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(*it);

    if (not ctx.matches(it[0], "import")) {
        return tokens_did_not_match;
    }
    ++it;

    auto r = std::make_unique<ast::import_module_declaration_node>(first);

    if (auto name = parse_relative_fqname(it, ctx)) {
        r->name = std::move(name).value();
    } else if (name.error() == parse_failure::no_match) {
        return ctx.error(first, ctx.end(*it), "Missing module name.",
            "Add a module name after `import`.");
    } else {
        return std::unexpected{name.error()};
    }

    if (ctx.matches(*it, "as")) {
        ++it;
        if (auto as = parse_relative_fqname(it, ctx)) {
            r->as = std::move(as).value();
        } else if (to_bool(as.error())) {
            return std::unexpected{as.error()};
        } else {
            return ctx.error(first, ctx.end(*it), "Missing import alias.",
                "Add a name after `as`.");
        }
    }

    if (auto optional_build_guard = parse_build_guard(it, ctx)) {
        r->build_guard = std::move(optional_build_guard).value();
    } else if (to_bool(optional_build_guard.error())) {
        return std::unexpected{optional_build_guard.error()};
    }

    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after statement.",
            "End the import with a semicolon or a newline.");
    }

    ++it;
    return r;
}

} // namespace hk