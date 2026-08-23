#include "distributeddb/partitioning/consistent_hash_ring.hpp"
#include "distributeddb/replication/coordinator.hpp"
#include "distributeddb/replication/replica_set.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;
using distributeddb::replication::ConsistencyLevel;
using distributeddb::replication::Replica;
using distributeddb::replication::ReplicaSetResolver;
using distributeddb::replication::ReplicationCoordinator;

int main() {
    ConsistentHashRing ring(128);

    ring.add_node(Node{"node-a"});
    ring.add_node(Node{"node-b"});
    ring.add_node(Node{"node-c"});
    ring.add_node(Node{"node-d"});
    ring.add_node(Node{"node-e"});

    ReplicaSetResolver resolver(ring, 3);

    std::unordered_map<
        std::string,
        std::shared_ptr<Replica>> replicas;

    for (const auto& id : {
             "node-a",
             "node-b",
             "node-c",
             "node-d",
             "node-e"}) {
        replicas.emplace(
            id,
            std::make_shared<Replica>(Node{id}));
    }

    const std::string key = "account:yakubu";

    const auto owners = resolver.replicas_for(key);

    assert(owners.size() == 3);

    std::vector<std::shared_ptr<Replica>> selected;

    for (const auto& owner : owners) {
        selected.push_back(replicas.at(owner.id));
    }

    ReplicationCoordinator coordinator(selected);

    const auto write = coordinator.put(
        key,
        "version-1",
        1,
        ConsistencyLevel::Quorum);

    assert(write.successful());

    selected[2]->set_available(false);

    const auto second_write = coordinator.put(
        key,
        "version-2",
        2,
        ConsistencyLevel::Quorum);

    assert(second_write.successful());
    assert(second_write.acknowledged == 2);

    selected[2]->set_available(true);

    const auto read = coordinator.get(
        key,
        ConsistencyLevel::Quorum,
        true);

    assert(
        read.value ==
        std::optional<std::string>{"version-2"});

    assert(read.sequence == 2);
    assert(read.repairs == 1);

    const auto repaired = selected[2]->get(key);

    assert(repaired.has_value());
    assert(repaired->value == "version-2");
    assert(repaired->sequence == 2);

    const auto deletion = coordinator.erase(
        key,
        3,
        ConsistencyLevel::All);

    assert(deletion.successful());

    const auto deleted = coordinator.get(
        key,
        ConsistencyLevel::All,
        true);

    assert(!deleted.value.has_value());
    assert(deleted.sequence == 3);

    std::cout << "replication_integration_test: PASS\n";
    return 0;
}
