
#include "parse_build_guard.hpp"
#include "parse_build_guard_expression.hpp"
#include "parse_build_guard_primary.hpp"

namespace hk {


[[nodiscard]] parse_result_ptr<ast::build_guard_expression_node> parse_build_guard(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(*it);

    if (not ctx.matches(*it, "if")) {
        return {};
    }
    ++it;

    if (auto node = parse_build_guard_primary(it, ctx)) {
        if (auto top_node = parse_build_guard_expression(it, ctx, std::move(node).value(), 0)) {
            return std::move(top_node).value();
        } else if (top_node.has_failure()) {
            return parse_failure;
        } else {
            std::unreachable();
        }

    } else if (node.has_failure()) {
        return parse_failure;
    } else {
        return ctx.error(ctx.begin(*it), ctx.end(*it), "Missing expression.",
            "Add a build guard expression after `if`.");
    }
}


}
