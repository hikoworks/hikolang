#include "import_library_declaration_node.hpp"
#include <format>

namespace hk::ast {

std::string import_library_declaration_node::repr_header() const
{
    return std::format("import_library_declaration {:?}", path.generic_string());
}

} // namespace hk::ast
