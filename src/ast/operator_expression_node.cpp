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

} // namespace hk::ast
