
#include "parse_build_guard.hpp"
#include "parse_expression.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::expression_node> parse_build_guard(token_iterator& it, parse_context& ctx)
{
    if (not ctx.matches(*it, "if")) {
        return {};
    }
    ++it;

    auto expression = parse_expression(it, ctx);
    if (expression.has_failure()) {
        return parse_failure;
    }
    if (not expression) {
        return ctx.error(ctx.begin(*it), ctx.end(*it), "Missing expression.",
            "Add a build guard expression after `if`.");
    }
    return std::move(expression).value();
}


}
