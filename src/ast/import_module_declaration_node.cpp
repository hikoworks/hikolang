#include "import_module_declaration_node.hpp"
#include <format>

namespace hk::ast {

std::string import_module_declaration_node::repr_header() const
{
    auto r = std::format("import_module_declaration {}", name.string());
    if (not as.string().empty()) {
        r += std::format(" as {}", as.string());
    }
    return r;
}

} // namespace hk::ast
