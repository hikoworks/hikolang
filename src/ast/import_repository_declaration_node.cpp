#include "import_repository_declaration_node.hpp"
#include <format>
#include <utility>

namespace hk::ast {

std::string import_repository_declaration_node::repr_header() const
{
    switch (url.kind()) {
    case repository_type::none:
        return "import_repository_declaration";
    case repository_type::git:
        return std::format("import_repository_declaration git {:?} {:?}", url.url(), url.rev());
    case repository_type::zip:
        return std::format("import_repository_declaration zip {:?}", url.url());
    }
    std::unreachable();
}

} // namespace hk::ast
