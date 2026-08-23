#include "distributeddb/storage/compaction.hpp"

#include "distributeddb/storage/error.hpp"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

namespace distributeddb::storage {

Compactor::Compactor(CompactionOptions options)
    : options_(options) {
    if (options_.min_tables < 2) {
        throw StorageError(
            "compaction min_tables must be at least 2");
    }

    if (options_.max_tables < options_.min_tables) {
        throw StorageError(
            "compaction max_tables must be >= min_tables");
    }
}

bool Compactor::should_compact(
    const std::vector<SSTable>& tables) const noexcept {
    return tables.size() >= options_.min_tables;
}

std::vector<std::size_t> Compactor::select_tables(
    const std::vector<SSTable>& tables) const {
    std::vector<std::size_t> selected;

    if (!should_compact(tables)) {
        return selected;
    }

    const auto count =
        std::min(options_.max_tables, tables.size());

    selected.reserve(count);

    // StorageEngine keeps SSTables ordered by generation.
    // Compact the oldest tables first so stale historical
    // versions do not accumulate indefinitely.
    for (std::size_t index = 0; index < count; ++index) {
        selected.push_back(index);
    }

    return selected;
}

std::vector<MemTableEntry> Compactor::merge_entries(
    const std::vector<SSTable>& tables,
    const std::vector<std::size_t>& selected) const {
    std::map<std::string, MemTableEntry, std::less<>> newest;

    for (const auto table_index : selected) {
        if (table_index >= tables.size()) {
            throw StorageError(
                "compaction selected invalid SSTable index");
        }

        for (const auto& entry : tables[table_index].entries()) {
            const auto existing = newest.find(entry.key);

            if (existing == newest.end() ||
                entry.sequence > existing->second.sequence) {
                newest[entry.key] = entry;
            }
        }
    }

    std::vector<MemTableEntry> merged;
    merged.reserve(newest.size());

    for (auto& [key, entry] : newest) {
        static_cast<void>(key);
        merged.push_back(std::move(entry));
    }

    return merged;
}

const CompactionOptions& Compactor::options() const noexcept {
    return options_;
}

}  // namespace distributeddb::storage
