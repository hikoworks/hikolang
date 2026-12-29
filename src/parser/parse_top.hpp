
#pragma once

#include "parse_result.hpp"
#include "parse_context.hpp"
#include "parser/token_iterator.hpp"
#include "tokenizer/token.hpp"
#include "ast/top_node.hpp"
#include <vector>
#include <memory>
#include <expected>

namespace hk {

/** Parse a module.
 * 
 * @param[in] it A token iterator.
 * @param[in,out] ctx error list output.
 * @param only_prologue When true only parses the prologue. Full parsing currently
 * supports named functions with empty parameter lists and return statements
 * with optional identifier expressions.
 * @return A module node if successful. 
 */
[[nodiscard]] parse_result_ptr<ast::top_node> parse_top(token_iterator& it, parse_context &ctx, bool only_prologue);



}