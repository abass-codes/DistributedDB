#include "distributeddb/partitioning/consistent_hash_ring.hpp"
#include "distributeddb/partitioning/rebalance.hpp"

#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;
using distributeddb::partitioning::plan_rebalance;

int main() {
    ConsistentHashRing before(256);

    before.add_node(Node{.id = "node-a"});
    before.add_node(Node{.id = "node-b"});
    before.add_node(Node{.id = "node-c"});

    std::vector<std::string> keys;
    std::map<std::string, std::string> old_owners;

    for (int index = 0; index < 50000; ++index) {
        auto key =
            "membership-key-" + std::to_string(index);

        keys.push_back(key);
        old_owners[key] = before.locate(key)->id;
    }

    ConsistentHashRing after(256);

    after.add_node(Node{.id = "node-a"});
    after.add_node(Node{.id = "node-b"});
    after.add_node(Node{.id = "node-c"});
    after.add_node(Node{.id = "node-d"});

    const auto plan =
        plan_rebalance(before, after, keys);

    std::set<std::string> moved_keys;

    for (const auto& movement : plan.movements) {
        moved_keys.insert(movement.key);

        // With a node addition, any moved key should move to
        // the newly introduced node rather than between old nodes.
        assert(movement.to.id == "node-d");
    }

    for (const auto& key : keys) {
        const auto new_owner = after.locate(key);

        assert(new_owner.has_value());

        if (!moved_keys.contains(key)) {
            assert(new_owner->id == old_owners.at(key));
        }
    }

    assert(!moved_keys.empty());
    assert(moved_keys.size() < keys.size());

    std::cout
        << "partition_membership_integration_test: PASS moved="
        << moved_keys.size()
        << " total="
        << keys.size()
        << '\n';

    return 0;
}
