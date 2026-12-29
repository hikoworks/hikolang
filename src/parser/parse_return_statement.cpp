#include "parse_return_statement.hpp"
#include "ast/identifier_expression_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::return_statement_node> parse_return_statement(token_iterator& it, parse_context& ctx)
{
    if (not ctx.matches(*it, "return")) {
        return {};
    }
    auto const first = ctx.begin(*it);
    ++it;
    auto r = std::make_unique<ast::return_statement_node>(first, nullptr);

    if (*it == token::kind_type::identifier) {
        auto value = ctx.identifier_value(*it);
        if (not value) {
            return ctx.error(ctx.begin(*it), ctx.end(*it), std::format("Insecure identifier `{}`.", ctx.spelling(*it)),
                "Use permitted Unicode characters and avoid mixing scripts.", std::format("{}", value.error()));
        }
        r->expression = std::make_unique<ast::identifier_expression_node>(ctx.begin(*it), ctx.end(*it), std::move(*value));
        ++it;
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
