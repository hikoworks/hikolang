#pragma once

#include "code_block_node.hpp"
#include "utility/fqname.hpp"

namespace hk::ast {

class function_definition_node : public node {
public:
    fqname name;
    std::unique_ptr<code_block_node> body;

    function_definition_node(char const* first, fqname name);

    [[nodiscard]] generator<node *> children() const override;
};

} // namespace hk::ast
