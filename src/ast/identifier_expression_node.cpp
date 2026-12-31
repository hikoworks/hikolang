#include "identifier_expression_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

identifier_expression_node::identifier_expression_node(char const* first, char const* last, std::string name) :
    expression_node(first, last), name(std::move(name)) {}

std::string identifier_expression_node::repr_header() const
{
    return std::format("identifier_expression {}", name);
}

} // namespace hk::ast
