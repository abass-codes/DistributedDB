#include "distributeddb/replication/coordinator.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

using distributeddb::partitioning::Node;
using distributeddb::replication::ConsistencyLevel;
using distributeddb::replication::Replica;
using distributeddb::replication::ReplicationCoordinator;

int main() {
    auto a = std::make_shared<Replica>(Node{"node-a"});
    auto b = std::make_shared<Replica>(Node{"node-b"});
    auto c = std::make_shared<Replica>(Node{"node-c"});

    a->put("key", "old", 1);
    b->put("key", "new", 5);
    c->put("key", "old", 1);

    ReplicationCoordinator coordinator({a, b, c});

    const auto result = coordinator.get(
        "key",
        ConsistencyLevel::Quorum,
        true);

    assert(
        result.value ==
        std::optional<std::string>{"new"});

    assert(result.sequence == 5);
    assert(result.repairs == 2);

    for (const auto& replica : {a, b, c}) {
        const auto value = replica->get("key");

        assert(value.has_value());
        assert(value->value == "new");
        assert(value->sequence == 5);
    }

    b->erase("key", 10);

    const auto tombstone = coordinator.get(
        "key",
        ConsistencyLevel::All,
        true);

    assert(!tombstone.value.has_value());
    assert(tombstone.sequence == 10);
    assert(tombstone.repairs == 2);

    for (const auto& replica : {a, b, c}) {
        const auto value = replica->get("key");

        assert(value.has_value());
        assert(value->tombstone);
        assert(value->sequence == 10);
    }

    std::cout << "read_repair_test: PASS\n";
    return 0;
}
