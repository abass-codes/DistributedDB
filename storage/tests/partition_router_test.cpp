#include "distributeddb/partitioning/router.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;
using distributeddb::partitioning::PartitionRouter;

int main() {
    ConsistentHashRing ring(128);

    ring.add_node(Node{.id = "storage-1"});
    ring.add_node(Node{.id = "storage-2"});
    ring.add_node(Node{.id = "storage-3"});

    PartitionRouter router(std::move(ring));

    const auto first = router.route("account:42");
    const auto second = router.route("account:42");

    assert(first.id == second.id);
    assert(router.ring().node_count() == 3);

    bool rejected = false;

    try {
        PartitionRouter empty(
            ConsistentHashRing{128});

        static_cast<void>(
            empty.route("cannot-route"));
    } catch (const std::runtime_error&) {
        rejected = true;
    }

    assert(rejected);

    std::cout << "partition_router_test: PASS\n";
    return 0;
}
