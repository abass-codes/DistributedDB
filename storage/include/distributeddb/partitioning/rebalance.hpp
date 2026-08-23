#pragma once

#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace distributeddb::partitioning {

struct KeyMovement {
    std::string key;
    Node from;
    Node to;
};

struct RebalancePlan {
    std::vector<KeyMovement> movements;

    [[nodiscard]] std::size_t movement_count() const noexcept;
};

[[nodiscard]] RebalancePlan plan_rebalance(
    const ConsistentHashRing& before,
    const ConsistentHashRing& after,
    const std::vector<std::string>& keys);

}  // namespace distributeddb::partitioning
