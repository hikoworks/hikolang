#include "literal_expression_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

literal_expression_node::literal_expression_node(char const* first, char const* last, std::string spelling) :
    expression_node(first, last), spelling(std::move(spelling)) {}

std::string literal_expression_node::repr_header() const
{
    return std::format("literal_expression {}", spelling);
}

} // namespace hk::ast
