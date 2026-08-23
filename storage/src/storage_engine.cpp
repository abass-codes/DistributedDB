#include "distributeddb/storage_engine.hpp"

#include "distributeddb/storage/error.hpp"

#include <algorithm>
#include <filesystem>
#include <unordered_map>
#include <utility>
#include <unordered_set>

namespace distributeddb {

StorageEngine::StorageEngine(
    std::filesystem::path data_directory,
    std::size_t memtable_flush_threshold_bytes)
    : data_directory_(std::move(data_directory)),
      wal_(data_directory_ / "wal" / "active.wal"),
      memtable_flush_threshold_bytes_(
          memtable_flush_threshold_bytes) {
    if (memtable_flush_threshold_bytes_ == 0) {
        throw storage::StorageError(
            "memtable flush threshold must be greater than zero");
    }
}

void StorageEngine::open() {
    if (initialized_) {
        return;
    }

    if (data_directory_.empty()) {
        throw storage::StorageError("data directory cannot be empty");
    }

    std::filesystem::create_directories(data_directory_);

    load_sstables();
    recover();
    wal_.open();

    initialized_ = true;
}

void StorageEngine::close() {
    if (!initialized_) {
        return;
    }

    if (!memtable_.empty()) {
        flush_memtable();
    }

    wal_.close();
    initialized_ = false;
}

void StorageEngine::put(
    const std::string& key,
    const std::string& value) {

    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    if (key.empty()) {
        throw storage::StorageError("key cannot be empty");
    }

    const storage::SequenceNumber next_sequence = sequence_ + 1;

    storage::Record record{
        .sequence = next_sequence,
        .operation = storage::Operation::Put,
        .key = key,
        .value = value,
    };

    wal_.append(record);
    wal_.sync();

    memtable_.put(key, value, next_sequence);
    sequence_ = next_sequence;

    if (memtable_.approximate_memory_usage() >=
        memtable_flush_threshold_bytes_) {
        flush_memtable();
    }
}

std::optional<std::string> StorageEngine::get(
    const std::string& key) const {

    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    if (const auto entry = memtable_.get(key); entry.has_value()) {
        if (entry->tombstone) {
            return std::nullopt;
        }

        return entry->value;
    }

    const auto entry = lookup_sstables(key);

    if (!entry.has_value() || entry->tombstone) {
        return std::nullopt;
    }

    return entry->value;
}

bool StorageEngine::erase(const std::string& key) {
    if (!initialized_) {
        throw storage::StorageError("storage engine is not open");
    }

    if (key.empty()) {
        throw storage::StorageError("key cannot be empty");
    }

    if (!get(key).has_value()) {
        return false;
    }

    const storage::SequenceNumber next_sequence = sequence_ + 1;

    storage::Record record{
        .sequence = next_sequence,
        .operation = storage::Operation::Delete,
        .key = key,
        .value = {},
    };

    wal_.append(record);
    wal_.sync();

    memtable_.erase(key, next_sequence);
    sequence_ = next_sequence;

    if (memtable_.approximate_memory_usage() >=
        memtable_flush_threshold_bytes_) {
        flush_memtable();
    }

    return true;
}

bool StorageEngine::initialized() const noexcept {
    return initialized_;
}

const std::filesystem::path&
StorageEngine::data_directory() const noexcept {
    return data_directory_;
}

storage::SequenceNumber StorageEngine::sequence() const noexcept {
    return sequence_;
}

std::size_t StorageEngine::size() const noexcept {
    std::unordered_map<std::string, bool> live_keys;

    for (const auto& table : sstables_) {
        for (const auto& entry : table.entries()) {
            live_keys[entry.key] = !entry.tombstone;
        }
    }

    for (const auto& entry : memtable_.entries()) {
        live_keys[entry.key] = !entry.tombstone;
    }

    return static_cast<std::size_t>(
        std::count_if(
            live_keys.begin(),
            live_keys.end(),
            [](const auto& item) {
                return item.second;
            }));
}

void StorageEngine::flush_memtable() {
    if (memtable_.empty()) {
        return;
    }

    const auto sstable_directory = data_directory_ / "sstables";

    std::filesystem::create_directories(sstable_directory);

    auto table = storage::SSTable::create(
        sstable_directory,
        next_generation_,
        memtable_.entries());

    ++next_generation_;

    sstables_.push_back(std::move(table));

    std::sort(
        sstables_.begin(),
        sstables_.end(),
        [](const storage::SSTable& lhs, const storage::SSTable& rhs) {
            return lhs.metadata().generation <
                   rhs.metadata().generation;
        });

    memtable_.clear();

    maybe_compact();
}


storage::CompactionResult StorageEngine::compact() {
    if (!initialized_) {
        throw storage::StorageError(
            "storage engine is not open");
    }

    storage::CompactionResult result;

    const auto selected =
        compactor_.select_tables(sstables_);

    if (selected.empty()) {
        return result;
    }

    result.input_tables = selected.size();

    for (const auto index : selected) {
        result.input_entries += static_cast<std::size_t>(
            sstables_[index].metadata().entry_count);
    }

    auto merged =
        compactor_.merge_entries(sstables_, selected);

    result.output_entries = merged.size();
    result.stale_entries_removed =
        result.input_entries >= result.output_entries
            ? result.input_entries - result.output_entries
            : 0;

    const auto generation = next_generation_++;

    const auto directory =
        data_directory_ / "sstables";

    std::filesystem::create_directories(directory);

    // SSTable::create writes the complete immutable table before
    // returning. Existing input tables remain untouched until the
    // replacement has been successfully created and reopened.
    auto replacement =
        storage::SSTable::create(
            directory,
            generation,
            merged);

    std::unordered_set<std::size_t> selected_set(
        selected.begin(),
        selected.end());

    std::vector<std::filesystem::path> obsolete_paths;
    obsolete_paths.reserve(selected.size());

    for (const auto index : selected) {
        obsolete_paths.push_back(
            sstables_[index].metadata().path);
    }

    std::vector<storage::SSTable> retained;
    retained.reserve(
        sstables_.size() - selected.size() + 1);

    for (std::size_t index = 0;
         index < sstables_.size();
         ++index) {
        if (!selected_set.contains(index)) {
            retained.push_back(
                std::move(sstables_[index]));
        }
    }

    retained.push_back(std::move(replacement));

    std::sort(
        retained.begin(),
        retained.end(),
        [](const auto& left, const auto& right) {
            return left.metadata().generation <
                   right.metadata().generation;
        });

    sstables_ = std::move(retained);

    // Only remove inputs after the replacement table is fully
    // installed in the in-process table set.
    for (const auto& path : obsolete_paths) {
        std::error_code error;
        std::filesystem::remove(path, error);

        if (error) {
            throw storage::StorageError(
                "failed to remove compacted SSTable: " +
                path.string() + ": " + error.message());
        }
    }

    result.performed = true;
    result.output_generation = generation;

    return result;
}

std::size_t StorageEngine::sstable_count() const noexcept {
    return sstables_.size();
}

void StorageEngine::maybe_compact() {
    while (compactor_.should_compact(sstables_)) {
        const auto result = compact();

        if (!result.performed) {
            break;
        }
    }
}

void StorageEngine::load_sstables() {
    sstables_.clear();
    next_generation_ = 1;

    const auto sstable_directory = data_directory_ / "sstables";

    if (!std::filesystem::exists(sstable_directory)) {
        return;
    }

    const auto paths =
        storage::discover_sstables(sstable_directory);

    for (const auto& path : paths) {
        auto table = storage::SSTable::open(path);

        next_generation_ = std::max(
            next_generation_,
            table.metadata().generation + 1);

        sstables_.push_back(std::move(table));
    }

    std::sort(
        sstables_.begin(),
        sstables_.end(),
        [](const storage::SSTable& lhs, const storage::SSTable& rhs) {
            return lhs.metadata().generation <
                   rhs.metadata().generation;
        });
}

std::optional<storage::MemTableEntry>
StorageEngine::lookup_sstables(std::string_view key) const {
    for (auto it = sstables_.rbegin();
         it != sstables_.rend();
         ++it) {

        const auto& metadata = it->metadata();

        if (!metadata.smallest_key.empty() &&
            key < metadata.smallest_key) {
            continue;
        }

        if (!metadata.largest_key.empty() &&
            key > metadata.largest_key) {
            continue;
        }

        if (const auto entry = it->get(key); entry.has_value()) {
            return entry;
        }
    }

    return std::nullopt;
}

void StorageEngine::recover() {
    memtable_.clear();
    sequence_ = 0;

    for (const auto& table : sstables_) {
        sequence_ = std::max(
            sequence_,
            static_cast<storage::SequenceNumber>(
                table.metadata().max_sequence));
    }

    const auto records = wal_.replay();

    storage::SequenceNumber previous_wal_sequence = 0;

    for (const auto& record : records) {
        if (record.sequence <= previous_wal_sequence) {
            throw storage::WalCorruptionError(
                "WAL sequence numbers are not strictly increasing");
        }

        previous_wal_sequence = record.sequence;

        if (record.sequence <= sequence_) {
            continue;
        }

        switch (record.operation) {
            case storage::Operation::Put:
                memtable_.put(
                    record.key,
                    record.value,
                    record.sequence);
                break;

            case storage::Operation::Delete:
                memtable_.erase(
                    record.key,
                    record.sequence);
                break;
        }

        sequence_ = record.sequence;
    }
}

}  // namespace distributeddb
