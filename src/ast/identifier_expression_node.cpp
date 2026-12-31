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

std::optional<datum> identifier_expression_node::evaluate_expression(datum_namespace const& ctx) const
{
    if (auto value = ctx.get(fqname{std::format(".{}", name)})) {
        return *value;
    }
    return error(std::format("Unknown build-guard constant `.{}`.", name),
        "Define the constant or correct its name.");
}

} // namespace hk::ast
