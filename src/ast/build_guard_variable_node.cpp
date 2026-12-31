#include "build_guard_variable_node.hpp"
#include <format>

namespace hk::ast {

std::string build_guard_variable_node::repr_header() const
{
    return std::format("build_guard_variable {}", name.string());
}

} // namespace hk::ast
