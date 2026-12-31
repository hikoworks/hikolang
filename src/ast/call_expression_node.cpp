#include "call_expression_node.hpp"
#include <utility>

namespace hk::ast {

call_expression_node::call_expression_node(char const* first, char const* last, bool index, std::unique_ptr<expression_node> callee) :
    expression_node(first, last), index(index), callee(std::move(callee)) {}

std::string call_expression_node::repr_header() const
{
    return index ? "call_expression []" : "call_expression ()";
}

generator<node *> call_expression_node::children() const
{
    co_yield callee.get();
    for (auto const& argument : arguments) {
        co_yield argument.get();
    }
}

} // namespace hk::ast
