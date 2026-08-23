#include "distributeddb/storage_engine.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

using distributeddb::StorageEngine;

int main() {
    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-compaction-integration";

    std::filesystem::remove_all(directory);

    {
        StorageEngine engine(directory, 256);
        engine.open();

        for (int round = 0; round < 12; ++round) {
            for (int key = 0; key < 8; ++key) {
                engine.put(
                    "key-" + std::to_string(key),
                    "round-" + std::to_string(round) +
                        "-" + std::string(64, 'x'));
            }
        }

        engine.put("survivor", "final-value");
        engine.put("deleted", "temporary");
        assert(engine.erase("deleted"));

        assert(
            engine.get("survivor") ==
            std::optional<std::string>{"final-value"});

        assert(!engine.get("deleted").has_value());

        for (int key = 0; key < 8; ++key) {
            assert(
                engine.get("key-" + std::to_string(key)) ==
                std::optional<std::string>{
                    "round-11-" + std::string(64, 'x')});
        }

        assert(engine.sstable_count() < 12);

        engine.close();
    }

    {
        StorageEngine engine(directory, 256);
        engine.open();

        assert(
            engine.get("survivor") ==
            std::optional<std::string>{"final-value"});

        assert(!engine.get("deleted").has_value());

        for (int key = 0; key < 8; ++key) {
            assert(
                engine.get("key-" + std::to_string(key)) ==
                std::optional<std::string>{
                    "round-11-" + std::string(64, 'x')});
        }

        assert(engine.size() == 9);

        engine.close();
    }

    std::filesystem::remove_all(directory);

    std::cout << "compaction_integration_test: PASS\n";
    return 0;
}
