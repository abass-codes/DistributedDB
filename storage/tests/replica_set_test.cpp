#include "distributeddb/partitioning/consistent_hash_ring.hpp"
#include "distributeddb/replication/error.hpp"
#include "distributeddb/replication/replica_set.hpp"

#include <cassert>
#include <iostream>
#include <set>
#include <string>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;
using distributeddb::replication::ReplicaSetResolver;

int main() {
    ConsistentHashRing ring(128);

    ring.add_node(Node{"node-a"});
    ring.add_node(Node{"node-b"});
    ring.add_node(Node{"node-c"});
    ring.add_node(Node{"node-d"});

    ReplicaSetResolver resolver(ring, 3);

    const auto replicas =
        resolver.replicas_for("customer:123");

    assert(replicas.size() == 3);

    std::set<std::string> ids;

    for (const auto& replica : replicas) {
        ids.insert(replica.id);
    }

    assert(ids.size() == 3);

    const auto repeated =
        resolver.replicas_for("customer:123");

    assert(repeated == replicas);

    const auto zero =
        ring.owners_for("customer:123", 0);

    assert(zero.empty());

    const auto all =
        ring.owners_for("customer:123", 10);

    assert(all.size() == 4);

    bool insufficient_thrown = false;

    try {
        ReplicaSetResolver impossible(ring, 5);
        static_cast<void>(
            impossible.replicas_for("customer:123"));
    } catch (
        const distributeddb::replication::
            InsufficientReplicasError&) {
        insufficient_thrown = true;
    }

    assert(insufficient_thrown);

    std::cout << "replica_set_test: PASS\n";

    return 0;
}
