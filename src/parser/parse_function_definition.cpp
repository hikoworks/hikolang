#include "parse_function_definition.hpp"
#include "parse_fqname.hpp"
#include "parse_return_statement.hpp"

namespace hk {

[[nodiscard]] parse_result_ptr<ast::function_definition_node> parse_function_definition(token_iterator& it, parse_context& ctx)
{
    if (not ctx.matches(*it, "fn")) {
        return {};
    }
    auto const first = ctx.begin(*it);
    ++it;
    auto name = parse_absolute_fqname(it, ctx);
    if (name.has_failure()) {
        return parse_failure;
    }
    if (not name) {
        return ctx.error(first, ctx.end(*it), "Missing function name.", "Add a name after `fn`.");
    }
    auto r = std::make_unique<ast::function_definition_node>(first, std::move(name).value());

    if (*it == '(') {
        ++it;
        if (*it != ')') {
            return ctx.error(first, ctx.end(*it), "Expected an empty parameter list.",
                "Close the parameter list with `)`.");
        }
        ++it;
    }

    // A newline between the signature and the opening brace becomes a semicolon.
    if (*it == ';' and ctx.spelling(*it) != ";" and it[1] == '{') {
        ++it;
    }
    if (*it != '{') {
        return ctx.error(first, ctx.end(*it), "Missing function body.", "Add a code block after the function signature.");
    }
    r->body = std::make_unique<ast::code_block_node>(ctx.begin(*it));
    ++it;
    while (*it != '}') {
        if (not ctx.check_statement_tokens(it)) {
            return parse_failure;
        }
        if (not ctx.matches(*it, "return")) {
            return ctx.error(ctx.begin(*it), ctx.end(*it), "Expected a return statement or closing brace.",
                "Add a return statement or close the function body with `}`.");
        }
        auto statement = parse_return_statement(it, ctx);
        if (not statement) {
            return parse_failure;
        }
        r->body->statements.push_back(std::move(statement).value());
    }
    r->body->last = ctx.end(*it);
    r->last = r->body->last;
    ++it;
    return r;
}

} // namespace hk
