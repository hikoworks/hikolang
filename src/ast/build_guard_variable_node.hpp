
#pragma once

#include "build_guard_expression_node.hpp"
#include "utility/fqname.hpp"
#include <utility>

namespace hk::ast {

class build_guard_variable_node : public build_guard_expression_node {
public:
    fqname name;

    build_guard_variable_node(char const *first, char const *last, fqname name) : build_guard_expression_node(first, last), name(std::move(name)) {}

    [[nodiscard]] std::string repr_header() const override;

    [[nodiscard]] std::optional<datum> evaluate_expression(datum_namespace const& ctx) const override
    {
        if (auto optional_value = ctx.get(name)) {
            return *optional_value;
        } else {
            return error(std::format("Unknown build-guard constant `{}`.", name),
                "Define the constant or correct its name.");
        }
    }

};

}