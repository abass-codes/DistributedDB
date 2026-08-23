#include "distributeddb/storage/memtable.hpp"
#include "distributeddb/storage/sstable.hpp"

#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>

using distributeddb::storage::MemTable;
using distributeddb::storage::SSTable;

int main() {
    constexpr std::size_t operation_count = 10000;

    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-sstable-benchmark";

    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);

    MemTable memtable;

    for (std::size_t index = 0; index < operation_count; ++index) {
        auto key = std::to_string(index);
        key.insert(0, 12 - key.size(), '0');

        memtable.put(
            std::move(key),
            std::string(128, 'x'),
            index + 1);
    }

    const auto entries = memtable.entries();

    const auto write_start =
        std::chrono::steady_clock::now();

    auto table = SSTable::create(
        directory,
        1,
        entries,
        16);

    const auto write_end =
        std::chrono::steady_clock::now();

    std::size_t hits = 0;

    const auto read_start =
        std::chrono::steady_clock::now();

    for (std::size_t index = 0; index < operation_count; ++index) {
        auto key = std::to_string(index);
        key.insert(0, 12 - key.size(), '0');

        if (table.get(key).has_value()) {
            ++hits;
        }
    }

    const auto read_end =
        std::chrono::steady_clock::now();

    const auto write_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            write_end - write_start)
            .count();

    const auto read_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            read_end - read_start)
            .count();

    const double reads_per_second =
        read_ms == 0
            ? 0.0
            : static_cast<double>(operation_count) /
                  (static_cast<double>(read_ms) / 1000.0);

    std::cout
        << "entries=" << operation_count << '\n'
        << "sstable_write_ms=" << write_ms << '\n'
        << "read_hits=" << hits << '\n'
        << "sstable_read_ms=" << read_ms << '\n'
        << "reads_per_second="
        << std::fixed
        << std::setprecision(2)
        << reads_per_second
        << '\n';

    std::filesystem::remove_all(directory);

    return hits == operation_count ? 0 : 1;
}
