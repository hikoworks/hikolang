
#include "parse_fqname.hpp"
#include "utility/fqname.hpp"

namespace hk {

[[nodiscard]] static parse_result<fqname> parse_fqname(token_iterator& it, parse_context& ctx, bool absolute)
{
    auto const first = ctx.begin(*it);
    auto r = std::string{};
    if (absolute) {
        r = '.';
    } else if (*it == hk::token::kind_type::op) {
        auto const prefix = ctx.spelling(*it);
        if (not prefix.empty() and prefix.find_first_not_of('.') == std::string_view::npos and
            it[1] == hk::token::kind_type::identifier) {
            r += prefix;
            ++it;
        }
    }

    if (*it == hk::token::kind_type::identifier) {
        if (auto id = ctx.identifier_value(*it)) {
            r += *id;
            ++it;
        } else {
            return ctx.error(ctx.begin(*it), ctx.end(*it), std::format("Insecure identifier `{}`.", ctx.spelling(*it)),
                "Use permitted Unicode characters and avoid mixing scripts.", std::format("{}", id.error()));
        }

    } else {
        return tokens_did_not_match;
    }

    while (ctx.matches(*it, ".")) {
        r += '.';
        ++it;

        if (*it == hk::token::kind_type::identifier) {
            if (auto id = ctx.identifier_value(*it)) {
                r += *id;
                ++it;
            } else {
                return ctx.error(ctx.begin(*it), ctx.end(*it), std::format("Insecure identifier `{}`.", ctx.spelling(*it)),
                    "Use permitted Unicode characters and avoid mixing scripts.", std::format("{}", id.error()));
            }

        } else {
            return ctx.error(first, ctx.end(*it), "Invalid fully qualified name.",
                "A dot in a name must be followed by an identifier.");
        }
    }

    return fqname{std::move(r)};
}

[[nodiscard]] parse_result<fqname> parse_absolute_fqname(token_iterator& it, parse_context &ctx)
{
    return parse_fqname(it, ctx, true);
}

[[nodiscard]] parse_result<fqname> parse_relative_fqname(token_iterator& it, parse_context &ctx)
{
    return parse_fqname(it, ctx, false);
}

} // namespace hk