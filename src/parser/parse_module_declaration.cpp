
#include "parse_module_declaration.hpp"
#include "parse_fqname.hpp"
#include "parse_build_guard.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::module_declaration_node> parse_module_declaration(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(it[0]);

    if (not ctx.matches(*it, "module")) {
        return tokens_did_not_match;
    }
    ++it;

    auto r = std::make_unique<ast::module_declaration_node>(first);

    if (auto node = parse_absolute_fqname(it, ctx)) {
        r->name = std::move(node).value();
    } else if (to_bool(node.error())) {
        return std::unexpected{node.error()};
    } else {
        return ctx.error(first, ctx.end(*it), "Missing module name.",
            "Add a fully qualified name after `module`.");
    }

    if (auto version = ctx.parse_version(it)) {
        r->version = *version;
    } else if (to_bool(version.error())) {
        return std::unexpected{version.error()};
    }

    if (auto optional_build_guard = parse_build_guard(it, ctx)) {
        r->build_guard = std::move(optional_build_guard).value();
    } else if (to_bool(optional_build_guard.error())) {
        return std::unexpected{optional_build_guard.error()};
    }

    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after statement.",
            "End the declaration with a semicolon or a newline.");
    }

    ++it;
    return r;
}

} // namespace hk
