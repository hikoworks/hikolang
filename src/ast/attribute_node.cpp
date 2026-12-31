#include "attribute_node.hpp"
#include <format>

namespace hk::ast {

std::string attribute_node::repr_header() const
{
    return std::format("attribute {}", _name);
}

} // namespace hk::ast
