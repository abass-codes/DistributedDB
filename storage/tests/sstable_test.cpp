#include "distributeddb/storage/sstable.hpp"
#include "distributeddb/storage/error.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

using distributeddb::storage::MemTableEntry;
using distributeddb::storage::SSTable;
using distributeddb::storage::StorageError;
using distributeddb::storage::discover_sstables;

namespace {

std::filesystem::path test_directory() {
    const auto directory =
        std::filesystem::temp_directory_path() /
        "distributeddb-sstable-test";

    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);
    return directory;
}

}  // namespace

int main() {
    const auto directory = test_directory();

    const std::vector<MemTableEntry> entries{
        {"alpha", "one", 1, false},
        {"bravo", "", 2, true},
        {"charlie", "three", 3, false},
        {"delta", "four", 4, false},
        {"echo", "five", 5, false},
    };

    auto table = SSTable::create(directory, 1, entries, 2);

    assert(table.metadata().generation == 1);
    assert(table.metadata().entry_count == 5);
    assert(table.metadata().smallest_key == "alpha");
    assert(table.metadata().largest_key == "echo");

    const auto alpha = table.get("alpha");
    assert(alpha.has_value());
    assert(alpha->value == "one");

    const auto bravo = table.get("bravo");
    assert(bravo.has_value());
    assert(bravo->tombstone);

    const auto echo = table.get("echo");
    assert(echo.has_value());
    assert(echo->value == "five");

    assert(!table.get("aardvark").has_value());
    assert(!table.get("coconut").has_value());
    assert(!table.get("zulu").has_value());

    auto reopened = SSTable::open(table.metadata().path);

    assert(reopened.get("charlie").has_value());
    assert(reopened.get("charlie")->value == "three");

    const auto decoded = reopened.entries();

    assert(decoded.size() == entries.size());

    for (std::size_t index = 0; index < entries.size(); ++index) {
        assert(decoded[index].key == entries[index].key);
        assert(decoded[index].value == entries[index].value);
        assert(decoded[index].sequence == entries[index].sequence);
        assert(decoded[index].tombstone == entries[index].tombstone);
    }

    const auto discovered = discover_sstables(directory);
    assert(discovered.size() == 1);

    {
        std::fstream stream(
            table.metadata().path,
            std::ios::in | std::ios::out | std::ios::binary);

        assert(stream);

        stream.seekg(40);
        char byte = 0;
        stream.read(&byte, 1);
        byte ^= static_cast<char>(0x5A);
        stream.seekp(40);
        stream.write(&byte, 1);
    }

    bool corruption_detected = false;

    try {
        static_cast<void>(SSTable::open(table.metadata().path));
    } catch (const StorageError&) {
        corruption_detected = true;
    }

    assert(corruption_detected);

    std::filesystem::remove_all(directory);

    std::cout << "sstable_test: PASS\n";
    return 0;
}
