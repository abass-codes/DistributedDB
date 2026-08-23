#include "distributeddb/replication/replica_set.hpp"

#include "distributeddb/replication/error.hpp"

#include <set>
#include <string>
#include <utility>

namespace distributeddb::replication {

ReplicaSetResolver::ReplicaSetResolver(
    const partitioning::ConsistentHashRing& ring,
    std::size_t replication_factor)
    : ring_(ring),
      replication_factor_(replication_factor) {
    if (replication_factor_ == 0) {
        throw InvalidReplicationFactorError(
            "replication factor must be greater than zero");
    }
}

std::vector<partitioning::Node>
ReplicaSetResolver::replicas_for(std::string_view key) const {
    const auto replicas =
        ring_.owners_for(key, replication_factor_);

    if (replicas.size() < replication_factor_) {
        throw InsufficientReplicasError(
            "not enough distinct nodes to satisfy replication factor");
    }

    return replicas;
}

std::size_t ReplicaSetResolver::replication_factor() const noexcept {
    return replication_factor_;
}

}  // namespace distributeddb::replication
