#include "distributeddb/storage/compaction.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

using distributeddb::storage::CompactionOptions;
using distributeddb::storage::Compactor;
using distributeddb::storage::MemTableEntry;
using distributeddb::storage::SSTable;

namespace {

std::filesystem::path test_directory() {
    return std::filesystem::temp_directory_path() /
           "distributeddb-compaction-test";
}

SSTable create_table(
    const std::filesystem::path& directory,
    std::uint64_t generation,
    std::vector<MemTableEntry> entries) {
    return SSTable::create(
        directory,
        generation,
        entries);
}

}  // namespace

int main() {
    const auto directory = test_directory();

    std::filesystem::remove_all(directory);
    std::filesystem::create_directories(directory);

    std::vector<SSTable> tables;

    tables.push_back(create_table(
        directory,
        1,
        {
            {"alpha", "v1", 1, false},
            {"beta", "b1", 2, false},
            {"deleted", "old", 3, false},
        }));

    tables.push_back(create_table(
        directory,
        2,
        {
            {"alpha", "v2", 4, false},
            {"gamma", "g1", 5, false},
        }));

    tables.push_back(create_table(
        directory,
        3,
        {
            {"deleted", "", 6, true},
            {"gamma", "g2", 7, false},
        }));

    tables.push_back(create_table(
        directory,
        4,
        {
            {"alpha", "v3", 8, false},
            {"delta", "d1", 9, false},
        }));

    Compactor compactor(
        CompactionOptions{
            .min_tables = 4,
            .max_tables = 4,
        });

    assert(compactor.should_compact(tables));

    const auto selected =
        compactor.select_tables(tables);

    assert(selected.size() == 4);

    const auto merged =
        compactor.merge_entries(tables, selected);

    assert(merged.size() == 5);

    assert(merged[0].key == "alpha");
    assert(merged[0].value == "v3");
    assert(merged[0].sequence == 8);
    assert(!merged[0].tombstone);

    assert(merged[1].key == "beta");
    assert(merged[1].value == "b1");

    assert(merged[2].key == "deleted");
    assert(merged[2].sequence == 6);
    assert(merged[2].tombstone);

    assert(merged[3].key == "delta");
    assert(merged[3].value == "d1");

    assert(merged[4].key == "gamma");
    assert(merged[4].value == "g2");
    assert(merged[4].sequence == 7);

    std::vector<SSTable> too_few{
        tables[0],
        tables[1],
        tables[2],
    };

    assert(!compactor.should_compact(too_few));
    assert(compactor.select_tables(too_few).empty());

    std::filesystem::remove_all(directory);

    std::cout << "compaction_test: PASS\n";
    return 0;
}
