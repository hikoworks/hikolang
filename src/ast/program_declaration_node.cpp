#include "program_declaration_node.hpp"
#include <format>

namespace hk::ast {

std::string program_declaration_node::repr_header() const
{
    auto r = std::format("program_declaration {:?}", filename_stem);
    if (not version.empty()) {
        r += std::format(" {}", version);
    }
    return r;
}

} // namespace hk::ast
