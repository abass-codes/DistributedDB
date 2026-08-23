#pragma once

#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <stdexcept>
#include <string_view>

namespace distributeddb::partitioning {

class PartitionRouter {
public:
    explicit PartitionRouter(ConsistentHashRing ring);

    [[nodiscard]] Node route(
        std::string_view key) const;

    [[nodiscard]] const ConsistentHashRing& ring() const noexcept;

private:
    ConsistentHashRing ring_;
};

}  // namespace distributeddb::partitioning
