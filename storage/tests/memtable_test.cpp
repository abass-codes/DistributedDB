#include "distributeddb/storage/memtable.hpp"

#include <cassert>
#include <iostream>
#include <string>

using distributeddb::storage::MemTable;

int main() {
    MemTable table;

    assert(table.empty());
    assert(table.size() == 0);

    table.put("charlie", "3", 1);
    table.put("alpha", "1", 2);
    table.put("bravo", "2", 3);

    assert(!table.empty());
    assert(table.size() == 3);
    assert(table.approximate_memory_usage() > 0);

    const auto alpha = table.get("alpha");
    assert(alpha.has_value());
    assert(alpha->value == "1");
    assert(alpha->sequence == 2);
    assert(!alpha->tombstone);

    table.put("alpha", "updated", 4);

    const auto updated = table.get("alpha");
    assert(updated.has_value());
    assert(updated->value == "updated");
    assert(updated->sequence == 4);

    table.erase("bravo", 5);

    const auto deleted = table.get("bravo");
    assert(deleted.has_value());
    assert(deleted->tombstone);
    assert(deleted->sequence == 5);

    const auto entries = table.entries();

    assert(entries.size() == 3);
    assert(entries[0].key == "alpha");
    assert(entries[1].key == "bravo");
    assert(entries[2].key == "charlie");

    assert(!table.get("missing").has_value());

    table.clear();

    assert(table.empty());
    assert(table.size() == 0);
    assert(table.approximate_memory_usage() == 0);

    std::cout << "memtable_test: PASS\n";
    return 0;
}
