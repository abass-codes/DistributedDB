#include "distributeddb/replication/coordinator.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>

using distributeddb::partitioning::Node;
using distributeddb::replication::ConsistencyLevel;
using distributeddb::replication::Replica;
using distributeddb::replication::ReplicationCoordinator;

int main() {
    auto a = std::make_shared<Replica>(Node{"node-a"});
    auto b = std::make_shared<Replica>(Node{"node-b"});
    auto c = std::make_shared<Replica>(Node{"node-c"});

    ReplicationCoordinator coordinator({a, b, c});

    constexpr std::uint64_t operations = 100000;

    const auto write_start =
        std::chrono::steady_clock::now();

    for (std::uint64_t index = 1;
         index <= operations;
         ++index) {
        static_cast<void>(
            coordinator.put(
                "key-" + std::to_string(index),
                "value-" + std::to_string(index),
                index,
                ConsistencyLevel::Quorum));
    }

    const auto write_end =
        std::chrono::steady_clock::now();

    const auto read_start =
        std::chrono::steady_clock::now();

    std::uint64_t hits = 0;

    for (std::uint64_t index = 1;
         index <= operations;
         ++index) {
        const auto result =
            coordinator.get(
                "key-" + std::to_string(index),
                ConsistencyLevel::Quorum,
                false);

        if (result.value.has_value()) {
            ++hits;
        }
    }

    const auto read_end =
        std::chrono::steady_clock::now();

    const auto write_ms =
        std::chrono::duration_cast<
            std::chrono::milliseconds>(
                write_end - write_start)
            .count();

    const auto read_ms =
        std::chrono::duration_cast<
            std::chrono::milliseconds>(
                read_end - read_start)
            .count();

    const double writes_per_second =
        write_ms == 0
            ? 0.0
            : static_cast<double>(operations) /
                  (static_cast<double>(write_ms) / 1000.0);

    const double reads_per_second =
        read_ms == 0
            ? 0.0
            : static_cast<double>(operations) /
                  (static_cast<double>(read_ms) / 1000.0);

    std::cout
        << "operations=" << operations << '\n'
        << "replication_factor=3\n"
        << "consistency=QUORUM\n"
        << "write_ms=" << write_ms << '\n'
        << "writes_per_second="
        << writes_per_second << '\n'
        << "read_hits=" << hits << '\n'
        << "read_ms=" << read_ms << '\n'
        << "reads_per_second="
        << reads_per_second << '\n';

    return hits == operations ? 0 : 1;
}
