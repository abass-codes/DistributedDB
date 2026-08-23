#include "distributeddb/partitioning/consistent_hash_ring.hpp"

#include <chrono>
#include <cstddef>
#include <iostream>
#include <map>
#include <string>

using distributeddb::partitioning::ConsistentHashRing;
using distributeddb::partitioning::Node;

int main() {
    ConsistentHashRing ring(512);

    for (int index = 0; index < 8; ++index) {
        ring.add_node(
            Node{
                .id = "node-" + std::to_string(index),
            });
    }

    constexpr std::size_t operations = 1000000;

    std::map<std::string, std::size_t> ownership;

    const auto start =
        std::chrono::steady_clock::now();

    for (std::size_t index = 0;
         index < operations;
         ++index) {

        const auto owner =
            ring.locate(
                "benchmark-key-" +
                std::to_string(index));

        if (!owner.has_value()) {
            return 1;
        }

        ++ownership[owner->id];
    }

    const auto end =
        std::chrono::steady_clock::now();

    const auto elapsed_us =
        std::chrono::duration_cast<
            std::chrono::microseconds>(
                end - start)
            .count();

    const double routes_per_second =
        elapsed_us == 0
            ? 0.0
            : static_cast<double>(operations) *
                  1000000.0 /
                  static_cast<double>(elapsed_us);

    std::cout
        << "nodes="
        << ring.node_count()
        << '\n';

    std::cout
        << "virtual_nodes_per_node="
        << ring.virtual_nodes()
        << '\n';

    std::cout
        << "operations="
        << operations
        << '\n';

    std::cout
        << "elapsed_us="
        << elapsed_us
        << '\n';

    std::cout
        << "routes_per_second="
        << routes_per_second
        << '\n';

    for (const auto& [node, count] : ownership) {
        std::cout
            << node
            << "="
            << count
            << '\n';
    }

    return 0;
}
