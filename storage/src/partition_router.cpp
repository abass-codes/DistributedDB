#include "distributeddb/partitioning/router.hpp"

#include <utility>

namespace distributeddb::partitioning {

PartitionRouter::PartitionRouter(
    ConsistentHashRing ring)
    : ring_(std::move(ring)) {}

Node PartitionRouter::route(
    std::string_view key) const {

    const auto owner = ring_.locate(key);

    if (!owner.has_value()) {
        throw std::runtime_error(
            "cannot route key on an empty partition ring");
    }

    return *owner;
}

const ConsistentHashRing&
PartitionRouter::ring() const noexcept {
    return ring_;
}

}  // namespace distributeddb::partitioning
