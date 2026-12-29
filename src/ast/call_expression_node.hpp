#pragma once

#include "expression_node.hpp"
#include <vector>

namespace hk::ast {

class call_expression_node : public expression_node {
public:
    bool index;
    std::unique_ptr<expression_node> callee;
    std::vector<std::unique_ptr<expression_node>> arguments;

    call_expression_node(char const* first, char const* last, bool index, std::unique_ptr<expression_node> callee);
    [[nodiscard]] generator<node *> children() const override;
};

} // namespace hk::ast
