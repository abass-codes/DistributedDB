#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <cassert>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;

int main() {
    {
        ConsistentHashRing ring(64);

        assert(ring.node_count() == 0);
        assert(ring.token_count() == 0);
        assert(!ring.locate("alpha").has_value());
    }

    {
        ConsistentHashRing ring(64);

        ring.add_node(Node{.id = "node-a"});

        assert(ring.node_count() == 1);
        assert(ring.token_count() == 64);
        assert(ring.contains("node-a"));

        for (int index = 0; index < 1000; ++index) {
            const auto node =
                ring.locate("key-" + std::to_string(index));

            assert(node.has_value());
            assert(node->id == "node-a");
        }
    }

    {
        ConsistentHashRing ring(128);

        ring.add_node(Node{.id = "node-a"});
        ring.add_node(Node{.id = "node-b"});
        ring.add_node(Node{.id = "node-c"});

        assert(ring.node_count() == 3);
        assert(ring.token_count() == 384);

        const auto first = ring.locate("customer:100");
        const auto second = ring.locate("customer:100");

        assert(first.has_value());
        assert(second.has_value());
        assert(first->id == second->id);

        std::set<std::string> owners;

        for (int index = 0; index < 10000; ++index) {
            const auto owner =
                ring.locate("key-" + std::to_string(index));

            assert(owner.has_value());
            owners.insert(owner->id);
        }

        assert(owners.size() == 3);

        assert(ring.remove_node("node-b"));
        assert(!ring.contains("node-b"));
        assert(ring.node_count() == 2);
        assert(ring.token_count() == 256);
        assert(!ring.remove_node("node-b"));

        for (int index = 0; index < 1000; ++index) {
            const auto owner =
                ring.locate("key-" + std::to_string(index));

            assert(owner.has_value());
            assert(owner->id != "node-b");
        }
    }

    {
        ConsistentHashRing first(128);
        ConsistentHashRing second(128);

        first.add_node(Node{.id = "node-a"});
        first.add_node(Node{.id = "node-b"});
        first.add_node(Node{.id = "node-c"});

        second.add_node(Node{.id = "node-c"});
        second.add_node(Node{.id = "node-a"});
        second.add_node(Node{.id = "node-b"});

        for (int index = 0; index < 10000; ++index) {
            const auto key =
                "deterministic-key-" + std::to_string(index);

            assert(
                first.locate(key)->id ==
                second.locate(key)->id);
        }
    }

    {
        bool rejected = false;

        try {
            ConsistentHashRing invalid(0);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
    }

    {
        ConsistentHashRing ring(32);

        ring.add_node(Node{.id = "node-a"});

        bool rejected = false;

        try {
            ring.add_node(Node{.id = "node-a"});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
    }

    std::cout << "consistent_hash_ring_test: PASS\n";
    return 0;
}
