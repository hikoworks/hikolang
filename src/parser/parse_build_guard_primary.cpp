
#include "parse_build_guard_primary.hpp"
#include "parse_build_guard_expression.hpp"
#include "parse_fqname.hpp"
#include "ast/build_guard_variable_node.hpp"
#include "ast/build_guard_literal_node.hpp"
#include "ast/build_guard_unary_operator_node.hpp"

namespace hk {


[[nodiscard]] parse_result_ptr<ast::build_guard_expression_node> parse_build_guard_primary(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(*it);

    if (auto version = ctx.parse_version(it)) {
        return std::make_unique<ast::build_guard_literal_node>(first, ctx.begin(*it), *version);
    } else if (to_bool(version.error())) {
        return std::unexpected{version.error()};
    }

    if (*it == hk::token::kind_type::integer) {
        auto value = ctx.integer_value(*it);
        if (not value) {
            return std::unexpected{value.error()};
        }
        ++it;
        return std::make_unique<ast::build_guard_literal_node>(first, ctx.begin(*it), *value);
    }

    if (*it == hk::token::kind_type::double_quoted_string) {
        auto value = ctx.string_value(*it);
        if (not value) {
            return std::unexpected{value.error()};
        }
        ++it;
        return std::make_unique<ast::build_guard_literal_node>(first, ctx.begin(*it), std::move(*value));
    }

    if (ctx.matches(*it, "true")) {
        ++it;
        return std::make_unique<ast::build_guard_literal_node>(first, ctx.begin(*it), true);
    }

    if (ctx.matches(*it, "false")) {
        ++it;
        return std::make_unique<ast::build_guard_literal_node>(first, ctx.begin(*it), false);
    }

    if (ctx.matches(*it, "not")) {
        ++it;

        if (auto optional_primary = parse_build_guard_primary(it, ctx)) {
            if (auto optional_expr = parse_build_guard_expression(it, ctx, std::move(optional_primary).value(), 0)) {
                auto op = std::make_unique<ast::build_guard_unary_operator_node>(first, ctx.begin(*it), ast::build_guard_unary_operator_node::op_type::_not);
                op->rhs = std::move(optional_expr).value();
                return op;

            } else if (to_bool(optional_expr.error())) {
                return std::unexpected{optional_expr.error()};
            } else {
                std::unreachable();
            }

        } else if (to_bool(optional_primary.error())) {
            return std::unexpected{optional_primary.error()};
        } else {
            return ctx.error(first, ctx.begin(*it), "Missing expression.",
                "Add an operand after `not`.");
        }
    }

    if (*it == '(') {
        ++it;

        if (auto optional_primary = parse_build_guard_primary(it, ctx)) {
            if (auto optional_expr = parse_build_guard_expression(it, ctx, std::move(optional_primary).value(), 0)) {
                if (*it != ')') {
                    return ctx.error(first, ctx.begin(*it), "Missing closing parenthesis.",
                        "Close the parenthesized expression with `)`.");
                }
                ++it;

                return std::move(optional_expr).value();

            } else if (to_bool(optional_expr.error())) {
                return std::unexpected{optional_expr.error()};
            } else {
                std::unreachable();
            }

        } else if (to_bool(optional_primary.error())) {
            return std::unexpected{optional_primary.error()};
        } else {
            return ctx.error(first, ctx.begin(*it), "Missing expression.",
                "Add an expression inside the parentheses.");
        }
    }

    if (auto optional_name = parse_absolute_fqname(it, ctx)) {
        return std::make_unique<ast::build_guard_variable_node>(first, ctx.begin(*it), std::move(optional_name).value());
    } else if (to_bool(optional_name.error())) {
        return std::unexpected{optional_name.error()};
    }

    return tokens_did_not_match;
}


}
