#include "return_statement_node.hpp"

namespace hk::ast {

return_statement_node::return_statement_node(char const* first, char const* last) : node(first, last) {}

generator<node *> return_statement_node::children() const
{
    if (expression) {
        co_yield expression.get();
    }
}

} // namespace hk::ast
