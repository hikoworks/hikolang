#pragma once

#include "node.hpp"
#include <vector>

namespace hk::ast {

class code_block_node : public node {
public:
    std::vector<node_ptr> statements;

    code_block_node(char const* first);

    [[nodiscard]] std::string repr_header() const override;
    [[nodiscard]] generator<node *> children() const override;
};

} // namespace hk::ast
