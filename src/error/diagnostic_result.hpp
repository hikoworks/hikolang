#pragma once

#include <expected>

namespace hk {

struct diagnostic_failure {};

template<typename T>
using diagnostic_result = std::expected<T, diagnostic_failure>;

} // namespace hk
