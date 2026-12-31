#include "library_declaration_node.hpp"
#include <format>

namespace hk::ast {

std::string library_declaration_node::repr_header() const
{
    auto r = std::format("library_declaration {:?}", filename_stem);
    if (not version.empty()) {
        r += std::format(" {}", version);
    }
    return r;
}

} // namespace hk::ast
