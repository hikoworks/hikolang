#pragma once

#include "expression_node.hpp"

namespace hk::ast {

class literal_expression_node : public expression_node {
public:
    std::string spelling;
    literal_expression_node(char const* first, char const* last, std::string spelling);
};

} // namespace hk::ast
