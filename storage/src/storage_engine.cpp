#include "distributeddb/storage_engine.hpp"

#include "distributeddb/storage/error.hpp"

#include <algorithm>
#include <filesystem>
#include <unordered_map>
#include <utility>

namespace distributeddb {

StorageEngine::StorageEngine(std::filesystem::path data_directory)
    : data_directory_(std::move(data_directory)),
      wal_(data_directory_ / "wal" / "active.wal") {}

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
