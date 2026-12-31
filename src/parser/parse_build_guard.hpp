
#include "parse_result.hpp"
#include "parse_context.hpp"
#include "ast/expression_node.hpp"
#include "parser/token_iterator.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::expression_node> parse_build_guard(token_iterator& it, parse_context& ctx);

} // namespace hk // namespace hk