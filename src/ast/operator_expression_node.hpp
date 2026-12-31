#pragma once

#include "expression_node.hpp"
#include <vector>

namespace hk::ast {

class operator_expression_node : public expression_node {
public:
    std::string symbol;
    std::string function;
    std::vector<std::unique_ptr<expression_node>> operands;

    operator_expression_node(char const* first, char const* last, std::string symbol, std::string function);
    [[nodiscard]] std::string repr_header() const override;
    [[nodiscard]] generator<node *> children() const override;
    [[nodiscard]] std::optional<datum> evaluate_expression(datum_namespace const& ctx) const override;
};

} // namespace hk::ast
