#include "function_definition_node.hpp"
#include <utility>

namespace hk::ast {

function_definition_node::function_definition_node(char const* first, fqname name) :
    node(first), name(std::move(name)) {}

generator<node *> function_definition_node::children() const
{
    if (body) {
        co_yield body.get();
    }
}

} // namespace hk::ast
