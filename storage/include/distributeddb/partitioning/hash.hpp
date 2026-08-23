#pragma once

#include <cstdint>
#include <string_view>

namespace distributeddb::partitioning {

using HashValue = std::uint64_t;

[[nodiscard]] HashValue stable_hash(std::string_view value) noexcept;

}  // namespace distributeddb::partitioning
