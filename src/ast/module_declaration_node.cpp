#include "module_declaration_node.hpp"
#include <format>

namespace hk::ast {

std::string module_declaration_node::repr_header() const
{
    auto r = std::format("module_declaration {}", name.string());
    if (not version.empty()) {
        r += std::format(" {}", version);
    }
    return r;
}

} // namespace hk::ast
