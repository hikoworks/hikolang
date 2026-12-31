#include "operator_expression_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

operator_expression_node::operator_expression_node(char const* first, char const* last, std::string symbol, std::string function) :
    expression_node(first, last), symbol(std::move(symbol)), function(std::move(function)) {}

std::string operator_expression_node::repr_header() const
{
    return std::format("operator_expression {:?} {}", symbol, function);
}

generator<node *> operator_expression_node::children() const
{
    for (auto const& operand : operands) {
        co_yield operand.get();
    }
}

std::optional<datum> operator_expression_node::evaluate_expression(datum_namespace const& ctx) const
{
    auto values = std::vector<datum>{};
    for (auto const& operand : operands) {
        auto value = operand->evaluate_expression(ctx);
        if (not value) {
            return std::nullopt;
        }
        values.push_back(std::move(*value));
    }

    try {
        if (symbol == "not" and values.size() == 1) {
            return not values[0];
        }
        if (values.size() == 2) {
            if (symbol == "and") {
                return static_cast<bool>(values[0]) and static_cast<bool>(values[1]);
            }
            if (symbol == "or") {
                return static_cast<bool>(values[0]) or static_cast<bool>(values[1]);
            }
            if (symbol == "==") {
                return values[0] == values[1];
            }
            if (symbol == "!=") {
                return values[0] != values[1];
            }
        }
    } catch (std::invalid_argument const&) {
        auto const detail = [&] {
            if (values.size() == 2) {
                return std::format("lhs: {}, rhs: {}", values[0].repr(), values[1].repr());
            }
            return values.empty() ? std::string{} : std::format("operand: {}", values[0].repr());
        }();
        return error("Invalid operand types in build guard.",
            "Use operands compatible with the operator.", detail);
    }

    return error("Unsupported operator expression during prologue scan.",
        "Use `and`, `or`, `not`, `==`, or `!=` in a prologue expression.");
}

} // namespace hk::ast
