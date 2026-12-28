
#pragma once

#include "parse_result.hpp"
#include "parse_context.hpp"
#include "ast/library_declaration_node.hpp"
#include "error/error_list.hpp"
#include "parser/token_iterator.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::library_declaration_node> parse_library_declaration(token_iterator& it, parse_context &ctx);

}
