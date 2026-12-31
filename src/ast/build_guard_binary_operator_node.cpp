#include "build_guard_binary_operator_node.hpp"
#include <utility>

namespace hk::ast {

std::string build_guard_binary_operator_node::repr_header() const
{
    auto const symbol = [this] {
        switch (op) {
        case op_type::_and: return "and";
        case op_type::_or: return "or";
        case op_type::in: return "in";
        case op_type::not_in: return "not in";
        case op_type::eq: return "==";
        case op_type::ne: return "!=";
        case op_type::lt: return "<";
        case op_type::gt: return ">";
        case op_type::le: return "<=";
        case op_type::ge: return ">=";
        }
        std::unreachable();
    }();

    return std::format("build_guard_binary_operator {}", symbol);
}

} // namespace hk::ast
