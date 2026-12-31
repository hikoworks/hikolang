#pragma once

#include "code_block_node.hpp"
#include "utility/fqname.hpp"
#include <optional>
#include <vector>

namespace hk::ast {

class function_definition_node : public node {
public:
    struct parameter {
        std::string name;
        fqname type;
    };
    fqname name;
    std::vector<parameter> parameters;
    std::optional<fqname> return_type;
    std::unique_ptr<code_block_node> body;

    function_definition_node(char const* first, fqname name);

    [[nodiscard]] std::string repr_header() const override;
    [[nodiscard]] generator<node *> children() const override;
};

} // namespace hk::ast
