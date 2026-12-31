#include "parse_expression.hpp"
#include "ast/call_expression_node.hpp"
#include "ast/identifier_expression_node.hpp"
#include "ast/literal_expression_node.hpp"
#include "ast/operator_expression_node.hpp"
#include "parse_fqname.hpp"
#include <limits>

namespace hk {

namespace {

std::optional<operator_table::find_result> find_operator(
    token const& t, parse_context& ctx, operator_table::kind_type kind)
{
    if (t == token::kind_type::identifier) {
        auto value = ctx.identifier_value(t);
        if (value) {
            return ctx.operators.find(*value, kind);
        }
        return std::nullopt;
    }
    if (t == token::kind_type::op) {
        return ctx.operators.find(ctx.spelling(t), kind);
    }
    return std::nullopt;
}

parse_result_ptr<ast::expression_node> parse_expression_impl(
    token_iterator& it, parse_context& ctx, size_t limit, bool inclusive)
{
    using kind = operator_table::kind_type;
    auto const allows = [&](size_t p) { return p < limit or (inclusive and p == limit); };
    auto const first = ctx.begin(*it);
    std::unique_ptr<ast::expression_node> lhs;
    auto prefix = find_operator(*it, ctx, kind::prefix);
    if (prefix) {
        auto symbol = std::string{ctx.spelling(*it)};
        ++it;
        auto operand = parse_expression_impl(it, ctx, prefix->precedence, true);
        if (operand.has_failure()) {
            return parse_failure;
        }
        if (not operand) {
            return ctx.error(first, ctx.end(*it), "Missing prefix operand.", "Add an expression after the operator.");
        }
        auto result = std::make_unique<ast::operator_expression_node>(first, (*operand)->last, std::move(symbol), prefix->function);
        result->operands.push_back(std::move(operand).value());
        lhs = std::move(result);
    } else if (*it == token::kind_type::integer or *it == token::kind_type::floating_point or
        *it == token::kind_type::version) {
        auto version = ctx.parse_version(it);
        if (version) {
            auto const last = ctx.end(it[-1]);
            lhs = std::make_unique<ast::literal_expression_node>(first, last,
                std::string{first, last}, datum{*version});
        } else if (version.has_failure()) {
            return parse_failure;
        } else if (*it == token::kind_type::integer) {
            auto value = ctx.integer_value(*it);
            if (not value) {
                return parse_failure;
            }
            auto const last = ctx.end(*it);
            ++it;
            lhs = std::make_unique<ast::literal_expression_node>(first, last,
                std::string{first, last}, datum{*value});
        } else {
            auto const last = ctx.end(*it);
            lhs = std::make_unique<ast::literal_expression_node>(first, last, std::string{first, last});
            ++it;
        }
    } else if (ctx.matches(*it, "true") or ctx.matches(*it, "false")) {
        auto const value = ctx.matches(*it, "true");
        auto const last = ctx.end(*it);
        ++it;
        lhs = std::make_unique<ast::literal_expression_node>(first, last,
            std::string{first, last}, datum{value});
    } else if (*it == token::kind_type::identifier) {
        auto name = parse_relative_fqname(it, ctx);
        if (name.has_failure()) {
            return parse_failure;
        }
        if (not name) {
            return {};
        }
        lhs = std::make_unique<ast::identifier_expression_node>(first, ctx.begin(*it), name->string());
    } else if (*it == token::kind_type::double_quoted_string or *it == token::kind_type::single_quoted_string) {
        auto value = ctx.string_value(*it);
        if (not value) {
            return parse_failure;
        }
        auto const last = ctx.end(*it);
        ++it;
        lhs = std::make_unique<ast::literal_expression_node>(first, last,
            std::string{first, last}, datum{std::move(*value)});
    } else if (*it == '(') {
        ++it;
        auto inner = parse_expression_impl(it, ctx, std::numeric_limits<size_t>::max(), true);
        if (inner.has_failure()) {
            return parse_failure;
        }
        if (not inner or *it != ')') {
            return ctx.error(first, ctx.end(*it), "Invalid parenthesized expression.", "Enclose an expression in parentheses.");
        }
        lhs = std::move(inner).value();
        ++it;
    } else {
        return {};
    }

    while (true) {
        if ((*it == '(' or *it == '[') and allows(1000)) {
            auto const index = *it == '[';
            auto const closing = index ? ']' : ')';
            auto const call_first = lhs->first;
            auto call = std::make_unique<ast::call_expression_node>(call_first, nullptr, index, std::move(lhs));
            ++it;
            while (*it != closing) {
                auto argument = parse_expression_impl(it, ctx, std::numeric_limits<size_t>::max(), true);
                if (argument.has_failure()) {
                    return parse_failure;
                }
                if (not argument) {
                    return ctx.error(ctx.begin(*it), ctx.end(*it), "Missing call argument.", "Add an expression or close the argument list.");
                }
                call->arguments.push_back(std::move(argument).value());
                if (*it != ',') {
                    break;
                }
                ++it;
            }
            if (*it != closing) {
                return ctx.error(ctx.begin(*it), ctx.end(*it), "Unclosed call argument list.", "Separate arguments with commas and close the list.");
            }
            call->last = ctx.end(*it);
            ++it;
            lhs = std::move(call);
            continue;
        }
        auto suffix = find_operator(*it, ctx, kind::suffix);
        auto binary = find_operator(*it, ctx, kind::binary);
        auto const& next = it[1];
        auto const can_start_operand = next == token::kind_type::identifier or
            next == token::kind_type::integer or next == token::kind_type::floating_point or
            next == token::kind_type::double_quoted_string or next == token::kind_type::single_quoted_string or
            next == '(' or find_operator(next, ctx, kind::prefix).has_value();
        auto op = binary;
        if (suffix and binary and can_start_operand) {
            if (suffix->precedence == binary->precedence) {
                if (not allows(suffix->precedence)) {
                    break;
                }
                return ctx.error(ctx.begin(*it), ctx.end(*it), "Ambiguous operator.",
                    "The suffix and binary forms have equal precedence.");
            }
            if (suffix->precedence < binary->precedence) {
                op = suffix;
            }
        } else if (suffix and (not binary or not can_start_operand)) {
            op = suffix;
        }
        if (not op or not allows(op->precedence)) {
            break;
        }
        auto symbol = std::string{ctx.spelling(*it)};
        auto const op_end = ctx.end(*it);
        ++it;
        auto result = std::make_unique<ast::operator_expression_node>(lhs->first, op_end, std::move(symbol), op->function);
        result->operands.push_back(std::move(lhs));
        if (op->kind != kind::suffix) {
            auto rhs = parse_expression_impl(it, ctx, op->precedence,
                op->associativity == operator_table::associativity_type::right);
            if (rhs.has_failure()) {
                return parse_failure;
            }
            if (not rhs) {
                return ctx.error(ctx.begin(*it), ctx.end(*it), "Missing operator operand.", "Add an expression after the operator.");
            }
            result->last = (*rhs)->last;
            result->operands.push_back(std::move(rhs).value());
        }
        lhs = std::move(result);
    }
    return lhs;
}

} // namespace

parse_result_ptr<ast::expression_node> parse_expression(token_iterator& it, parse_context& ctx)
{
    return parse_expression_impl(it, ctx, std::numeric_limits<size_t>::max(), true);
}

} // namespace hk
