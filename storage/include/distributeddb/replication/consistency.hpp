#pragma once

#include <cstddef>
#include <stdexcept>
#include <string_view>

namespace distributeddb::replication {

enum class ConsistencyLevel {
    One,
    Quorum,
    All,
};

[[nodiscard]] constexpr std::size_t quorum_size(
    std::size_t replication_factor) noexcept {
    return (replication_factor / 2U) + 1U;
}

[[nodiscard]] constexpr std::size_t required_acknowledgements(
    ConsistencyLevel level,
    std::size_t replication_factor) {
    switch (level) {
        case ConsistencyLevel::One:
            return 1;

        case ConsistencyLevel::Quorum:
            return quorum_size(replication_factor);

        case ConsistencyLevel::All:
            return replication_factor;
    }

    return replication_factor;
}

[[nodiscard]] constexpr std::string_view to_string(
    ConsistencyLevel level) noexcept {
    switch (level) {
        case ConsistencyLevel::One:
            return "ONE";

        case ConsistencyLevel::Quorum:
            return "QUORUM";

        case ConsistencyLevel::All:
            return "ALL";
    }

    return "UNKNOWN";
}

}  // namespace distributeddb::replication
