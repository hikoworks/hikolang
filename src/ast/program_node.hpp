
#pragma once

#include "top_node.hpp"
#include "program_declaration_node.hpp"

namespace hk::ast {

class program_node : public top_node {
public:
    program_node(char const* first, std::unique_ptr<program_declaration_node> declaration) : top_node(first), _declaration(std::move(declaration)) {}

    [[nodiscard]] std::string repr_header() const override;

    [[nodiscard]] top_declaration_node &declaration() const override
    {
        return *_declaration;
    }

    [[nodiscard]] generator<node *> children() const override
    {
        for (auto _ : top_node::children()) {
            co_yield _;
        }
        
        co_yield _declaration.get();
    }

    [[nodiscard]] logic enabled() noexcept override
    {
        assert(_declaration != nullptr);
        return _declaration->enabled();
    }

private:
    std::unique_ptr<program_declaration_node> _declaration;
};

using program_node_ptr = std::unique_ptr<program_node>;

} // namespace hk::ast
