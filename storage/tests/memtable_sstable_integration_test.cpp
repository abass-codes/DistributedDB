#include "distributeddb/storage_engine.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>

using distributeddb::StorageEngine;

int main() {
    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-memtable-sstable-integration";

    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);

    {
        StorageEngine engine(directory);
        engine.open();

        for (int index = 0; index < 100; ++index) {
            engine.put(
                "key-" + std::to_string(index),
                std::string(1024, static_cast<char>('a' + index % 26)));
        }

        engine.erase("key-25");

        assert(engine.get("key-0").has_value());
        assert(!engine.get("key-25").has_value());
        assert(engine.get("key-99").has_value());
        assert(engine.size() == 99);
    }

    {
        StorageEngine engine(directory);
        engine.open();

        assert(engine.get("key-0").has_value());
        assert(!engine.get("key-25").has_value());
        assert(engine.get("key-99").has_value());
        assert(engine.size() == 99);

        engine.put("key-0", "new-value");
        engine.put("key-100", "new-key");
        engine.erase("key-99");

        assert(engine.get("key-0") == std::optional<std::string>{"new-value"});
        assert(engine.get("key-100") == std::optional<std::string>{"new-key"});
        assert(!engine.get("key-99").has_value());
        assert(engine.size() == 99);
    }

    {
        StorageEngine engine(directory);
        engine.open();

        assert(engine.get("key-0") == std::optional<std::string>{"new-value"});
        assert(engine.get("key-100") == std::optional<std::string>{"new-key"});
        assert(!engine.get("key-25").has_value());
        assert(!engine.get("key-99").has_value());
        assert(engine.size() == 99);
    }

    std::filesystem::remove_all(directory);

    std::cout << "memtable_sstable_integration_test: PASS\n";
    return 0;
}
