#include "parse_syntax_operator.hpp"
#include <limits>

namespace hk {

parse_result<bool> parse_syntax_operator(token_iterator& it, parse_context& ctx)
{
    if (not ctx.matches(*it, "syntax")) {
        return {};
    }
    auto const first = ctx.begin(*it);
    ++it;
    if (not ctx.matches(*it, "operator")) {
        return ctx.error(first, ctx.end(*it), "Expected operator after syntax.", "Use a syntax operator declaration.");
    }
    ++it;
    using kind_type = operator_table::kind_type;
    using associativity_type = operator_table::associativity_type;
    auto kind = kind_type::binary;
    auto associativity = associativity_type::left;
    if (ctx.matches(*it, "left")) {
        associativity = associativity_type::left;
    } else if (ctx.matches(*it, "right")) {
        associativity = associativity_type::right;
    } else if (ctx.matches(*it, "prefix")) {
        kind = kind_type::prefix;
        associativity = associativity_type::right;
    } else if (ctx.matches(*it, "suffix")) {
        kind = kind_type::suffix;
        associativity = associativity_type::left;
    } else {
        return ctx.error(first, ctx.end(*it), "Invalid operator associativity.",
            "Use left, right, prefix, or suffix.");
    }
    ++it;
    if (*it != token::kind_type::integer) {
        return ctx.error(first, ctx.end(*it), "Missing operator precedence.", "Use a nonnegative integer precedence.");
    }
    auto precedence = ctx.integer_value(*it);
    if (not precedence) {
        return parse_failure;
    }
    if (*precedence < 0 or static_cast<unsigned long long>(*precedence) > std::numeric_limits<size_t>::max()) {
        return ctx.error(ctx.begin(*it), ctx.end(*it), "Invalid operator precedence.", "Use a nonnegative integer precedence.");
    }
    ++it;
    if (*it != token::kind_type::op and *it != token::kind_type::identifier) {
        return ctx.error(first, ctx.end(*it), "Missing operator symbol.", "Add an operator symbol or keyword.");
    }
    auto symbol = std::string{ctx.spelling(*it)};
    if (*it == token::kind_type::identifier) {
        auto value = ctx.identifier_value(*it);
        if (not value) {
            return ctx.error(ctx.begin(*it), ctx.end(*it), "Insecure operator keyword.",
                "Use permitted Unicode characters and avoid mixing scripts.", std::format("{}", value.error()));
        }
        symbol = std::move(*value);
    }
    ++it;
    if (*it != token::kind_type::identifier) {
        return ctx.error(first, ctx.end(*it), "Missing operator function.", "Add the name of the implementing function.");
    }
    auto function = ctx.identifier_value(*it);
    if (not function) {
        return ctx.error(ctx.begin(*it), ctx.end(*it), "Insecure operator function name.",
            "Use permitted Unicode characters and avoid mixing scripts.", std::format("{}", function.error()));
    }
    ++it;
    if (*it != ';') {
        return ctx.error(first, ctx.end(*it), "Missing semicolon after syntax operator.", "End the declaration with a semicolon or newline.");
    }
    auto const last = ctx.end(*it);
    ++it;
    if (not ctx.operators.add(symbol, static_cast<size_t>(*precedence), kind, associativity, std::move(*function))) {
        return ctx.error(first, last, "Duplicate operator declaration.",
            "Declare each operator at most once in the same position.");
    }
    return true;
}

} // namespace hk
