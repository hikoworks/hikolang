
#include "parse_program_declaration.hpp"
#include "parse_build_guard.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::program_declaration_node> parse_program_declaration(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(it[0]);

    if (not ctx.matches(*it, "program")) {
        return tokens_did_not_match;
    }
    ++it;

    auto r = std::make_unique<ast::program_declaration_node>(first);

    if (*it == hk::token::kind_type::double_quoted_string) {
        auto value = ctx.string_value(*it);
        if (not value) {
            return std::unexpected{value.error()};
        }
        r->filename_stem = std::move(*value);
        ++it;
    } else {
        return ctx.add(first, ctx.end(*it), hkc_error::missing_filename_stem);
    }

    if (auto version = ctx.parse_version(it)) {
        r->version = *version;
    } else if (to_bool(version.error())) {
        return std::unexpected{version.error()};
    }

    if (auto optional_build_guard = parse_build_guard(it, ctx)) {
        r->build_guard = std::move(optional_build_guard).value();
    } else if (to_bool(optional_build_guard.error())) {
        return std::unexpected{optional_build_guard.error()};
    }

    if (*it == ';') {
        ++it;
        return r;
    }

    return ctx.add(first, ctx.end(*it), hkc_error::missing_semicolon);
}

} // namespace hk
