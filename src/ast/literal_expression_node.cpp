#include "literal_expression_node.hpp"
#include <utility>

namespace hk::ast {

literal_expression_node::literal_expression_node(char const* first, char const* last, std::string spelling) :
    expression_node(first, last), spelling(std::move(spelling)) {}

} // namespace hk::ast
