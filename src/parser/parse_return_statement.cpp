#include "parse_return_statement.hpp"
#include "parse_expression.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::return_statement_node> parse_return_statement(token_iterator& it, parse_context& ctx)
{
    if (not ctx.matches(*it, "return")) {
        return {};
    }
    auto const first = ctx.begin(*it);
    ++it;
    auto r = std::make_unique<ast::return_statement_node>(first, nullptr);

    auto expression = parse_expression(it, ctx);
    if (expression.has_failure()) {
        return parse_failure;
    }
    if (expression) {
        r->expression = std::move(expression).value();
    }

    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after return statement.",
            "End the return statement with a semicolon or a newline.");
    }
    r->last = ctx.end(*it);
    ++it;
    return r;
}

} // namespace hk
