#include "expression_node.hpp"

namespace hk::ast {

expression_node::~expression_node() = default;

std::optional<datum> expression_node::evaluate_expression(datum_namespace const&) const
{
    return error("Expression cannot be evaluated during prologue scan.",
        "Use a literal, a defined constant, or supported operators.");
}

} // namespace hk::ast
