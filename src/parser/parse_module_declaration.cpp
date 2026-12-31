
#include "parse_module_declaration.hpp"
#include "parse_fqname.hpp"
#include "parse_build_guard.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::module_declaration_node> parse_module_declaration(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(it[0]);

    auto const is_package = ctx.matches(*it, "package");
    if (not is_package and not ctx.matches(*it, "module")) {
        return {};
    }
    ++it;

    auto r = std::make_unique<ast::module_declaration_node>(first);

    if (auto node = parse_absolute_fqname(it, ctx)) {
        r->name = std::move(node).value();
    } else if (node.has_failure()) {
        return parse_failure;
    } else {
        return ctx.error(first, ctx.end(*it), "Missing module name.",
            "Add a fully qualified name after `module`.");
    }

    if (auto version = ctx.parse_version(it)) {
        r->version = *version;
    } else if (version.has_failure()) {
        return parse_failure;
    } else if (is_package) {
        return ctx.error(first, ctx.end(*it), "Missing package version.", "Add a version to the package declaration.");
    }

    if (auto optional_build_guard = parse_build_guard(it, ctx)) {
        r->build_guard = std::move(optional_build_guard).value();
    } else if (optional_build_guard.has_failure()) {
        return parse_failure;
    }

    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after statement.",
            "End the declaration with a semicolon or a newline.");
    }

    ++it;
    return r;
}

} // namespace hk
