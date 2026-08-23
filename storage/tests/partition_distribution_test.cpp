#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;

int main() {
    ConsistentHashRing ring(512);

    ring.add_node(Node{.id = "node-a"});
    ring.add_node(Node{.id = "node-b"});
    ring.add_node(Node{.id = "node-c"});
    ring.add_node(Node{.id = "node-d"});

    constexpr int key_count = 100000;

    std::map<std::string, int> ownership;

    for (int index = 0; index < key_count; ++index) {
        const auto owner =
            ring.locate(
                "distribution-key-" +
                std::to_string(index));

        assert(owner.has_value());
        ++ownership[owner->id];
    }

    assert(ownership.size() == 4);

    const double expected =
        static_cast<double>(key_count) / 4.0;

    double maximum_deviation = 0.0;

    for (const auto& [node, count] : ownership) {
        const double deviation =
            std::abs(
                static_cast<double>(count) - expected) /
            expected;

        maximum_deviation =
            std::max(maximum_deviation, deviation);

        std::cout
            << node
            << "="
            << count
            << '\n';
    }

    std::cout
        << "maximum_deviation="
        << maximum_deviation
        << '\n';

    // This is a regression guard, not a claim of perfect balance.
    assert(maximum_deviation < 0.25);

    return 0;
}
