#include "function_definition_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

function_definition_node::function_definition_node(char const* first, fqname name) :
    node(first), name(std::move(name)) {}

std::string function_definition_node::repr_header() const
{
    auto r = std::format("function_definition {}(", name.string());
    auto separator = "";
    for (auto const& parameter : parameters) {
        r += std::format("{}{}: {}", separator, parameter.name, parameter.type.string());
        separator = ", ";
    }
    r += ')';

    if (return_type) {
        r += std::format(" -> {}", return_type->string());
    }
    return r;
}

generator<node *> function_definition_node::children() const
{
    if (body) {
        co_yield body.get();
    }
}

} // namespace hk::ast
