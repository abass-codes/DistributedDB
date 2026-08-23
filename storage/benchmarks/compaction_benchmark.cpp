#include "distributeddb/storage_engine.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

int main() {
    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-compaction-benchmark";

    std::filesystem::remove_all(directory);

    distributeddb::StorageEngine engine(
        directory,
        64U * 1024U);

    engine.open();

    constexpr int rounds = 20;
    constexpr int keys_per_round = 1000;

    const auto start =
        std::chrono::steady_clock::now();

    for (int round = 0; round < rounds; ++round) {
        for (int key = 0;
             key < keys_per_round;
             ++key) {
            engine.put(
                "key-" + std::to_string(key),
                "round-" + std::to_string(round) +
                    "-" + std::string(128, 'x'));
        }
    }

    const auto finish =
        std::chrono::steady_clock::now();

    const auto elapsed_ms =
        std::chrono::duration_cast<
            std::chrono::milliseconds>(
            finish - start)
            .count();

    std::cout
        << "writes="
        << rounds * keys_per_round
        << '\n';

    std::cout
        << "logical_keys="
        << engine.size()
        << '\n';

    std::cout
        << "sstables_after_compaction="
        << engine.sstable_count()
        << '\n';

    std::cout
        << "elapsed_ms="
        << elapsed_ms
        << '\n';

    engine.close();
    std::filesystem::remove_all(directory);

    return 0;
}
