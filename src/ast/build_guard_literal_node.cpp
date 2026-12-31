#include "build_guard_literal_node.hpp"
#include <format>

namespace hk::ast {

std::string build_guard_literal_node::repr_header() const
{
    return std::format("build_guard_literal {}", value.repr());
}

} // namespace hk::ast
