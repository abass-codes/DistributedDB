#include "distributeddb/replication/coordinator.hpp"
#include "distributeddb/replication/error.hpp"

#include <cassert>
#include <iostream>
#include <memory>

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

    a->set_available(false);
    b->set_available(false);

    const auto one = coordinator.put(
        "available",
        "yes",
        1,
        ConsistencyLevel::One);

    assert(one.successful());
    assert(one.acknowledged == 1);

    bool quorum_write_failed = false;

    try {
        static_cast<void>(
            coordinator.put(
                "quorum",
                "no",
                2,
                ConsistencyLevel::Quorum));
    } catch (const ConsistencyUnavailableError&) {
        quorum_write_failed = true;
    }

    assert(quorum_write_failed);

    bool quorum_read_failed = false;

    try {
        static_cast<void>(
            coordinator.get(
                "available",
                ConsistencyLevel::Quorum));
    } catch (const ConsistencyUnavailableError&) {
        quorum_read_failed = true;
    }

    assert(quorum_read_failed);

    std::cout << "quorum_failure_test: PASS\n";
    return 0;
}
