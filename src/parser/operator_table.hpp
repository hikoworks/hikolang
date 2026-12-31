
#pragma once

#include <string>
#include <string_view>
#include <cstddef>
#include <vector>
#include <optional>

namespace hk {

class operator_table {
public:
    enum class kind_type {
        prefix,
        suffix,
        binary,
    };

    enum class associativity_type {
        left,
        right,
    };

    operator_table();

    bool add(std::string_view symbol, size_t precedence, kind_type kind, associativity_type associativity, std::string function);

    struct find_result {
        size_t precedence;
        kind_type kind;
        associativity_type associativity;
        std::string function;
    };

    [[nodiscard]] std::optional<find_result> find(std::string_view symbol, kind_type kind) const;

private:
    struct entry_type {
        std::string symbol;
        size_t precedence;
        kind_type kind;
        associativity_type associativity;
        std::string function;
    };

    std::vector<entry_type> _v;
};

[[nodiscard]] operator_table make_prologue_operator_table();

} // namespace hk