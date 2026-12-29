#pragma once

#include "parse_context.hpp"
#include "parse_result.hpp"
#include "ast/return_statement_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::return_statement_node> parse_return_statement(token_iterator& it, parse_context& ctx);

} // namespace hk
