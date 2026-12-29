#pragma once

#include "parse_context.hpp"
#include "ast/expression_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::expression_node> parse_expression(token_iterator& it, parse_context& ctx);

} // namespace hk
