#include "build_guard_unary_operator_node.hpp"
#include <utility>

namespace hk::ast {

std::string build_guard_unary_operator_node::repr_header() const
{
    auto const symbol = [this] {
        switch (op) {
        case op_type::_not: return "not";
        }
        std::unreachable();
    }();

    return std::format("build_guard_unary_operator {}", symbol);
}

} // namespace hk::ast
