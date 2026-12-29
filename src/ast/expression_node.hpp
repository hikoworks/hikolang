#pragma once

#include "node.hpp"

namespace hk::ast {

class expression_node : public node {
public:
    using node::node;
    ~expression_node() override;
};

} // namespace hk::ast
