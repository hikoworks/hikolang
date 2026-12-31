
#include "node.hpp"
#include "repository/source.hpp"
#include "repository/repository.hpp"
#include "parser/parse_context.hpp"

namespace hk::ast {


std::nullopt_t node::error(std::string message, std::string explanation, std::string debug_information) const
{
    auto ctx = parse_context{source().text(), source().path(), source().lines(), source().errors(), source().repository().warnings};
    ctx.print_diagnostics = source().repository().print_diagnostics;
    ctx.error(first, last, std::move(message), std::move(explanation), std::move(debug_information));
    return std::nullopt;
}

bool node::warning(std::string warning_keyword, std::string message, std::string explanation, std::string debug_information) const
{
    auto ctx = parse_context{source().text(), source().path(), source().lines(), source().errors(), source().repository().warnings};
    ctx.print_diagnostics = source().repository().print_diagnostics;
    return ctx.warning(first, last, std::move(warning_keyword), std::move(message), std::move(explanation), std::move(debug_information));
}

std::string node::repr() const
{
    auto r = std::string{};
    append_repr(r, 0);
    return r;
}

void node::append_repr(std::string& out, std::size_t depth) const
{
    out.append(depth * 2, ' ');
    out += repr_header();
    out += '\n';

    for (auto const *child : repr_children()) {
        assert(child != nullptr);
        child->append_repr(out, depth + 1);
    }
}

bool node::evaluate_build_guard(datum_namespace const& ctx)
{
    auto failed = false;

    for (auto child_ptr : children()) {
        assert(child_ptr != nullptr);
        if (auto r = child_ptr->evaluate_build_guard(ctx); not r) {
            failed = true;
        }
    }

    return not failed;
}

}