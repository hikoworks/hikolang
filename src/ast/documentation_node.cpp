#include "documentation_node.hpp"
#include <format>

namespace hk::ast {

std::string documentation_node::repr_header() const
{
    return std::format("documentation {:?}", _text);
}

} // namespace hk::ast
