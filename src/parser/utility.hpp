
#pragma once

#include "parse_result.hpp"
#include "parser/token_iterator.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>
#include <variant>

namespace hk {

class parse_context;

/** Result of trying a sequence of parser functions.
 *
 * Index zero is the default empty state. Indices one through the parser count
 * hold the corresponding parser result. The final two alternatives represent
 * a parser error and no matching parser, respectively.
 *
 * @tparam Parsers Parser function types, in the order they are attempted.
 */
template<typename... Parsers>
using parse_any_result = std::variant<std::monostate,
    std::invoke_result_t<Parsers, token_iterator&, parse_context&>...,
    parse_failure_t, std::monostate>;

namespace detail {

template<std::size_t parser_index, std::size_t parser_count, typename Result, typename Parser, typename... Parsers>
[[nodiscard]] Result parse_any_impl(token_iterator& it, parse_context& ctx, Parser parser, Parsers... parsers)
{
    auto parsed = parser(it, ctx);
    if (parsed.has_failure()) {
        return Result{std::in_place_index<parser_count + 1>, parse_failure};
    }
    if (parsed) {
        return Result{std::in_place_index<parser_index + 1>, std::move(parsed)};
    }
    if constexpr (sizeof...(parsers) > 0) {
        return parse_any_impl<parser_index + 1, parser_count, Result>(it, ctx, parsers...);
    }
    return Result{std::in_place_index<parser_count + 2>, std::monostate{}};
}

} // namespace detail

/** Consume the rest of the current statement at the token iterator.
 *
 * This function will consume tokens until it reaches a semicolon (`;`) or the end of the input.
 *
 * It is used to skip over the rest of a statement when an error occurs; useful
 * for the parser to continue parsing without getting stuck on an incomplete statement.
 * 
 * @param [in,out] it The token iterator to consume from.
 *                    It will be advanced to the end of the statement or the end of the input.
 */
void consume_statement_after_error(token_iterator& it);

/** Try parser functions in order and return the first match or failure.
 *
 * @tparam Parser The first parser function type.
 * @tparam Parsers The remaining parser function types.
 * @param it The token iterator passed to each parser.
 * @param ctx The parse context passed to each parser.
 * @param parser The first parser function to try.
 * @param parsers The remaining parser functions, tried only when earlier parsers return empty.
 * @return A variant holding the matching parser result, an error marker, or the final empty marker.
 */
template<typename Parser, typename... Parsers>
[[nodiscard]] parse_any_result<Parser, Parsers...> parse_any(
    token_iterator& it, parse_context& ctx, Parser parser, Parsers... parsers)
{
    using result_type = parse_any_result<Parser, Parsers...>;
    return detail::parse_any_impl<0, 1 + sizeof...(parsers), result_type>(it, ctx, parser, parsers...);
}

}