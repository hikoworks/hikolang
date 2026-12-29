#pragma once

#include "expression_node.hpp"

namespace hk::ast {

class return_statement_node : public node {
public:
    std::unique_ptr<expression_node> expression;

    return_statement_node(char const* first, char const* last);

    [[nodiscard]] generator<node *> children() const override;
};

} // namespace hk::ast
