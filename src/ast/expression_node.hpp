#pragma once

#include "node.hpp"
#include "utility/datum.hpp"
#include "utility/datum_namespace.hpp"

namespace hk::ast {

class expression_node : public node {
public:
    using node::node;
    ~expression_node() override;

    [[nodiscard]] virtual std::optional<datum> evaluate_expression(datum_namespace const& ctx) const;
};

using expression_node_ptr = std::unique_ptr<expression_node>;

} // namespace hk::ast
