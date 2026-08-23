#pragma once

#include "distributeddb/partitioning/consistent_hash_ring.hpp"
#include "distributeddb/partitioning/node.hpp"

#include <cstddef>
#include <string_view>
#include <vector>

namespace distributeddb::replication {

class ReplicaSetResolver {
public:
    ReplicaSetResolver(
        const partitioning::ConsistentHashRing& ring,
        std::size_t replication_factor);

    [[nodiscard]] std::vector<partitioning::Node> replicas_for(
        std::string_view key) const;

    [[nodiscard]] std::size_t replication_factor() const noexcept;

private:
    const partitioning::ConsistentHashRing& ring_;
    std::size_t replication_factor_;
};

}  // namespace distributeddb::replication
