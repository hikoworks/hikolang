#include "identifier_expression_node.hpp"
#include <utility>

namespace hk::ast {

identifier_expression_node::identifier_expression_node(char const* first, char const* last, std::string name) :
    expression_node(first, last), name(std::move(name)) {}

} // namespace hk::ast
