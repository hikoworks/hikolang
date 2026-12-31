#pragma once

#include "expression_node.hpp"
#include <string>

namespace hk::ast {

class identifier_expression_node : public expression_node {
public:
    std::string name;

    identifier_expression_node(char const* first, char const* last, std::string name);
    [[nodiscard]] std::string repr_header() const override;
    [[nodiscard]] std::optional<datum> evaluate_expression(datum_namespace const& ctx) const override;
};

} // namespace hk::ast
