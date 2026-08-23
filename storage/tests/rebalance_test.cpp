#include "distributeddb/partitioning/rebalance.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;
using distributeddb::partitioning::plan_rebalance;

int main() {
    std::vector<std::string> keys;
    keys.reserve(20000);

    for (int index = 0; index < 20000; ++index) {
        keys.push_back("key-" + std::to_string(index));
    }

    ConsistentHashRing before(256);

    before.add_node(Node{.id = "node-a"});
    before.add_node(Node{.id = "node-b"});
    before.add_node(Node{.id = "node-c"});

    ConsistentHashRing after(256);

    after.add_node(Node{.id = "node-a"});
    after.add_node(Node{.id = "node-b"});
    after.add_node(Node{.id = "node-c"});
    after.add_node(Node{.id = "node-d"});

    const auto plan =
        plan_rebalance(before, after, keys);

    assert(plan.movement_count() > 0);
    assert(plan.movement_count() < keys.size());

    for (const auto& movement : plan.movements) {
        assert(movement.from.id != movement.to.id);

        const auto old_owner =
            before.locate(movement.key);

        const auto new_owner =
            after.locate(movement.key);

        assert(old_owner.has_value());
        assert(new_owner.has_value());

        assert(old_owner->id == movement.from.id);
        assert(new_owner->id == movement.to.id);
    }

    const double moved_fraction =
        static_cast<double>(plan.movement_count()) /
        static_cast<double>(keys.size());

    // Adding one node to a three-node ring should move a minority
    // of keys. Leave generous room for deterministic hash variance.
    assert(moved_fraction < 0.45);

    std::cout
        << "rebalance_test: PASS moved_fraction="
        << moved_fraction
        << '\n';

    return 0;
}
