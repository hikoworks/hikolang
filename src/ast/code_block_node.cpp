#include "code_block_node.hpp"

namespace hk::ast {

code_block_node::code_block_node(char const* first) : node(first) {}

generator<node *> code_block_node::children() const
{
    for (auto const& statement : statements) {
        co_yield statement.get();
    }
}

} // namespace hk::ast
