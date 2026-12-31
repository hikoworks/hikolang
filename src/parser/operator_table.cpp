
#include "operator_table.hpp"

#include <algorithm>
#include <utility>

namespace hk {

operator_table::operator_table() = default;

bool operator_table::add(std::string_view symbol, size_t precedence, kind_type kind, associativity_type associativity, std::string function)
{
    if (auto existing = find(symbol, kind)) {
        return existing->precedence == precedence and existing->associativity == associativity and existing->function == function;
    }
    _v.push_back({std::string(symbol), precedence, kind, associativity, std::move(function)});
    return true;
}

std::optional<operator_table::find_result> operator_table::find(std::string_view symbol, kind_type kind) const {
    auto const it = std::find_if(_v.begin(), _v.end(), [&](entry_type const& entry) {
        return entry.symbol == symbol and entry.kind == kind;
    });

    if (it != _v.end()) {
        return find_result{it->precedence, it->kind, it->associativity, it->function};
    }

    return std::nullopt;
}

operator_table make_prologue_operator_table()
{
    using kind = operator_table::kind_type;
    using associativity = operator_table::associativity_type;
    auto operators = operator_table{};
    operators.add("and", 14, kind::binary, associativity::left, "and");
    operators.add("or", 15, kind::binary, associativity::left, "or");
    operators.add("not", 3, kind::prefix, associativity::right, "not");
    operators.add("==", 10, kind::binary, associativity::left, "==");
    operators.add("!=", 10, kind::binary, associativity::left, "!=");
    return operators;
}

} // namespace hk