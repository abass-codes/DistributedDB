#include "distributeddb/storage_engine.hpp"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <string>

int main() {
    constexpr std::size_t operations = 1000;

    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-storage-benchmark";

    std::filesystem::remove_all(directory);

    distributeddb::StorageEngine engine(directory);
    engine.open();

    const auto start = std::chrono::steady_clock::now();

    for (std::size_t i = 0; i < operations; ++i) {
        engine.put(
            "key-" + std::to_string(i),
            "value-" + std::to_string(i));
    }

    const auto end = std::chrono::steady_clock::now();

    const auto elapsed =
        std::chrono::duration_cast<std::chrono::microseconds>(
            end - start);

    const double seconds =
        static_cast<double>(elapsed.count()) / 1'000'000.0;

    const double throughput =
        seconds > 0.0
            ? static_cast<double>(operations) / seconds
            : 0.0;

    std::cout << "operations=" << operations << '\n';
    std::cout << "elapsed_us=" << elapsed.count() << '\n';
    std::cout << "writes_per_second=" << throughput << '\n';

    engine.close();
    std::filesystem::remove_all(directory);

    return 0;
}
