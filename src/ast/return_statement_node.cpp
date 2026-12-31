#include "return_statement_node.hpp"

namespace hk::ast {

return_statement_node::return_statement_node(char const* first, char const* last) : node(first, last) {}

std::string return_statement_node::repr_header() const
{
    return "return_statement";
}

generator<node *> return_statement_node::children() const
{
    if (expression) {
        co_yield expression.get();
    }
}

} // namespace hk::ast
