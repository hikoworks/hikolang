#pragma once

#include "expression_node.hpp"

namespace hk::ast {

class literal_expression_node : public expression_node {
public:
    std::string spelling;
    std::optional<datum> value;
    literal_expression_node(char const* first, char const* last, std::string spelling, std::optional<datum> value = std::nullopt);
    [[nodiscard]] std::string repr_header() const override;
    [[nodiscard]] std::optional<datum> evaluate_expression(datum_namespace const& ctx) const override;
};

} // namespace hk::ast
