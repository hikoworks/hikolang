#include "literal_expression_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

literal_expression_node::literal_expression_node(char const* first, char const* last, std::string spelling,
    std::optional<datum> value) :
    expression_node(first, last), spelling(std::move(spelling)), value(std::move(value)) {}

std::string literal_expression_node::repr_header() const
{
    return std::format("literal_expression {}", spelling);
}

std::optional<datum> literal_expression_node::evaluate_expression(datum_namespace const&) const
{
    if (value) {
        return value;
    }
    return error("Literal cannot be evaluated during prologue scan.",
        "Use a supported literal value.");
}

} // namespace hk::ast
