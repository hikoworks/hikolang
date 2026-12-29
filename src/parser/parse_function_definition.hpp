#pragma once

#include "parse_context.hpp"
#include "parse_result.hpp"
#include "ast/function_definition_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::function_definition_node> parse_function_definition(token_iterator& it, parse_context& ctx);

} // namespace hk
