
#include "parse_build_guard_binary_operator.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::build_guard_binary_operator_node>
parse_build_guard_binary_operator(token_iterator& it, parse_context& ctx)
{
    using enum ast::build_guard_binary_operator_node::op_type;

    auto const first = ctx.begin(*it);
    auto last = ctx.end(*it);
    auto kind = _and;

    if (ctx.matches(it[0], "and")) {
        kind = _and;
    } else if (ctx.matches(it[0], "or")) {
        kind = _or;
    } else if (ctx.matches(it[0], "in")) {
        kind = in;
    } else if (ctx.matches(it[0], "not") and ctx.matches(it[1], "in")) {
        kind = not_in;
        ++it;
    } else if (ctx.matches(it[0], "==")) {
        kind = eq;
    } else if (ctx.matches(it[0], "!=")) {
        kind = ne;
    } else if (ctx.matches(it[0], "<")) {
        kind = lt;
    } else if (ctx.matches(it[0], ">")) {
        kind = gt;
    } else if (ctx.matches(it[0], "<=")) {
        kind = le;
    } else if (ctx.matches(it[0], ">=")) {
        kind = ge;
    } else {
        return tokens_did_not_match;
    }

    ++it;
    return std::make_unique<ast::build_guard_binary_operator_node>(first, last, kind);
}

} // namespace hk