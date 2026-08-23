#include "distributeddb/replication/coordinator.hpp"
#include "distributeddb/replication/error.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using distributeddb::partitioning::Node;
using distributeddb::replication::ConsistencyLevel;
using distributeddb::replication::ConsistencyUnavailableError;
using distributeddb::replication::Replica;
using distributeddb::replication::ReplicationCoordinator;

int main() {
    auto a = std::make_shared<Replica>(Node{"node-a"});
    auto b = std::make_shared<Replica>(Node{"node-b"});
    auto c = std::make_shared<Replica>(Node{"node-c"});

    ReplicationCoordinator coordinator({a, b, c});

    const auto write = coordinator.put(
        "customer:1",
        "yakubu",
        1,
        ConsistencyLevel::Quorum);

    assert(write.successful());
    assert(write.required == 2);
    assert(write.acknowledged == 3);

    const auto read = coordinator.get(
        "customer:1",
        ConsistencyLevel::Quorum);

    assert(
        read.value ==
        std::optional<std::string>{"yakubu"});

    assert(read.sequence == 1);

    c->set_available(false);

    const auto degraded = coordinator.put(
        "customer:1",
        "abass",
        2,
        ConsistencyLevel::Quorum);

    assert(degraded.successful());
    assert(degraded.acknowledged == 2);

    bool all_failed = false;

    try {
        static_cast<void>(
            coordinator.put(
                "customer:2",
                "value",
                3,
                ConsistencyLevel::All));
    } catch (const ConsistencyUnavailableError& error) {
        all_failed = true;
        assert(error.required() == 3);
        assert(error.available() == 2);
    }

    assert(all_failed);

    c->set_available(true);

    const auto repaired = coordinator.get(
        "customer:1",
        ConsistencyLevel::Quorum,
        true);

    assert(
        repaired.value ==
        std::optional<std::string>{"abass"});

    assert(repaired.sequence == 2);
    assert(repaired.repairs == 1);

    const auto c_value = c->get("customer:1");

    assert(c_value.has_value());
    assert(c_value->value == "abass");
    assert(c_value->sequence == 2);

    const auto deletion = coordinator.erase(
        "customer:1",
        4,
        ConsistencyLevel::Quorum);

    assert(deletion.successful());

    const auto deleted = coordinator.get(
        "customer:1",
        ConsistencyLevel::Quorum);

    assert(!deleted.value.has_value());
    assert(deleted.sequence == 4);

    std::cout << "replication_coordinator_test: PASS\n";
    return 0;
}
