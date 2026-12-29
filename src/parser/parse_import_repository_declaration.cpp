
#include "parse_import_repository_declaration.hpp"
#include "parse_build_guard.hpp"
#include "ast/build_guard_literal_node.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::import_repository_declaration_node> parse_import_repository_declaration(token_iterator& it, parse_context &ctx)
{
    auto const first = ctx.begin(*it);

    if (not ctx.matches(it[0], "import") or (not ctx.matches(it[1], "git") and not ctx.matches(it[1], "zip"))) {
        return tokens_did_not_match;
    }

    auto const type = [&]{
        if (ctx.matches(it[1], "git")) {
            return repository_type::git;
        } else if (ctx.matches(it[1], "zip")) {
            return repository_type::zip;
        } else {
            std::unreachable();
        }
    }();
    it += 2;

    auto url = std::string{};
    if (*it == hk::token::kind_type::double_quoted_string) {
        auto value = ctx.string_value(*it);
        if (not value) {
            return std::unexpected{value.error()};
        }
        url = std::move(*value);
        ++it;
    } else {
        return ctx.error(first, ctx.end(*it), "Missing repository location.",
            "Add a quoted repository URL or archive path after the import type.");
    }

    auto rev = std::string{};
    if (type == repository_type::git) {
        if (*it == hk::token::kind_type::double_quoted_string) {
            auto value = ctx.string_value(*it);
            if (not value) {
                return std::unexpected{value.error()};
            }
            rev = std::move(*value);
            ++it;
        } else {
            return ctx.error(first, ctx.end(*it), "Missing Git revision.",
                "Add a quoted revision after the repository URL.");
        }
    }

    auto r = std::make_unique<ast::import_repository_declaration_node>(first);
    r->url = repository_url{type, std::move(url), std::move(rev)};

    if (auto optional_build_guard = parse_build_guard(it, ctx)) {
        r->build_guard = std::move(optional_build_guard).value();
    } else if (to_bool(optional_build_guard.error())) {
        return std::unexpected{optional_build_guard.error()};
    }

    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after statement.",
            "End the import with a semicolon or a newline.");
    }
    ++it;

    return r;
}

} // namespace hk