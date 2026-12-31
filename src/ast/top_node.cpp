#include "top_node.hpp"

namespace hk::ast {

generator<node *> top_node::repr_children() const
{
    co_yield &declaration();

    for (auto const& ptr : remote_repositories) {
        co_yield ptr.get();
    }
    for (auto const& ptr : module_imports) {
        co_yield ptr.get();
    }
    for (auto const& ptr : library_imports) {
        co_yield ptr.get();
    }
    for (auto const& ptr : body) {
        co_yield ptr.get();
    }
}

} // namespace hk::ast
