#pragma once

#include "parse_context.hpp"

namespace hk {

[[nodiscard]] parse_result<bool> parse_syntax_operator(token_iterator& it, parse_context& ctx);

} // namespace hk
